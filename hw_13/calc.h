#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>

static const char *cp;
static jmp_buf calc_err;
static char calc_err_msg[64];
static double parse_expr(void);

static void fail(const char *msg) { strcpy(calc_err_msg, msg); longjmp(calc_err, 1); }

static void skip(void) { while (*cp == ' ') cp++; }

static double parse_num(void) {
    skip();
    if (*cp == '(') { cp++; double v = parse_expr(); skip(); if (*cp != ')') fail("ожидалась )"); cp++; return v; }
    char *end;
    double v = strtod(cp, &end);
    if (end == cp) fail("ожидалось число");
    cp = end;
    return v;
}
static double parse_term(void) {
    double v = parse_num();
    for (;;) {
        skip();
        if (*cp == '*') { cp++; v *= parse_num(); }
        else if (*cp == '/') { cp++; double d = parse_num(); if (d == 0) fail("деление на 0"); v /= d; }
        else break;
    }
    return v;
}
static double parse_expr(void) {
    double v = parse_term();
    for (;;) {
        skip();
        if (*cp == '+') { cp++; v += parse_term(); }
        else if (*cp == '-') { cp++; v -= parse_term(); }
        else break;
    }
    return v;
}

static void calc(const char *expr, char *out) {
    if (setjmp(calc_err)) { sprintf(out, "error: %s", calc_err_msg); return; }
    cp = expr;
    double v = parse_expr();
    skip();
    if (*cp != 0) { sprintf(out, "error: лишние символы у \"%s\"", cp); return; }
    if (v == (long)v) sprintf(out, "%ld", (long)v);
    else sprintf(out, "%g", v);
}
