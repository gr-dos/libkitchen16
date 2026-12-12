/* The data files of tests/scan (README.txt): reading them, running one
 * line through a scanf function with eight target buffers, and reporting
 * what differs. */

#ifndef SCAN_SDATA_H
#define SCAN_SDATA_H

#define NT   8                  /* target pointers passed to every call */
#define BUFN 520                /* bytes of each target buffer */

struct sline {
    int ret;                    /* expected return */
    unsigned used;              /* characters of the input read and kept */
    int erange;                 /* errno must be ERANGE */
    char *format;               /* unescaped (static buffers) */
    char *input;
    unsigned inlen;
    int nt;                     /* targets listed */
    char *tgt[NT];              /* hex bytes expected, "" for none */
    unsigned lineno;
};

/* The eight targets, filled with a pattern before each call. */
extern unsigned char tb[NT][BUFN];

int data_open(const char *name);
int data_next(struct sline *l);

/* Fill the targets for pass 0 or 1 (two patterns, so that every byte
 * written differs from the fill in at least one of them). */
void data_fill(int pass);

/* After pass 0: keep the targets; after pass 1: compare both passes with
 * the line. what names the function; r is its result in this pass, err
 * errno after it. Returns 1 if the line passed so far. */
int data_pass(const struct sline *l, int pass, const char *what, int r, int err);

/* Report some other failure of the line. */
void data_fail_msg(const struct sline *l, const char *what, const char *msg);

int data_done(void);

#endif
