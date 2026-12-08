/**
 * @file     tr.c
 * @brief    Ring 3 tr utility targeting POSIX.1-2024 XCU (-c, -C, -d, -s)
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <ctype.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0020 */

/* Largest repeat count in a [c*n] notation, guards allocation growth. */
#define TR_MAX_REPEAT (1u << 28)

/* Case class indexes used to pair [:upper:] with [:lower:] in string2. */
#define TR_CLASS_LOWER 6
#define TR_CLASS_UPPER 10

typedef struct {
    uint8_t *data;
    size_t len;
    size_t cap;
} byte_vec_t;

typedef struct {
    int kind;   /* 0 = character class, 1 = equivalence class */
    int idx;    /* class index, or -1 for equivalence classes */
    size_t pos; /* expanded start offset in the set */
} set_tok_t;

typedef struct {
    set_tok_t *items;
    size_t len;
    size_t cap;
} tok_list_t;

static const char *g_err = "invalid set specification";

static int bv_reserve(byte_vec_t *v, size_t need) {
    if (need <= v->cap) {
        return 0;
    }
    size_t ncap = (v->cap == 0u) ? 64u : v->cap;
    while (ncap < need) {
        if (ncap > SIZE_MAX / 2u) {
            ncap = need;
            break;
        }
        ncap *= 2u;
    }
    uint8_t *nd = (uint8_t *)realloc(v->data, ncap);
    if (!nd) {
        g_err = "out of memory";
        return -1;
    }
    v->data = nd;
    v->cap = ncap;
    return 0;
}

static int bv_push(byte_vec_t *v, uint8_t b) {
    if (bv_reserve(v, v->len + 1u) != 0) {
        return -1;
    }
    v->data[v->len++] = b;
    return 0;
}

static int tok_push(tok_list_t *t, set_tok_t item) {
    if (t == NULL) {
        return 0;
    }
    if (t->len >= t->cap) {
        if (t->cap > SIZE_MAX / (2u * sizeof(*t->items))) {
            g_err = "out of memory";
            return -1;
        }
        size_t ncap = (t->cap == 0u) ? 8u : (t->cap * 2u);
        set_tok_t *ni = (set_tok_t *)realloc(t->items, ncap * sizeof(*ni));
        if (!ni) {
            g_err = "out of memory";
            return -1;
        }
        t->items = ni;
        t->cap = ncap;
    }
    t->items[t->len++] = item;
    return 0;
}

static int class_index(const char *name, size_t nlen) {
    static const char *names[12] = {"alnum", "alpha", "blank", "cntrl",
                                    "digit", "graph", "lower", "print",
                                    "punct", "space", "upper", "xdigit"};
    for (int i = 0; i < 12; i++) {
        if (strlen(names[i]) == nlen && memcmp(name, names[i], nlen) == 0) {
            return i;
        }
    }
    return -1;
}

static int class_match(int idx, int c) {
    switch (idx) {
    case 0:
        return isalnum(c);
    case 1:
        return isalpha(c);
    case 2:
        return isblank(c);
    case 3:
        return iscntrl(c);
    case 4:
        return isdigit(c);
    case 5:
        return isgraph(c);
    case 6:
        return islower(c);
    case 7:
        return isprint(c);
    case 8:
        return ispunct(c);
    case 9:
        return isspace(c);
    case 10:
        return isupper(c);
    default:
        return isxdigit(c);
    }
}

static int append_class(byte_vec_t *v, int idx) {
    for (int c = 0; c < 256; c++) {
        if (class_match(idx, c) != 0 && bv_push(v, (uint8_t)c) != 0) {
            return -1;
        }
    }
    return 0;
}

/* Parse one backslash escape. Octal escapes hold one to three octal digits and
 * must stay inside the 0 to 0377 byte range. */
