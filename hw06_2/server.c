/* server.c - поток на каждое соединение, общий счётчик под мьютексом.
 * Клиент шлёт сообщения, сервер отвечает "счётчик=N".
 * "quit" - закрыть своё соединение, "stop" или Ctrl+C - остановить сервер.
 * Сборка с -DUNSAFE убирает мьютекс (демонстрация гонки). */
#include "net.h"
#include <pthread.h>
#include <signal.h>

static volatile int running = 1;      /* 0 - пора завершаться */
static int counter = 0;               /* общий счётчик */
static int active = 0;                /* сколько клиентских потоков работает */
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;

static void on_sigint(int s) { (void)s; running = 0; }

/* ждёт данные до 1 секунды, чтобы можно было проверять running */
static int wait_data(sock_t s) {
    fd_set r;
    struct timeval tv = { 1, 0 };
    FD_ZERO(&r); FD_SET(s, &r);
    return select((int)s + 1, &r, NULL, NULL, &tv);
}

static void *client_thread(void *arg) {
    sock_t c = (sock_t)(size_t)arg;
    char buf[64], reply[64];
    while (running) {
        int r = wait_data(c);
        if (r == 0) continue;                       /* тишина - снова проверяем running */
        if (r < 0 || (r = recv(c, buf, sizeof buf - 1, 0)) <= 0) break;
        buf[r] = 0;
        if (!strncmp(buf, "quit", 4)) break;
        if (!strncmp(buf, "stop", 4)) { running = 0; break; }
#ifdef UNSAFE
        int my = counter; sleep_ms(1); counter = my + 1;   /* прочитал, подождал, записал: гонка */
        my = counter;
#else
        pthread_mutex_lock(&mu);
        int my = ++counter;
        pthread_mutex_unlock(&mu);
#endif
        send(c, reply, sprintf(reply, "счётчик=%d\n", my), 0);
    }
    sock_close(c);                                  /* закрываем при любом выходе */
    pthread_mutex_lock(&mu); active--; pthread_mutex_unlock(&mu);
    return NULL;
}

int main(void) {
    net_init();
    signal(SIGINT, on_sigint);
    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(PORT);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, 10) < 0) { perror("bind"); return 1; }
    printf("сервер слушает 127.0.0.1:%d\n", PORT);
    fflush(stdout);

    while (running) {
        if (wait_data(ls) <= 0) continue;
        sock_t c = accept(ls, NULL, NULL);
        pthread_t t;
        pthread_mutex_lock(&mu); active++; pthread_mutex_unlock(&mu);
        if (pthread_create(&t, NULL, client_thread, (void *)(size_t)c) == 0) pthread_detach(t);
        else { sock_close(c); pthread_mutex_lock(&mu); active--; pthread_mutex_unlock(&mu); }
    }

    printf("завершение, ждём потоки...\n");
    sock_close(ls);
    for (;;) {                                      /* ждём, пока все потоки закроют сокеты */
        pthread_mutex_lock(&mu); int left = active; pthread_mutex_unlock(&mu);
        if (!left) break;
        sleep_ms(100);
    }
    printf("итоговый счётчик: %d\n", counter);
    return 0;
}
