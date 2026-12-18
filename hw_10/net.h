#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define sock_close closesocket
  static void net_init(void) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); }
#else
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  typedef int sock_t;
  #define sock_close close
  static void net_init(void) {}
#endif
#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/rand.h>
#include <openssl/evp.h>
#include <openssl/hmac.h>
#include <openssl/crypto.h>

#define PORT_PLAIN 8080
#define PORT_TLS   8443

static int rd(sock_t c, SSL *ssl, char *b, int n) { return ssl ? SSL_read(ssl, b, n) : recv(c, b, n, 0); }
static void wr(sock_t c, SSL *ssl, const char *b, int n) { if (ssl) SSL_write(ssl, b, n); else send(c, b, n, 0); }
