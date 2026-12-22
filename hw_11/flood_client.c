#include "net.h"

int main(int argc, char **argv) {
    int port = argc > 1 ? atoi(argv[1]) : 9100;
    int count = argc > 2 ? atoi(argv[2]) : 20;
    net_init();
    int ok = 0, refused = 0;

    for (int i = 0; i < count; i++) {
        sock_t s = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in a = {0};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = inet_addr(HOST);
        a.sin_port = htons((unsigned short)port);
        int r = connect(s, (struct sockaddr *)&a, sizeof a);
        if (r == 0) { ok++; printf("attempt %2d: connected\n", i + 1); }
        else { refused++; printf("attempt %2d: refused (queue is full)\n", i + 1); }
    }
    printf("\ntotal: connected %d, refused %d out of %d\n", ok, refused, count);
    return 0;
}