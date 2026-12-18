#include "net.h"
#include <time.h>

#define HEADER "eyJhbGciOiJIUzI1NiIsInR5cCI6IkpXVCJ9"
static unsigned char secret[64];
static int slen;

typedef struct { const char *name, *role; unsigned char salt[16], hash[32]; } User;
static User users[] = { {"alice", "user", {0}, {0}}, {"admin", "admin", {0}, {0}} };

static void hash_pw(const char *pw, const unsigned char *salt, unsigned char *out) {
    PKCS5_PBKDF2_HMAC(pw, (int)strlen(pw), salt, 16, 100000, EVP_sha256(), 32, out);
}
static User *check_login(const char *name, const char *pw) {
    for (int i = 0; i < 2; i++) {
        if (strcmp(users[i].name, name)) continue;
        unsigned char h[32];
        hash_pw(pw, users[i].salt, h);
        return CRYPTO_memcmp(h, users[i].hash, 32) == 0 ? &users[i] : NULL;
    }
    return NULL;
}

static const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";

static void b64url(const unsigned char *d, int n, char *o) {
    int j = 0;
    for (int i = 0; i < n; i += 3) {
        unsigned v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        o[j++] = T[v >> 18]; o[j++] = T[(v >> 12) & 63];
        if (i + 1 < n) o[j++] = T[(v >> 6) & 63];
        if (i + 2 < n) o[j++] = T[v & 63];
    }
    o[j] = 0;
}
static int b64url_dec(const char *s, int n, char *out, int cap) {
    int bits = 0, val = 0, len = 0;
    for (int i = 0; i < n; i++) {
        const char *p = strchr(T, s[i]);
        if (!p || !s[i] || len >= cap - 1) return -1;
        val = ((val << 6) | (int)(p - T)) & 0xFFFF;
        bits += 6;
        if (bits >= 8) { bits -= 8; out[len++] = (char)((val >> bits) & 255); }
    }
    out[len] = 0;
    return len;
}
static void sign(const char *data, char *sig) {
    unsigned char h[32]; unsigned len;
    HMAC(EVP_sha256(), secret, slen, (const unsigned char *)data, strlen(data), h, &len);
    b64url(h, 32, sig);
}
static void make_jwt(const User *u, char *out) {
    char json[128], pl[200], data[300], sig[64];
    int n = snprintf(json, sizeof json, "{\"sub\":\"%s\",\"role\":\"%s\",\"exp\":%ld}", u->name, u->role, (long)time(NULL) + 600);
    b64url((unsigned char *)json, n, pl);
    snprintf(data, sizeof data, "%s.%s", HEADER, pl);
    sign(data, sig);
    sprintf(out, "%s.%s", data, sig);
}

static int verify_jwt(const char *tok, char *sub, char *role) {
    const char *dot = strrchr(tok, '.');
    char data[300], sig[64], json[200];
    long exp = 0;
    if (!dot || strncmp(tok, HEADER ".", strlen(HEADER) + 1)) return 0;
    int dl = (int)(dot - tok);
    if (dl >= (int)sizeof data) return 0;
    memcpy(data, tok, dl); data[dl] = 0;
    sign(data, sig);
    if (strlen(sig) != strlen(dot + 1) || CRYPTO_memcmp(sig, dot + 1, strlen(sig))) return 0;
    const char *pl = tok + strlen(HEADER) + 1;
    if (b64url_dec(pl, (int)(dot - pl), json, sizeof json) < 0) return 0;
    if (sscanf(json, "{\"sub\":\"%31[^\"]\",\"role\":\"%15[^\"]\",\"exp\":%ld}", sub, role, &exp) != 3) return 0;
    return exp > time(NULL);
}

static void reply(sock_t c, SSL *ssl, int code, const char *text) {
    const char *st = code == 200 ? "OK" : code == 401 ? "Unauthorized" : code == 403 ? "Forbidden" : "Not Found";
    char b[1024];
    int n = snprintf(b, sizeof b, "HTTP/1.1 %d %s\r\nContent-Type: text/plain; charset=utf-8\r\nContent-Length: %d\r\nConnection: close\r\n\r\n%s",
                     code, st, (int)strlen(text), text);
    wr(c, ssl, b, n);
    printf("  -> %d\n", code);
}

