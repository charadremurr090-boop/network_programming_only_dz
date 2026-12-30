#ifdef _WIN32
  #define WIN32_LEAN_AND_MEAN
  #include <windows.h>
#else
  #include <sys/mman.h>
  #include <fcntl.h>
  #include <unistd.h>
  #include <semaphore.h>
#endif
#include <stdio.h>
#include <string.h>

struct shared {
    char expr[64];
    char out[96];
};

#ifdef _WIN32
static HANDLE map;
static struct shared *sh;
static HANDLE sem_req, sem_rep;

static void open_shm(void) {
    map = CreateFileMappingA(INVALID_HANDLE_VALUE, NULL, PAGE_READWRITE, 0, sizeof(struct shared), "Local\\calc_shm");
    sh = MapViewOfFile(map, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(struct shared));
    sem_req = CreateSemaphoreA(NULL, 0, 1, "Local\\calc_sem_req");
    sem_rep = CreateSemaphoreA(NULL, 0, 1, "Local\\calc_sem_rep");
}
static void post_req(void) { ReleaseSemaphore(sem_req, 1, NULL); }
static void wait_req(void) { WaitForSingleObject(sem_req, INFINITE); }
static void post_rep(void) { ReleaseSemaphore(sem_rep, 1, NULL); }
static void wait_rep(void) { WaitForSingleObject(sem_rep, INFINITE); }
#else
static struct shared *sh;
static sem_t *sem_req, *sem_rep;

static void open_shm(void) {
    int fd = shm_open("/calc_shm", O_CREAT | O_RDWR, 0600);
    if (ftruncate(fd, sizeof(struct shared)) != 0) { perror("ftruncate"); }
    sh = mmap(NULL, sizeof(struct shared), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    sem_req = sem_open("/calc_sem_req", O_CREAT, 0600, 0);
    sem_rep = sem_open("/calc_sem_rep", O_CREAT, 0600, 0);
}
static void post_req(void) { sem_post(sem_req); }
static void wait_req(void) { sem_wait(sem_req); }
static void post_rep(void) { sem_post(sem_rep); }
static void wait_rep(void) { sem_wait(sem_rep); }
#endif

int main(int argc, char **argv) {
    open_shm();
    if (argc > 1 && !strcmp(argv[1], "receiver")) {
        printf("получатель: жду сообщение через shared memory\n");
        fflush(stdout);
        wait_req();
        printf("получено: %s\n", sh->expr);
        sprintf(sh->out, "принято: %s", sh->expr);
        post_rep();
        return 0;
    }
    const char *msg = argc > 1 ? argv[1] : "12+30*2";
    strcpy(sh->expr, msg);
    printf("отправитель: отправляю \"%s\"\n", msg);
    fflush(stdout);
    post_req();
    wait_rep();
    printf("ответ получателя: %s\n", sh->out);
    return 0;
}
