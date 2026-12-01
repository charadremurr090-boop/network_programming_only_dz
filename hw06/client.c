/* client.c - клиент чата: client.exe Имя
 * Вводите текст и Enter. /ping - проверка ping/pong, /quit - закрыть соединение. */
#include "ws.h"
#include <pthread.h>

static sock_t s;
static const char *name;

static void *input(void *arg) {                          /* поток ввода с клавиатуры */
    char line[100], msg[130];
    (void)arg;
    while (fgets(line, sizeof line, stdin)) {
        line[strcspn(line, "\r\n")] = 0;
        if (!strcmp(line, "/ping")) send_frame(s, 9, "hi", 2, 1);
        else if (!strcmp(line, "/quit")) break;
        else { int n = sprintf(msg, "%s: %s", name, line); send_frame(s, 1, msg, n, 1); }
    }
    send_frame(s, 8, "", 0, 1);                          /* закрытие */
    return NULL;
}

int main(int argc, char **argv) {
    name = argc > 1 ? argv[1] : "user";
    net_init();
    s = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_port = htons(PORT); a.sin_addr.s_addr = inet_addr("127.0.0.1");
    if (connect(s, (struct sockaddr *)&a, sizeof a) < 0) { printf("запустите server\n"); return 1; }

    const char *req = "GET / HTTP/1.1\r\nHost: 127.0.0.1\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                      "Sec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n";
    char resp[1024];
    send(s, req, (int)strlen(req), 0);
    int n = recv(s, resp, sizeof resp - 1, 0);
    resp[n > 0 ? n : 0] = 0;
    if (!strstr(resp, "101")) { printf("рукопожатие не удалось\n"); return 1; }
    printf("подключено как %s\n", name);
    fflush(stdout);

    pthread_t t;
    pthread_create(&t, NULL, input, NULL);

    char buf[200];
    int op;
    while ((n = recv_frame(s, &op, buf)) >= 0) {         /* приём */
        if (op == 1) printf("%s\n", buf);
        else if (op == 9) send_frame(s, 10, buf, n, 1);  /* на ping отвечаем pong */
        else if (op == 10) printf("[pong получен: %s]\n", buf);
        else if (op == 8) { printf("[сервер закрыл соединение]\n"); break; }
        fflush(stdout);
    }
    sock_close(s);
    return 0;
}
