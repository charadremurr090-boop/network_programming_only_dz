#include "net.h"

static int use_tls = 1, trust = 1;
static const char *host = "localhost";
static SSL_CTX *ctx;
static char last[512];

static void request(const char *label, const char *m, const char *path, const char *token, const char *body) {
    static int first = 1;
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_addr.s_addr = inet_addr("127.0.0.1");
    a.sin_port = htons(use_tls ? PORT_TLS : PORT_PLAIN);
    printf(">>> %s %s  (%s)\n", m, path, label);
    last[0] = 0;
    if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { printf("    server unavailable\n\n"); exit(1); }

    SSL *ssl = NULL;
    if (use_tls) {
        ssl = SSL_new(ctx);
        SSL_set_fd(ssl, (int)s);
        SSL_set_tlsext_host_name(ssl, host);
        SSL_set1_host(ssl, host);
        if (SSL_connect(ssl) != 1) {
            printf("    ERROR: connection not established, certificate rejected: %s\n\n",
                   X509_verify_cert_error_string(SSL_get_verify_result(ssl)));
            SSL_free(ssl); sock_close(s);
            return;
        }
        if (first) {
            printf("    TLS: %s, cipher %s, certificate check: %s\n", SSL_get_version(ssl), SSL_get_cipher_name(ssl),
                   SSL_get_verify_result(ssl) == X509_V_OK ? "OK" : "ERROR");
            first = 0;
        }
    }

    char auth[600] = "", req[1400];
    if (token) snprintf(auth, sizeof auth, "Authorization: Bearer %s\r\n", token);
    int n = snprintf(req, sizeof req, "%s %s HTTP/1.1\r\nHost: %s\r\n%sContent-Length: %d\r\nConnection: close\r\n\r\n%s",
                     m, path, host, auth, (int)strlen(body), body);
    wr(s, ssl, req, n);

    char resp[2048] = "";
    int total = 0, r;
    while (total < (int)sizeof resp - 1 && (r = rd(s, ssl, resp + total, (int)sizeof resp - 1 - total)) > 0) total += r;
    resp[total] = 0;
    if (ssl) { SSL_shutdown(ssl); SSL_free(ssl); }
    sock_close(s);

    char *eol = strstr(resp, "\r\n"), *b = strstr(resp, "\r\n\r\n");
    if (!eol) { printf("    no response (server did not understand the request)\n\n"); return; }
    *eol = 0;
    strncpy(last, b ? b + 4 : "", sizeof last - 1);
    printf("    %s | %s\n\n", resp, last);
}

int main(int argc, char **argv) {
    char alice[512], admin[512], bad[512];
    if (argc > 1 && !strcmp(argv[1], "plain")) use_tls = 0;
    if (argc > 1 && !strcmp(argv[1], "notrust")) trust = 0;
    if (argc > 1 && !strcmp(argv[1], "wronghost")) host = "example.com";
    net_init();

    ctx = SSL_CTX_new(TLS_client_method());
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);
    if (trust) SSL_CTX_load_verify_locations(ctx, "server.crt", NULL);
    else SSL_CTX_set_default_verify_paths(ctx);

    request("public page", "GET", "/public", NULL, "");
    request("no token", "GET", "/profile", NULL, "");
    request("wrong password", "POST", "/login", NULL, "user=alice&pass=wrong");
    request("login as alice", "POST", "/login", NULL, "user=alice&pass=alice123");
    strcpy(alice, last);
    request("alice's token", "GET", "/profile", alice, "");
    request("alice requests admin page", "GET", "/admin", alice, "");
    request("login as admin", "POST", "/login", NULL, "user=admin&pass=admin123");
    strcpy(admin, last);
    request("admin's token", "GET", "/admin", admin, "");
    strcpy(bad, admin);
    bad[45] = bad[45] == 'A' ? 'B' : 'A';
    request("forged token", "GET", "/admin", bad, "");
    return 0;
}
