/* bench.c - сравнение Protobuf и JSON: размер и скорость (кодирование + разбор) */
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef struct { int id; char name[32]; char email[48]; int age; int score; } Person;

/* ---------- Protobuf: тег = (номер поля << 3) | тип; тип 0 = число, 2 = строка ---------- */
static int put_num(unsigned char *o, unsigned v) {          /* varint: по 7 бит, старший бит = "есть ещё байт" */
    int n = 0;
    while (v >= 128) { o[n++] = (v & 127) | 128; v >>= 7; }
    o[n++] = v;
    return n;
}
static int put_str(unsigned char *o, int tag, const char *s) {
    int n = 0, len = (int)strlen(s);
    o[n++] = tag; o[n++] = len;                              /* строки короче 128 байт */
    memcpy(o + n, s, len);
    return n + len;
}
static int pb_encode(const Person *p, unsigned char *o) {
    int n = 0;
    o[n++] = 0x08; n += put_num(o + n, p->id);               /* поле 1 */
    n += put_str(o + n, 0x12, p->name);                      /* поле 2 */
    n += put_str(o + n, 0x1A, p->email);                     /* поле 3 */
    o[n++] = 0x20; n += put_num(o + n, p->age);              /* поле 4 */
    o[n++] = 0x28; n += put_num(o + n, p->score);            /* поле 5 */
    return n;
}
static int get_num(const unsigned char *b, int *i) {
    int v = 0, shift = 0;
    while (b[*i] & 128) { v |= (b[(*i)++] & 127) << shift; shift += 7; }
    return v | (b[(*i)++] << shift);
}
static void pb_decode(const unsigned char *b, int n, Person *p) {
    int i = 0;
    while (i < n) {
        int tag = b[i++];
        if (tag == 0x08) p->id = get_num(b, &i);
        else if (tag == 0x20) p->age = get_num(b, &i);
        else if (tag == 0x28) p->score = get_num(b, &i);
        else {                                               /* 0x12 или 0x1A: строка */
            int len = b[i++];
            char *dst = tag == 0x12 ? p->name : p->email;
            memcpy(dst, b + i, len); dst[len] = 0;
            i += len;
        }
    }
}

/* ---------- JSON ---------- */
static int json_encode(const Person *p, char *o) {
    return sprintf(o, "{\"id\":%d,\"name\":\"%s\",\"email\":\"%s\",\"age\":%d,\"score\":%d}",
                   p->id, p->name, p->email, p->age, p->score);
}
static void json_decode(const char *s, Person *p) {
    sscanf(s, "{\"id\":%d,\"name\":\"%31[^\"]\",\"email\":\"%47[^\"]\",\"age\":%d,\"score\":%d}",
           &p->id, p->name, p->email, &p->age, &p->score);
}

int main(void) {
    Person p = { 123456, "Ivan Petrov", "ivan.petrov@example.com", 30, 98765 }, q;
    unsigned char pb[200];
    char js[200];
    int N = 1000000, pb_len = pb_encode(&p, pb), js_len = json_encode(&p, js);

    pb_decode(pb, pb_len, &q);
    printf("проверка protobuf: id=%d name=%s email=%s age=%d score=%d\n", q.id, q.name, q.email, q.age, q.score);
    json_decode(js, &q);
    printf("проверка JSON:     id=%d name=%s email=%s age=%d score=%d\n\n", q.id, q.name, q.email, q.age, q.score);
    printf("размер: protobuf = %d байт, JSON = %d байт\n\n", pb_len, js_len);

    volatile int sink = 0;
    clock_t t;

    t = clock(); for (int i = 0; i < N; i++) { p.id = i; sink += pb_encode(&p, pb); }
    printf("protobuf кодирование %d раз: %.0f мс\n", N, (clock() - t) * 1000.0 / CLOCKS_PER_SEC);
    t = clock(); for (int i = 0; i < N; i++) { p.id = i; sink += json_encode(&p, js); }
    printf("JSON     кодирование %d раз: %.0f мс\n", N, (clock() - t) * 1000.0 / CLOCKS_PER_SEC);

    pb_len = pb_encode(&p, pb); js_len = json_encode(&p, js);
    t = clock(); for (int i = 0; i < N; i++) { pb_decode(pb, pb_len, &q); sink += q.id; }
    printf("protobuf разбор      %d раз: %.0f мс\n", N, (clock() - t) * 1000.0 / CLOCKS_PER_SEC);
    t = clock(); for (int i = 0; i < N; i++) { json_decode(js, &q); sink += q.id; }
    printf("JSON     разбор      %d раз: %.0f мс\n", N, (clock() - t) * 1000.0 / CLOCKS_PER_SEC);
    return 0;
}
