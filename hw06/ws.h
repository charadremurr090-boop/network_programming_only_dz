/* ws.h - общее для сервера и клиента: сокеты, SHA-1, base64, кадры WebSocket */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
  #include <winsock2.h>
  typedef SOCKET sock_t;
  #define sock_close closesocket
  static void net_init(void) { WSADATA w; WSAStartup(MAKEWORD(2, 2), &w); SetConsoleOutputCP(CP_UTF8); }
#else
  #include <sys/socket.h>
  #include <sys/select.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  typedef int sock_t;
  #define sock_close close
  static void net_init(void) {}
#endif
#define PORT 9000
#define GUID "258EAFA5-E914-47DA-95CA-C5AB0DC85B11"

/* ---------- SHA-1 + base64: нужны только для заголовка Sec-WebSocket-Accept ---------- */
#define ROL(x, n) (((x) << (n)) | ((x) >> (32 - (n))))
static void sha1(const unsigned char *d, int len, unsigned char *out) {     /* len <= 119 */
    unsigned h[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };
    unsigned char m[128] = {0};
    int total = ((len + 8) / 64 + 1) * 64;
    memcpy(m, d, len);
    m[len] = 0x80;
    for (int i = 0; i < 8; i++) m[total - 1 - i] = (unsigned char)(((unsigned long long)len * 8) >> (8 * i));
    for (int b = 0; b < total; b += 64) {
        unsigned w[80], a = h[0], bb = h[1], c = h[2], dd = h[3], e = h[4];
        for (int t = 0; t < 16; t++) w[t] = (unsigned)m[b + 4*t] << 24 | m[b + 4*t + 1] << 16 | m[b + 4*t + 2] << 8 | m[b + 4*t + 3];
        for (int t = 16; t < 80; t++) w[t] = ROL(w[t-3] ^ w[t-8] ^ w[t-14] ^ w[t-16], 1);
        for (int t = 0; t < 80; t++) {
            unsigned f, k;
            if (t < 20)      { f = (bb & c) | (~bb & dd);          k = 0x5A827999; }
            else if (t < 40) { f = bb ^ c ^ dd;                    k = 0x6ED9EBA1; }
            else if (t < 60) { f = (bb & c) | (bb & dd) | (c & dd); k = 0x8F1BBCDC; }
            else             { f = bb ^ c ^ dd;                    k = 0xCA62C1D6; }
            unsigned tmp = ROL(a, 5) + f + e + k + w[t];
            e = dd; dd = c; c = ROL(bb, 30); bb = a; a = tmp;
        }
        h[0] += a; h[1] += bb; h[2] += c; h[3] += dd; h[4] += e;
    }
    for (int i = 0; i < 20; i++) out[i] = (unsigned char)(h[i / 4] >> (24 - 8 * (i % 4)));
}
static void base64(const unsigned char *d, int n, char *o) {
    const char *T = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int j = 0;
    for (int i = 0; i < n; i += 3) {
        unsigned v = d[i] << 16 | (i + 1 < n ? d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0);
        o[j++] = T[v >> 18]; o[j++] = T[(v >> 12) & 63];
        o[j++] = i + 1 < n ? T[(v >> 6) & 63] : '=';
        o[j++] = i + 2 < n ? T[v & 63] : '=';
    }
    o[j] = 0;
}

/* ---------- кадры WebSocket (полезная нагрузка до 125 байт) ---------- */
static int recv_all(sock_t s, void *b, int n) {
    char *p = b;
    while (n > 0) { int k = recv(s, p, n, 0); if (k <= 0) return -1; p += k; n -= k; }
    return 0;
}

/* op: 1 текст, 8 закрытие, 9 ping, 10 pong. mask=1 - так обязан слать клиент */
static void send_frame(sock_t s, int op, const char *d, int n, int mask) {
    unsigned char f[140], key[4] = { rand() & 255, rand() & 255, rand() & 255, rand() & 255 };
    int i = 0;
    f[i++] = 0x80 | op;                          /* FIN=1 + код операции */
    f[i++] = (mask ? 0x80 : 0) | n;              /* бит MASK + длина */
    if (mask) { memcpy(f + i, key, 4); i += 4; } /* ключ маски */
    for (int k = 0; k < n; k++) f[i + k] = mask ? d[k] ^ key[k % 4] : d[k];
    send(s, (char *)f, i + n, 0);
    if (mask) {                                  /* показываем байты кадра для разбора */
        printf("[кадр] ");
        for (int k = 0; k < i + n; k++) printf("%02X ", f[k]);
        printf("\n");
    }
}

/* читает один кадр, снимает маску; возвращает длину или -1 */
static int recv_frame(sock_t s, int *op, char *buf) {
    unsigned char h[2], key[4];
    if (recv_all(s, h, 2) < 0) return -1;
    *op = h[0] & 15;
    int n = h[1] & 127;
    if (n > 125) return -1;
    if ((h[1] & 128) && recv_all(s, key, 4) < 0) return -1;
    if (recv_all(s, buf, n) < 0) return -1;
    if (h[1] & 128) for (int k = 0; k < n; k++) buf[k] ^= key[k % 4];
    buf[n] = 0;
    return n;
}
