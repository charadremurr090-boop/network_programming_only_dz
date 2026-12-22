#include "net.h"
#include <time.h>

int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : 9100;
    int backlog = argc > 2 ? atoi(argv[2]) : 2;
    int accept_delay_ms = argc > 3 ? atoi(argv[3]) : 2000;
    net_init();
    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = inet_addr(HOST);
    a.sin_port = htons((unsigned short)port);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, backlog) < 0) { perror("bind"); return 1; }
    printf("server: port %d, queue (backlog) = %d, accepts one connection every %d ms\n", port, backlog, accept_delay_ms);
    printf("(this server is slow on purpose: so the queue can fill up)\n");
    fflush(stdout);

    int accepted = 0;
    for (;;) {
#ifdef _WIN32
        Sleep(accept_delay_ms);
#else
        usleep(accept_delay_ms * 1000);
#endif
        sock_t c = accept(ls, NULL, NULL);
        if (c == (sock_t)-1) continue;
        accepted++;
        printf("accepted connection #%d\n", accepted);
        fflush(stdout);
        sock_close(c);
    }
}