static int parse_escape(const char **pp, uint8_t *out) {
    const char *p = *pp;
    if (*p == '\0') {
        *out = (uint8_t)'\\';
        *pp = p;
        return 0;
    }
    if (*p >= '0' && *p <= '7') {
        unsigned val = 0u;
        for (int k = 0; k < 3 && *p >= '0' && *p <= '7'; k++, p++) {
            val = val * 8u + (unsigned)(*p - '0');
        }
        if (val > 255u) {
            g_err = "octal escape out of range";
            return -1;
        }
        *out = (uint8_t)val;
        *pp = p;
        return 0;
    }
    switch (*p) {
    case 'a':
        *out = '\a';
        break;
    case 'b':
        *out = '\b';
        break;
    case 'f':
        *out = '\f';
        break;
    case 'n':
        *out = '\n';
        break;
    case 'r':
        *out = '\r';
        break;
    case 't':
        *out = '\t';
        break;
    case 'v':
        *out = '\v';
        break;
    default:
        *out = (uint8_t)*p;
        break;
    }
    *pp = p + 1;
    return 0;
}

/* Parse one literal or escaped set element. */
static int parse_elem(const char **pp, uint8_t *out) {
    const char *p = *pp;
    if (*p == '\\') {
        p++;
        if (parse_escape(&p, out) != 0) {
            return -1;
        }
    } else {
        *out = (uint8_t)*p;
        p++;
    }
    *pp = p;
    return 0;
}

/* Expand one set specification into v. When trans is set, the string is string2
 * of the translation form, so it allows the [c*n] repeat notations, only the
 * case classes, and no equivalence classes. Bracket notations stay literal
 * characters in string1 and in the squeeze-only string2. */
