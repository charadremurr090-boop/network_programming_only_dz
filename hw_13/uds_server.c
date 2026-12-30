#include "calc.h"
#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <afunix.h>
  typedef SOCKET sock_t;
  #define sock_close closesocket
  static void net_init(void) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); }
  #define SOCK_PATH "C:\\hw_13\\calc.sock"
#else
  #include <sys/socket.h>
  #include <sys/un.h>
  #include <unistd.h>
  typedef int sock_t;
  #define sock_close close
  static void net_init(void) {}
  #define SOCK_PATH "/tmp/calc.sock"
#endif

int main(void) {
    net_init();
#ifndef _WIN32
    unlink(SOCK_PATH);
#endif
    sock_t ls = socket(AF_UNIX, SOCK_STREAM, 0);
    struct sockaddr_un a = {0};
    a.sun_family = AF_UNIX;
    strcpy(a.sun_path, SOCK_PATH);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, 8) < 0) { perror("bind"); return 1; }
    printf("калькулятор слушает Unix domain socket: %s\n", SOCK_PATH);
    fflush(stdout);

    for (;;) {
        sock_t c = accept(ls, NULL, NULL);
        if (c == (sock_t)-1) continue;
        char expr[128] = "", out[128];
        int n = recv(c, expr, sizeof expr - 1, 0);
        if (n > 0) {
            expr[n] = 0;
            calc(expr, out);
            send(c, out, (int)strlen(out), 0);
            printf("%s -> %s\n", expr, out);
            fflush(stdout);
        }
        sock_close(c);
    }
}