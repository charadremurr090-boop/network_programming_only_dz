#include "net.h"
#include <pthread.h>
#ifdef _WIN32
static long long now_us(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return c.QuadPart * 1000000 / f.QuadPart; }
#else
#include <time.h>
static long long now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (long long)t.tv_sec * 1000000 + t.tv_nsec / 1000; }
#endif
#define N 2000
#define PORT 9300

static void *srv(void *a) {
    (void)a;
    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in ad = {0};
    ad.sin_family = AF_INET; ad.sin_addr.s_addr = inet_addr(HOST); ad.sin_port = htons(PORT);
    bind(ls, (struct sockaddr *)&ad, sizeof ad);
    listen(ls, 8);
    for (int i = 0; i < N; i++) {
        sock_t c = accept(ls, NULL, NULL);
        char buf[16];
        recv(c, buf, sizeof buf, 0);
        send(c, "2", 1, 0);
        sock_close(c);
    }
    return NULL;
}

int main(void) {
    net_init();
    pthread_t t;
    pthread_create(&t, NULL, srv, NULL);
#ifdef _WIN32
    Sleep(300);
#else
    usleep(300000);
#endif
    long long t0 = now_us();
    for (int i = 0; i < N; i++) {
        sock_t s = socket(AF_INET, SOCK_STREAM, 0);
        struct sockaddr_in ad = {0};
        ad.sin_family = AF_INET; ad.sin_addr.s_addr = inet_addr(HOST); ad.sin_port = htons(PORT);
        connect(s, (struct sockaddr *)&ad, sizeof ad);
        send(s, "1+1", 3, 0);
        char r[16];
        recv(s, r, sizeof r, 0);
        sock_close(s);
    }
    long long t1 = now_us();
    printf("TCP loopback: %d запросов за %lld мкс, %.1f мкс/запрос\n", N, t1 - t0, (double)(t1 - t0) / N);
    return 0;
}
