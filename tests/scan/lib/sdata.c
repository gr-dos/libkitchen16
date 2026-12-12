#include <errno.h>
#include <stdio.h>
#include "sdata.h"
#include "testio.h"

#define MAXLINE 3100
#define MAXREPORT 20

unsigned char tb[NT][BUFN];
static unsigned char keep[NT][BUFN];
static unsigned keeplen[NT];

static FILE *fp;
static const char *fname;
static char line[MAXLINE];
static char fbuf[MAXLINE];
static char ibuf[MAXLINE];
static unsigned lineno;
static unsigned failures;
static const unsigned char pat[2] = { 0xA5, 0x5A };

static void where(unsigned n, const char *what)
{
    t_puts("not ok ");
    t_puts(fname);
    t_puts(":");
    t_putu(n);
    t_puts(" ");
    t_puts(what);
    t_puts(": ");
}

static void puthex8(unsigned v)
{
    char s[3];

    s[0] = "0123456789abcdef"[(v >> 4) & 15];
    s[1] = "0123456789abcdef"[v & 15];
    s[2] = 0;
    t_puts(s);
}

static void putint(int v)
{
    if (v < 0) {
        t_puts("-");
        t_putu((unsigned)-v);
    } else
        t_putu((unsigned)v);
}

int data_open(const char *name)
{
    fname = name;
    fp = fopen(name, "r");
    if (fp == 0) {
        t_puts("cannot open ");
        t_puts(name);
        t_puts("\r\n");
        failures++;
        return 1;
    }
    return 0;
}

static int hexval(int c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return -1;
}

/* Unescape the field at *pp (to a space or the end) into out. */
static int field(char **pp, char *out, unsigned *len)
{
    char *p = *pp, *q = out;
    int h, g;

    if (p[0] == '@' && (p[1] == ' ' || p[1] == 0)) {
        p++;
    } else {
        while (*p && *p != ' ') {
            if (*p == '\\') {
                if (p[1] != 'x' || (h = hexval(p[2])) < 0 || (g = hexval(p[3])) < 0)
                    return 0;
                *q++ = (char)(h * 16 + g);
                p += 4;
            } else
                *q++ = *p++;
        }
    }
    *q = 0;
    if (len)
        *len = (unsigned)(q - out);
    if (*p == ' ')
        p++;
    *pp = p;
    return 1;
}

static int number(char **pp, int *v)
{
    char *p = *pp;
    int neg = 0, any = 0;
    unsigned n = 0;

    if (*p == '-') {
        neg = 1;
        p++;
    }
    while (*p >= '0' && *p <= '9') {
        n = n * 10 + (*p++ - '0');
        any = 1;
    }
    if (!any || *p++ != ' ')
        return 0;
    *v = neg ? -(int)n : (int)n;
    *pp = p;
    return 1;
}

static int parse(struct sline *l)
{
    char *p = line;
    int v;

    if (!number(&p, &l->ret))
        return 0;
    if (!number(&p, &v))
        return 0;
    l->used = (unsigned)v;
    if (*p != 'R' && *p != '-')
        return 0;
    l->erange = *p == 'R';
    p++;
    if (*p++ != ' ')
        return 0;
    if (!field(&p, fbuf, 0) || !field(&p, ibuf, &l->inlen))
        return 0;
    l->format = fbuf;
    l->input = ibuf;
    l->nt = 0;
    while (*p) {
        if (l->nt == NT)
            return 0;
        l->tgt[l->nt++] = p;
        while (*p && *p != ' ')
            p++;
        if (*p == ' ')
            *p++ = 0;
    }
    for (v = 0; v < l->nt; v++)
        if (l->tgt[v][0] == '.')
            l->tgt[v] = "";
    return 1;
}

int data_next(struct sline *l)
{
    unsigned n;

    for (;;) {
        if (fp == 0 || fgets(line, sizeof line, fp) == 0)
            return 0;
        lineno++;
        n = 0;
        while (line[n])
            n++;
        while (n > 0 && (line[n - 1] == '\n' || line[n - 1] == '\r'))
            line[--n] = '\0';
        if (n == 0 || line[0] == '#')
            continue;
        l->lineno = lineno;
        if (parse(l))
            return 1;
        if (failures++ < MAXREPORT) {
            where(lineno, "data");
            t_puts("malformed line\r\n");
        }
    }
}

void data_fill(int pass)
{
    unsigned k, i;

    for (k = 0; k < NT; k++)
        for (i = 0; i < BUFN; i++)
            tb[k][i] = pat[pass];
}

/* How many bytes of target k were written in this pass (to the last). */
static unsigned written(int k, int pass)
{
    unsigned i = BUFN;

    while (i > 0 && tb[k][i - 1] == pat[pass])
        i--;
    return i;
}

void data_fail_msg(const struct sline *l, const char *what, const char *msg)
{
    if (failures++ >= MAXREPORT)
        return;
    where(l->lineno, what);
    t_puts(msg);
    t_puts("\r\n");
}

static int fail_r(const struct sline *l, const char *what, int r, int err)
{
    if (failures++ >= MAXREPORT)
        return 0;
    where(l->lineno, what);
    t_puts("returned ");
    putint(r);
    t_puts(" errno ");
    putint(err);
    t_puts(", expected ");
    putint(l->ret);
    t_puts(l->erange ? " ERANGE\r\n" : " no error\r\n");
    return 0;
}

int data_pass(const struct sline *l, int pass, const char *what, int r, int err)
{
    int k;
    unsigned i, n, want;
    const char *h;

    if (r != l->ret || err != (l->erange ? ERANGE : 0))
        return fail_r(l, what, r, err);
    if (pass == 0) {
        for (k = 0; k < NT; k++) {
            keeplen[k] = written(k, 0);
            for (i = 0; i < BUFN; i++)
                keep[k][i] = tb[k][i];
        }
        return 1;
    }
    for (k = 0; k < NT; k++) {
        n = written(k, 1);
        if (keeplen[k] > n)
            n = keeplen[k];
        h = k < l->nt ? l->tgt[k] : "";
        want = 0;
        while (h[want])
            want++;
        want /= 2;
        for (i = 0; i < n && i < want; i++) {
            unsigned e = (unsigned)(hexval(h[2 * i]) * 16 + hexval(h[2 * i + 1]));

            if (tb[k][i] != e || keep[k][i] != e)
                break;
        }
        if (n != want || i != n) {
            if (failures++ < MAXREPORT) {
                where(l->lineno, what);
                t_puts("target ");
                t_putu((unsigned)k);
                t_puts(" got ");
                for (i = 0; i < n && i < 24; i++)
                    puthex8(tb[k][i]);
                t_puts(n > 24 ? "... expected " : " expected ");
                for (i = 0; i < want && i < 24; i++)
                    puthex8((unsigned)(hexval(h[2 * i]) * 16 + hexval(h[2 * i + 1])));
                t_puts("\r\n");
            }
            return 0;
        }
    }
    return 1;
}

int data_done(void)
{
    if (fp)
        fclose(fp);
    if (failures == 0) {
        t_puts("ok\r\n");
        return 0;
    }
    if (failures > MAXREPORT) {
        t_putu(failures);
        t_puts(" failures\r\n");
    }
    return 1;
}
