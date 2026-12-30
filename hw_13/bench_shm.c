#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
  static long long now_us(void) { LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return c.QuadPart * 1000000 / f.QuadPart; }
#else
  #include <sys/mman.h>
  #include <fcntl.h>
  #include <unistd.h>
  #include <semaphore.h>
  #include <time.h>
  static long long now_us(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (long long)t.tv_sec * 1000000 + t.tv_nsec / 1000; }
#endif
#include <stdio.h>
#include <string.h>

struct shared { int seq; char expr[32]; char out[32]; };
#define N 2000

#ifdef _WIN32
static HANDLE map;
static struct shared *sh;
static HANDLE sem_req, sem_rep;
static void open_shm(void) {
    map = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(struct shared), "Local\\bench_shm");
    sh = MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(struct shared));
    sem_req = CreateSemaphoreA(NULL, 0, N + 1, "Local\\bench_sem_req");
    sem_rep = CreateSemaphoreA(NULL, 0, N + 1, "Local\\bench_sem_rep");
}
static void post_req(void) { ReleaseSemaphore(sem_req, 1, NULL); }
static void wait_req(void) { WaitForSingleObject(sem_req, INFINITE); }
static void post_rep(void) { ReleaseSemaphore(sem_rep, 1, NULL); }
static void wait_rep(void) { WaitForSingleObject(sem_rep, INFINITE); }
#else
static struct shared *sh;
static sem_t *sem_req, *sem_rep;
static void open_shm(void) {
    int fd = shm_open("/bench_shm", O_CREAT | O_RDWR, 0600);
    if (ftruncate(fd, sizeof(struct shared)) != 0) { perror("ftruncate"); }
    sh = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    sem_req = sem_open("/bench_sem_req", O_CREAT, 0600, 0);
    sem_rep = sem_open("/bench_sem_rep", O_CREAT, 0600, 0);
}
static void post_req(void) { sem_post(sem_req); }
static void wait_req(void) { sem_wait(sem_req); }
static void post_rep(void) { sem_post(sem_rep); }
static void wait_rep(void) { sem_wait(sem_rep); }
#endif

int main(int argc, char **argv) {
    open_shm();
    if (argc > 1 && !strcmp(argv[1], "receiver")) {
        for (int i = 0; i < N; i++) {
            wait_req();
            strcpy(sh->out, "ok");
            post_rep();
        }
        return 0;
    }
    long long t0 = now_us();
    for (int i = 0; i < N; i++) {
        strcpy(sh->expr, "1+1");
        post_req();
        wait_rep();
    }
    long long t1 = now_us();
    printf("Shared memory + semaphore: %d запросов за %lld мкс, %.1f мкс/запрос\n", N, t1 - t0, (double)(t1 - t0) / N);
    return 0;
}
