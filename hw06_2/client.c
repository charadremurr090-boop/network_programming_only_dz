/* client.c - клиент: client.exe Имя [N] шлёт N сообщений (по умолчанию 1000); client.exe stop - остановить сервер */
#include "net.h"

int main(int argc, char **argv) {
    const char *name = argc > 1 ? argv[1] : "client";
    int n = argc > 2 ? atoi(argv[2]) : 1000;
    char reply[64] = "";
    net_init();
    sock_t s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { printf("запустите server\n"); return 1; }

    if (!strcmp(name, "stop")) n = 0, send(s, "stop", 4, 0);
    for (int i = 0; i < n; i++) {
        send(s, "hello", 5, 0);
        int r = recv(s, reply, sizeof reply - 1, 0);
        if (r <= 0) { printf("%s: сервер закрыл соединение\n", name); return 1; }
        reply[r - 1] = 0;                           /* убираем \n */
    }
    if (n) printf("%s: отправлено %d, последний ответ: %s\n", name, n, reply);
    send(s, "quit", 4, 0);
    sock_close(s);
    return 0;
}
