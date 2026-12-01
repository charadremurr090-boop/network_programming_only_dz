/* server.c - WebSocket-чат: всё, что прислал один клиент, получают остальные */
#include "ws.h"
#define MAX 10

int main(void) {
    sock_t cl[MAX];
    int on[MAX] = {0};
    net_init();
    sock_t ls = socket(AF_INET, SOCK_STREAM, 0);
    int one = 1;
    setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, (const char *)&one, sizeof one);
    struct sockaddr_in a = {0};
    a.sin_family = AF_INET; a.sin_addr.s_addr = htonl(INADDR_LOOPBACK); a.sin_port = htons(PORT);
    if (bind(ls, (struct sockaddr *)&a, sizeof a) < 0 || listen(ls, 5) < 0) { perror("bind"); return 1; }
    printf("чат: ws://127.0.0.1:%d\n", PORT);
    fflush(stdout);

    for (;;) {
        fd_set rs;
        FD_ZERO(&rs); FD_SET(ls, &rs);
        int maxfd = (int)ls;
        for (int i = 0; i < MAX; i++) if (on[i]) { FD_SET(cl[i], &rs); if ((int)cl[i] > maxfd) maxfd = (int)cl[i]; }
        select(maxfd + 1, &rs, NULL, NULL, NULL);

        if (FD_ISSET(ls, &rs)) {                                   /* новый клиент: HTTP-рукопожатие */
            sock_t c = accept(ls, NULL, NULL);
            char req[2048], key[100], in[200], acc[40];
            unsigned char hash[20];
            int n = recv(c, req, sizeof req - 1, 0), i = 0;
            req[n > 0 ? n : 0] = 0;
            char *k = strstr(req, "Sec-WebSocket-Key:");
            while (i < MAX && on[i]) i++;
            if (!k || i == MAX) { sock_close(c); continue; }
            sscanf(k + 18, "%99s", key);
            sprintf(in, "%s%s", key, GUID);
            sha1((unsigned char *)in, (int)strlen(in), hash);
            base64(hash, 20, acc);
            char resp[300];
            n = sprintf(resp, "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\n"
                              "Connection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n", acc);
            send(c, resp, n, 0);
            cl[i] = c; on[i] = 1;
            printf("клиент %d подключился\n", i); fflush(stdout);
        }

        for (int i = 0; i < MAX; i++) {
            if (!on[i] || !FD_ISSET(cl[i], &rs)) continue;
            char buf[200];
            int op, n = recv_frame(cl[i], &op, buf);
            if (n < 0 || op == 8) {                                /* закрытие */
                if (n >= 0) send_frame(cl[i], 8, "", 0, 0);
                sock_close(cl[i]); on[i] = 0;
                printf("клиент %d отключился\n", i);
            } else if (op == 9) {                                  /* ping -> pong с теми же данными */
                send_frame(cl[i], 10, buf, n, 0);
                printf("клиент %d: ping, отправлен pong\n", i);
            } else if (op == 1) {                                  /* текст -> всем остальным */
                printf("клиент %d: %s\n", i, buf);
                for (int j = 0; j < MAX; j++) if (on[j] && j != i) send_frame(cl[j], 1, buf, n, 0);
            }
            fflush(stdout);
        }
    }
}