static void handle(sock_t c, SSL *ssl) {
    char buf[4096] = "", m[16], p[64], tok[512] = "", sub[32], role[16], out[512];
    int n = 0;
    while (n < (int)sizeof buf - 1) {
        int r = rd(c, ssl, buf + n, (int)sizeof buf - 1 - n);
        if (r <= 0) break;
        buf[n += r] = 0;
        char *e = strstr(buf, "\r\n\r\n"), *cl = strstr(buf, "Content-Length:");
        if (e && n - (e + 4 - buf) >= (cl ? atoi(cl + 15) : 0)) break;
    }
    if (sscanf(buf, "%15s %63s", m, p) != 2) return;
    char *body = strstr(buf, "\r\n\r\n");
    body = body ? body + 4 : "";
    char *a = strstr(buf, "Authorization: Bearer ");
    if (a) sscanf(a + 22, "%511s", tok);
    printf("%s %s\n", m, p);

    if (!strcmp(p, "/public")) reply(c, ssl, 200, "public page, no token needed");
    else if (!strcmp(p, "/login") && !strcmp(m, "POST")) {
        char u[32] = "", pw[64] = "";
        sscanf(body, "user=%31[^&]&pass=%63s", u, pw);
        User *us = check_login(u, pw);
        if (!us) reply(c, ssl, 401, "wrong username or password");
        else { make_jwt(us, out); reply(c, ssl, 200, out); }
    }
    else if (!strcmp(p, "/profile") || !strcmp(p, "/admin")) {
        if (!verify_jwt(tok, sub, role)) reply(c, ssl, 401, "valid token required");
        else if (!strcmp(p, "/admin") && strcmp(role, "admin")) reply(c, ssl, 403, "insufficient permissions");
        else { snprintf(out, sizeof out, "hello, %s (role: %s)", sub, role); reply(c, ssl, 200, out); }
    }
    else reply(c, ssl, 404, "page not found");
}

int main(int argc, char **argv) {
    int tls = !(argc > 1 && !strcmp(argv[1], "plain"));
    net_init();

    const char *env = getenv("JWT_SECRET");
    if (env) { slen = (int)strlen(env) > 64 ? 64 : (int)strlen(env); memcpy(secret, env, slen); }
    else { slen = 32; RAND_bytes(secret, 32); printf("JWT_SECRET is not set: using a random secret (tokens are valid until restart)\n"); }

    const char *seed[] = { "alice123", "admin123" };
    for (int i = 0; i < 2; i++) { RAND_bytes(users[i].salt, 16); hash_pw(seed[i], users[i].salt, users[i].hash); }

    SSL_CTX *ctx = NULL;
    if (tls) {
        ctx = SSL_CTX_new(TLS_server_method());
        if (SSL_CTX_use_certificate_file(ctx, "server.crt", SSL_FILETYPE_PEM) <= 0 ||
            SSL_CTX_use_PrivateKey_file(ctx, "server.key", SSL_FILETYPE_PEM) <= 0 ||
            !SSL_CTX_check_private_key(ctx)) {
            ERR_print_errors_fp(stderr);
            fprintf(stderr, "server.crt / server.key not found (see README)\n");
            return 1;
        }
        SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);
    }

    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
#ifndef _WIN32
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
#endif
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    a.sin_port = htons(tls ? PORT_TLS : PORT_PLAIN);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, 5) < 0) { perror("bind"); return 1; }
    printf("%s on 127.0.0.1:%d\nusers: alice/alice123 (user), admin/admin123 (admin)\n",
           tls ? "HTTPS (TLS)" : "HTTP (no encryption)", tls ? PORT_TLS : PORT_PLAIN);
    fflush(stdout);

    for (;;) {
        sock_t c = accept(ls, NULL, NULL);
        SSL *ssl = NULL;
        if (tls) {
            ssl = SSL_new(ctx);
            SSL_set_fd(ssl, (int)c);
            if (SSL_accept(ssl) <= 0) {
                printf("TLS handshake failed:\n");
                ERR_print_errors_fp(stdout);
                SSL_free(ssl); sock_close(c);
                continue;
            }
        }
        handle(c, ssl);
        if (ssl) { SSL_shutdown(ssl); SSL_free(ssl); }
        sock_close(c);
        fflush(stdout);
    }
}
