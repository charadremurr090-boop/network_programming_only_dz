#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
  #include <winsock2.h>
  #include <ws2tcpip.h>
  typedef SOCKET sock_t;
  #define CLOSESOCK closesocket
  #define BAD_SOCK  INVALID_SOCKET
#else
  #include <unistd.h>
  #include <signal.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  typedef int sock_t;
  #define CLOSESOCK close
  #define BAD_SOCK  (-1)
#endif

#include <openssl/ssl.h>
#include <openssl/err.h>

#define PORT 8443
#define CERT_FILE "cert.pem"
#define KEY_FILE  "key.pem"

static SSL_CTX *make_context(void)
{
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    if (!ctx) { ERR_print_errors_fp(stderr); return NULL; }

    if (!SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION)) {
        ERR_print_errors_fp(stderr); SSL_CTX_free(ctx); return NULL;
    }
    if (SSL_CTX_use_certificate_chain_file(ctx, CERT_FILE) != 1 ||
        SSL_CTX_use_PrivateKey_file(ctx, KEY_FILE, SSL_FILETYPE_PEM) != 1 ||
        SSL_CTX_check_private_key(ctx) != 1) {
        fprintf(stderr, "Could not load %s / %s\n", CERT_FILE, KEY_FILE);
        ERR_print_errors_fp(stderr);
        SSL_CTX_free(ctx);
        return NULL;
    }
    return ctx;
}

static sock_t make_listener(void)
{
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    if (s == BAD_SOCK) return BAD_SOCK;

    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, (const char *)&yes, sizeof yes);

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof addr);
    addr.sin_family      = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port        = htons(PORT);

    if (bind(s, (struct sockaddr *)&addr, sizeof addr) != 0 || listen(s, 5) != 0) {
        CLOSESOCK(s);
        return BAD_SOCK;
    }
    return s;
}

static void handle_client(SSL_CTX *ctx, sock_t client)
{
    SSL *ssl = SSL_new(ctx);
    if (!ssl) { CLOSESOCK(client); return; }
    SSL_set_fd(ssl, (int)client);

    if (SSL_accept(ssl) != 1) {
        fprintf(stderr, "Handshake failed:\n");
        ERR_print_errors_fp(stderr);
    } else {
        const char *ver    = SSL_get_version(ssl);
        const char *cipher = SSL_get_cipher(ssl);

        char req[2048];
        SSL_read(ssl, req, sizeof req - 1);

        char body[256];
        int blen = snprintf(body, sizeof body,
                            "Hello over TLS!\nversion: %s\ncipher:  %s\n", ver, cipher);

        char resp[1024];
        int rlen = snprintf(resp, sizeof resp,
            "HTTP/1.0 200 OK\r\n"
            "Content-Type: text/plain; charset=utf-8\r\n"
            "Content-Length: %d\r\n"
            "Strict-Transport-Security: max-age=31536000\r\n"
            "\r\n%s", blen, body);

        SSL_write(ssl, resp, rlen);
        printf("[client] %s %s\n", ver, cipher);
        fflush(stdout);
        SSL_shutdown(ssl);
    }
    SSL_free(ssl);
    CLOSESOCK(client);
}

int main(void)
{
#ifdef _WIN32
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "WSAStartup failed\n");
        return 1;
    }
#else
    signal(SIGPIPE, SIG_IGN);
#endif

    SSL_CTX *ctx = make_context();
    if (!ctx) return 1;

    sock_t srv = make_listener();
    if (srv == BAD_SOCK) {
        fprintf(stderr, "Could not bind to port %d\n", PORT);
        SSL_CTX_free(ctx);
        return 1;
    }
    printf("HTTPS server: https://localhost:%d  (Ctrl+C to exit)\n", PORT);
    fflush(stdout);

    for (;;) {
        sock_t client = accept(srv, NULL, NULL);
        if (client == BAD_SOCK) continue;
        handle_client(ctx, client);
    }

    CLOSESOCK(srv);
    SSL_CTX_free(ctx);
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}