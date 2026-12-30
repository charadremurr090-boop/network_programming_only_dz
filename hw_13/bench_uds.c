#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <winsock2.h>
  #include <afunix.h>
  typedef SOCKET sock_t;
  #define sock_close closesocket
  static void net_init(void) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); }
  static long long now_us(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return c.QuadPart * 1000000 / f.QuadPart; }
#else
  #include <sys/socket.h>
  #include <sys/un.h>
  #include <unistd.h>
  #include <time.h>
  typedef int sock_t;
  #define sock_close close
  static void net_init(void) {}
  static long long now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (long long)t.tv_sec * 1000000 + t.tv_nsec / 1000; }
#endif
#include <stdio.h>
#include <string.h>

#define SOCK_PATH "C:\\hw_13\\calc.sock"
#define N 2000

int main(void) {
    net_init();
    long long t0 = now_us();
    for (int i = 0; i < N; i++) {
        sock_t s = socket(AF_UNIX, SOCK_STREAM, 0);
        struct sockaddr_un a = {0};
        a.sun_family = AF_UNIX;
        strcpy(a.sun_path, SOCK_PATH);
        if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { printf("сервер недоступен\n"); return 1; }
        send(s, "1+1", 3, 0);
        char r[16];
        recv(s, r, sizeof r, 0);
        sock_close(s);
    }
    long long t1 = now_us();
    printf("Unix domain socket: %d запросов за %lld мкс, %.1f мкс/запрос\n", N, t1 - t0, (double)(t1 - t0) / N);
    return 0;
}
