#include <stdio.h>
#include <string.h>
#include <ctype.h>

typedef struct { const char *name; const char *role; } Row;
static Row users[] = { {"alice","user"}, {"bob","user"}, {"admin","admin"} };
#define N 3

static void skip_ws(const char **p) { while (**p == ' ') (*p)++; }

static int read_quoted(const char **p, char *out) {
    const char *s = *p;
    if (*s != '\'') return 0;
    s++;
    int i = 0;
    while (*s && *s != '\'') out[i++] = *s++;
    out[i] = 0;
    if (*s != '\'') return 0;
    *p = s + 1;
    return 1;
}

static int eval_term(const char **p, const Row *row) {
    char left[64], right[64];
    skip_ws(p);
    if (!strncmp(*p, "name", 4) && !isalnum((unsigned char)(*p)[4])) {
        *p += 4;
        strcpy(left, row->name);
    } else if (!read_quoted(p, left)) return 0;
    skip_ws(p);
    if (**p != '=') return 0;
    (*p)++;
    skip_ws(p);
    if (!strncmp(*p, "name", 4) && !isalnum((unsigned char)(*p)[4])) {
        *p += 4;
        strcpy(right, row->name);
    } else if (!read_quoted(p, right)) return 0;
    return strcmp(left, right) == 0;
}

static int eval_where(const char *clause, const Row *row) {
    const char *p = clause;
    int result = eval_term(&p, row);
    for (;;) {
        skip_ws(&p);
        if (strncmp(p, "OR", 2)) break;
        p += 2;
        result = eval_term(&p, row) || result;
    }
    return result;
}

static void run_query(const char *label, const char *name_value, int safe) {
    char where[160];
    printf("== %s ==\n", label);
    if (safe) {
        printf("   query: name = ?  (parameter: \"%s\")\n", name_value);
    } else {
        sprintf(where, "name = '%s'", name_value);
        printf("   query: %s\n", where);
    }
    int found = 0;
    for (int i = 0; i < N; i++) {
        int match = safe ? strcmp(users[i].name, name_value) == 0 : eval_where(where, &users[i]);
        if (match) { printf("   -> %s (%s)\n", users[i].name, users[i].role); found++; }
    }
    if (!found) printf("   -> nothing found\n");
    printf("\n");
}

int main(void) {
    const char *legit = "alice";
    const char *injection = "x' OR 'a'='a";

    run_query("Vulnerable query, normal name", legit, 0);
    run_query("Vulnerable query, injection (expected 1 user, got all)", injection, 0);
    run_query("Parameterized query, same name", legit, 1);
    run_query("Parameterized query, same injection (string is not executed, searched literally)", injection, 1);
    return 0;
}