static int expand_set(const char *spec, byte_vec_t *v, size_t target_len,
                      int trans, tok_list_t *toks) {
    memset(v, 0, sizeof(*v));
    if (toks != NULL) {
        toks->items = NULL;
        toks->len = 0u;
        toks->cap = 0u;
    }
    int filler_seen = 0;
    uint8_t fill_char = 0u;
    size_t fill_pos = 0u;
    const char *p = spec;
    while (*p != '\0') {
        if (p[0] == '[') {
            if (p[1] == ':') {
                const char *end = strstr(p + 2, ":]");
                if (end != NULL) {
                    int idx = class_index(p + 2, (size_t)(end - (p + 2)));
                    if (idx < 0) {
                        g_err = "unknown character class";
                        return -1;
                    }
                    if (trans && idx != TR_CLASS_LOWER &&
                        idx != TR_CLASS_UPPER) {
                        g_err = "character class not allowed in string2";
                        return -1;
                    }
                    size_t start_pos = v->len;
                    if (append_class(v, idx) != 0) {
                        return -1;
                    }
                    if (tok_push(toks, (set_tok_t){0, idx, start_pos}) != 0) {
                        return -1;
                    }
                    p = end + 2;
                    continue;
                }
            } else if (p[1] == '=') {
                const char *q = p + 2;
                uint8_t ec = 0u;
                int got = 0;
                if (*q == '\\') {
                    q++;
                    got = 1;
                    if (parse_escape(&q, &ec) != 0) {
                        return -1;
                    }
                } else if (*q != '\0') {
                    ec = (uint8_t)*q++;
                    got = 1;
                }
                if (got && *q == '=' && q[1] == ']') {
                    if (trans) {
                        g_err = "equivalence class not allowed in string2";
                        return -1;
                    }
                    size_t start_pos = v->len;
                    if (bv_push(v, ec) != 0) {
                        return -1;
                    }
                    if (tok_push(toks, (set_tok_t){1, -1, start_pos}) != 0) {
                        return -1;
                    }
                    p = q + 2;
                    continue;
                }
            } else if (trans && p[1] != '\0') {
                const char *q = p + 1;
                uint8_t xch = 0u;
                if (*q == '\\') {
                    q++;
                    if (parse_escape(&q, &xch) != 0) {
                        return -1;
                    }
                } else {
                    xch = (uint8_t)*q++;
                }
                if (*q == '*') {
                    q++;
                    if (*q == ']') {
                        if (filler_seen) {
                            g_err = "only one repeat filler is allowed";
                            return -1;
                        }
                        filler_seen = 1;
                        fill_char = xch;
                        fill_pos = v->len;
                        p = q + 1u;
                        continue;
                    }
                    int base = (*q == '0') ? 8 : 10;
                    size_t rep = 0u;
                    const char *s = q;
                    if (*s < '0' || *s > '9') {
                        g_err = "invalid repeat count";
                        return -1;
                    }
                    while (*s >= '0' && *s <= '9') {
                        unsigned d = (unsigned)(*s - '0');
                        if (d >= (unsigned)base) {
                            g_err = "invalid repeat count";
                            return -1;
                        }
                        rep = rep * (size_t)base + d;
                        if (rep > TR_MAX_REPEAT) {
                            g_err = "repeat count too large";
                            return -1;
                        }
                        s++;
                    }
                    if (*s != ']') {
                        g_err = "invalid repeat notation";
                        return -1;
                    }
                    if (rep == 0u) {
                        if (filler_seen) {
                            g_err = "only one repeat filler is allowed";
                            return -1;
                        }
                        filler_seen = 1;
                        fill_char = xch;
                        fill_pos = v->len;
                    } else {
                        for (size_t k = 0u; k < rep; k++) {
                            if (bv_push(v, xch) != 0) {
                                return -1;
                            }
                        }
                    }
                    p = s + 1;
                    continue;
                }
            }
        }
        uint8_t c1 = 0u;
        if (parse_elem(&p, &c1) != 0) {
            return -1;
        }
        if (*p == '-' && p[1] != '\0') {
            p++;
            uint8_t c2 = 0u;
            if (parse_elem(&p, &c2) != 0) {
                return -1;
            }
            if (c2 < c1) {
                g_err = "invalid character range";
                return -1;
            }
            for (unsigned c = c1; c <= c2; c++) {
                if (bv_push(v, (uint8_t)c) != 0) {
                    return -1;
                }
            }
        } else if (bv_push(v, c1) != 0) {
            return -1;
        }
    }
    if (filler_seen && target_len > v->len) {
        size_t pad = target_len - v->len;
        if (bv_reserve(v, v->len + pad) != 0) {
            return -1;
        }
        memmove(v->data + fill_pos + pad, v->data + fill_pos,
                v->len - fill_pos);
        memset(v->data + fill_pos, fill_char, pad);
        v->len += pad;
        if (toks != NULL) {
            for (size_t i = 0u; i < toks->len; i++) {
                if (toks->items[i].pos >= fill_pos) {
                    toks->items[i].pos += pad;
                }
            }
        }
    }
    return 0;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int opt_c = 0;
    int opt_d = 0;
    int opt_s = 0;
    int opt;
    opterr = 0;
    while ((opt = getopt(argc, argv, "cCds")) != -1) {
        switch (opt) {
        case 'c':
        case 'C':
            opt_c = 1;
            break;
        case 'd':
            opt_d = 1;
            break;
        case 's':
            opt_s = 1;
            break;
        default:
            (void)fprintf(stderr, "tr: invalid option -- '%c'\n", optopt);
            return 1;
        }
    }

    int rem = argc - optind;
    int trans = (!opt_d && rem == 2);
    int set_err = 0;
    if (rem < 1 || (opt_d && !opt_s && rem != 1) ||
        (opt_d && opt_s && rem != 2) || (!opt_d && !opt_s && rem != 2) ||
        (!opt_d && opt_s && (rem < 1 || rem > 2))) {
        (void)fprintf(stderr, "tr: invalid operand count\n");
        return 1;
    }

    byte_vec_t s1 = {0};
    byte_vec_t s2 = {0};
    tok_list_t t1 = {0};
    tok_list_t t2 = {0};
    int rc = 1;
    if (expand_set(argv[optind], &s1, 0u, 0, &t1) != 0) {
        set_err = 1;
        goto done;
    }
    if (opt_c) {
        uint8_t present[256] = {0};
        for (size_t i = 0u; i < s1.len; i++) {
            present[s1.data[i]] = 1u;
        }
        s1.len = 0u;
        for (int c = 0; c < 256; c++) {
            if (!present[c] && bv_push(&s1, (uint8_t)c) != 0) {
                set_err = 1;
                goto done;
            }
        }
    }
    if (rem == 2) {
        if (expand_set(argv[optind + 1], &s2, s1.len, trans, &t2) != 0) {
            set_err = 1;
            goto done;
        }
        if (trans) {
            if (s1.len > 0u && s2.len == 0u) {
                g_err = "empty string2 operand";
                set_err = 1;
                goto done;
            }
            for (size_t i = 0u; i < t2.len; i++) {
                if (opt_c) {
                    g_err = "case class not allowed with -c or -C";
                    set_err = 1;
                    goto done;
                }
                int want = (t2.items[i].idx == TR_CLASS_LOWER) ? TR_CLASS_UPPER
                                                               : TR_CLASS_LOWER;
                int matched = 0;
                for (size_t j = 0u; j < t1.len; j++) {
                    if (t1.items[j].kind == 0 && t1.items[j].idx == want &&
                        t1.items[j].pos == t2.items[i].pos) {
                        matched = 1;
                        break;
                    }
                }
                if (!matched) {
                    g_err = "case class not aligned with string1";
                    set_err = 1;
                    goto done;
                }
            }
        }
    }

    uint8_t del_tbl[256] = {0};
    uint8_t sqz_tbl[256] = {0};
    uint8_t map_tbl[256];
    for (int c = 0; c < 256; c++) {
        map_tbl[c] = (uint8_t)c;
    }

    if (opt_d) {
        for (size_t i = 0u; i < s1.len; i++) {
            del_tbl[s1.data[i]] = 1u;
        }
        if (opt_s) {
            for (size_t i = 0u; i < s2.len; i++) {
                sqz_tbl[s2.data[i]] = 1u;
            }
        }
    } else if (trans) {
        if (s2.len > 0u) {
            for (size_t i = 0u; i < s1.len; i++) {
                uint8_t dst = (i < s2.len) ? s2.data[i] : s2.data[s2.len - 1u];
                map_tbl[s1.data[i]] = dst;
            }
        }
        if (opt_s) {
            for (size_t i = 0u; i < s2.len; i++) {
                sqz_tbl[s2.data[i]] = 1u;
            }
        }
    } else if (opt_s) {
        for (size_t i = 0u; i < s1.len; i++) {
            sqz_tbl[s1.data[i]] = 1u;
        }
    }

    int prev = -1;
    int ch;
    while ((ch = getchar()) != EOF) {
        uint8_t b = (uint8_t)ch;
        if (opt_d && del_tbl[b]) {
            continue;
        }
        b = map_tbl[b];
        if (opt_s && sqz_tbl[b] && prev == (int)b) {
            continue;
        }
        if (putchar(b) == EOF) {
            (void)fprintf(stderr, "tr: write error\n");
            goto done;
        }
        prev = (int)b;
    }
    if (ferror(stdin) != 0) {
        (void)fprintf(stderr, "tr: read error\n");
        goto done;
    }
    if (ferror(stdout) != 0 || fflush(stdout) != 0) {
        (void)fprintf(stderr, "tr: write error\n");
        goto done;
    }
    rc = 0;

done:
    if (set_err) {
        (void)fprintf(stderr, "tr: %s\n", g_err);
    }
    free(s1.data);
    free(s2.data);
    free(t1.items);
    free(t2.items);
    return rc;
}
