/**
 * @file     tsort.c
 * @brief    Ring 3 tsort topological sort utility targeting POSIX.1-2024 XCU
 *
 * @copyright
 * Copyright (c) 2026 Deniz Eren <deniz.eren@outlook.com>
 * SPDX-License-Identifier: MIT
 *
 */

#include <ctype.h>
#include <errno.h>
#include <locale.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

/* need:: COMP_LIBC_0023 */

/* The -w exit status reports at most this many cycles. */
#define MAX_CYCLES_REPORTED 124

/* read_token() result states: clean end, token, stream error, or OOM. */
enum { TOK_EOF = 0, TOK_OK = 1, TOK_IO = -1, TOK_MEM = -2 };

typedef struct {
    char *name;
    size_t *adj;
    size_t adj_len;
    size_t adj_cap;
    size_t indeg;
    int visited;
} node_t;

typedef struct {
    node_t *nodes;
    size_t len;
    size_t cap;
} graph_t;

/* usage() writes the standard usage diagnostic to stderr. */
static void usage(void) {
    (void)fprintf(stderr, "tsort: usage: tsort [-w] [file]\n");
}

/* die_read() reports a stream read error with errno and exits with 1. */
static void die_read(void) {
    perror("tsort");
    exit(1);
}

/* die_oom() reports an allocation failure and exits with 1. */
static void die_oom(void) {
    errno = ENOMEM;
    perror("tsort");
    exit(1);
}

static void graph_free(graph_t *g) {
    for (size_t i = 0; i < g->len; i++) {
        free(g->nodes[i].name);
        free(g->nodes[i].adj);
    }
    free(g->nodes);
    g->nodes = NULL;
    g->len = 0;
    g->cap = 0;
}

/* graph_find_or_add() returns the node index or -1 on allocation failure. */
static long graph_find_or_add(graph_t *g, const char *name) {
    for (size_t i = 0; i < g->len; i++) {
        if (strcmp(g->nodes[i].name, name) == 0) {
            return (long)i;
        }
    }
    if (g->len == g->cap) {
        size_t ncap = (g->cap == 0) ? 16 : g->cap * 2;
        if (ncap < g->cap || ncap > SIZE_MAX / sizeof(*g->nodes)) {
            return -1;
        }
        node_t *nn = realloc(g->nodes, ncap * sizeof(*nn));
        if (!nn) {
            return -1;
        }
        (void)memset(nn + g->cap, 0, (ncap - g->cap) * sizeof(*nn));
        g->nodes = nn;
        g->cap = ncap;
    }
    char *dup = strdup(name);
    if (!dup) {
        return -1;
    }
    size_t idx = g->len++;
    g->nodes[idx].name = dup;
    return (long)idx;
}

/* graph_add_edge() adds a directed edge and returns 0 or -1 on failure. */
static int graph_add_edge(graph_t *g, size_t u, size_t v) {
    if (u == v) {
        return 0;
    }
    node_t *nu = &g->nodes[u];
    for (size_t i = 0; i < nu->adj_len; i++) {
        if (nu->adj[i] == v) {
            return 0;
        }
    }
    if (nu->adj_len == nu->adj_cap) {
        size_t ncap = (nu->adj_cap == 0) ? 8 : nu->adj_cap * 2;
        if (ncap < nu->adj_cap || ncap > SIZE_MAX / sizeof(*nu->adj)) {
            return -1;
        }
        size_t *na = realloc(nu->adj, ncap * sizeof(*na));
        if (!na) {
            return -1;
        }
        nu->adj = na;
        nu->adj_cap = ncap;
    }
    nu->adj[nu->adj_len++] = v;
    g->nodes[v].indeg++;
    return 0;
}

/*
 * graph_find_cycle() runs an iterative depth-first search over the unvisited
 * nodes. When it finds a back edge, it writes every node in the cycle to stderr
 * and returns the index of the entry node, or SIZE_MAX if none exists.
 */
static size_t graph_find_cycle(const graph_t *g) {
    if (g->len == 0) {
        return SIZE_MAX;
    }
    if (g->len > SIZE_MAX / sizeof(size_t) - 1u) {
        die_oom();
    }
    unsigned char *color = calloc(g->len, 1);
    size_t *stack = malloc((g->len + 1u) * sizeof(*stack));
    size_t *edge = malloc((g->len + 1u) * sizeof(*edge));
    if (!color || !stack || !edge) {
        free(color);
        free(stack);
        free(edge);
        die_oom();
    }
    size_t found = SIZE_MAX;
    for (size_t root = 0; root < g->len && found == SIZE_MAX; root++) {
        if (g->nodes[root].visited || color[root] != 0) {
            continue;
        }
        size_t sp = 1;
        stack[0] = root;
        edge[0] = 0;
        color[root] = 1;
        while (sp > 0 && found == SIZE_MAX) {
            size_t top = sp - 1u;
            size_t u = stack[top];
            if (edge[top] < g->nodes[u].adj_len) {
                size_t v = g->nodes[u].adj[edge[top]++];
                if (g->nodes[v].visited) {
                    continue;
                }
                if (color[v] == 1) {
                    size_t start = top;
                    while (start > 0 && stack[start] != v) {
                        start--;
                    }
                    (void)fputs("tsort: cycle in data:", stderr);
                    for (size_t k = start; k <= top; k++) {
                        (void)fprintf(stderr, " %s", g->nodes[stack[k]].name);
                    }
                    (void)fputc('\n', stderr);
                    found = v;
                    break;
                }
                if (color[v] == 0) {
                    color[v] = 1;
                    stack[sp] = v;
                    edge[sp] = 0;
                    sp++;
                }
            } else {
                color[u] = 2;
                sp--;
            }
        }
    }
    free(color);
    free(stack);
    free(edge);
    return found;
}

/* is_sep() matches <blank> and <newline> token separators. */
static int is_sep(int ch) {
    return ch == '\n' || isblank((unsigned char)ch);
}

/*
 * read_token() reads one <blank>/<newline>-separated token. It stores the token
 * in *out and returns TOK_OK, returns TOK_EOF at clean end of input, returns
 * TOK_IO on a stream read error, and returns TOK_MEM on an allocation failure.
 */
static int read_token(FILE *fp, char **out) {
    int ch = 0;
    while ((ch = fgetc(fp)) != EOF && is_sep(ch)) {
    }
    if (ch == EOF) {
        *out = NULL;
        return ferror(fp) != 0 ? TOK_IO : TOK_EOF;
    }
    size_t cap = 64;
    size_t len = 0;
    char *buf = malloc(cap);
    if (!buf) {
        return TOK_MEM;
    }
    while (ch != EOF && !is_sep(ch)) {
        if (len + 2 > cap) {
            if (cap > SIZE_MAX / 2) {
                free(buf);
                return TOK_MEM;
            }
            size_t ncap = cap * 2;
            char *nb = realloc(buf, ncap);
            if (!nb) {
                free(buf);
                return TOK_MEM;
            }
            buf = nb;
            cap = ncap;
        }
        buf[len++] = (char)ch;
        ch = fgetc(fp);
    }
    if (ch == EOF && ferror(fp) != 0) {
        free(buf);
        return TOK_IO;
    }
    buf[len] = '\0';
    *out = buf;
    return TOK_OK;
}

int main(int argc, char **argv) {
    (void)setlocale(LC_ALL, "");
    int want_w = 0;
    opterr = 0;
    int c = 0;
    while ((c = getopt(argc, argv, "w")) != -1) {
        if (c == 'w') {
            want_w = 1;
            continue;
        }
        usage();
        return 1;
    }
    if (argc - optind > 1) {
        usage();
        return 1;
    }

    FILE *fp = stdin;
    if (argc - optind == 1 && strcmp(argv[optind], "-") != 0) {
        fp = fopen(argv[optind], "rb");
        if (!fp) {
            perror(argv[optind]);
            return 1;
        }
    }

    graph_t g = {0};
    int rc = 0;
    for (;;) {
        char *a = NULL;
        int ra = read_token(fp, &a);
        if (ra == TOK_IO) {
            die_read();
        }
        if (ra == TOK_MEM) {
            die_oom();
        }
        if (ra == TOK_EOF) {
            break;
        }
        char *b = NULL;
        int rb = read_token(fp, &b);
        if (rb == TOK_IO) {
            free(a);
            die_read();
        }
        if (rb == TOK_MEM) {
            free(a);
            die_oom();
        }
        if (rb == TOK_EOF) {
            free(a);
            (void)fprintf(stderr, "tsort: odd number of tokens\n");
            rc = 1;
            break;
        }
        long u = graph_find_or_add(&g, a);
        long v = (u >= 0) ? graph_find_or_add(&g, b) : -1;
        free(a);
        free(b);
        if (u < 0 || v < 0 || graph_add_edge(&g, (size_t)u, (size_t)v) != 0) {
            die_oom();
        }
    }
    if (ferror(fp) != 0) {
        int saved_err = errno;
        if (fp != stdin) {
            (void)fclose(fp);
        }
        errno = saved_err;
        die_read();
    }
    if (fp != stdin) {
        (void)fclose(fp);
    }
    if (rc != 0) {
        graph_free(&g);
        return rc;
    }

    size_t emitted = 0;
    unsigned cycles = 0;
    while (emitted < g.len) {
        size_t pick = g.len;
        for (size_t i = 0; i < g.len; i++) {
            if (!g.nodes[i].visited && g.nodes[i].indeg == 0) {
                pick = i;
                break;
            }
        }
        if (pick == g.len) {
            cycles++;
            size_t cnode = graph_find_cycle(&g);
            if (cnode == SIZE_MAX) {
                for (size_t i = 0; i < g.len; i++) {
                    if (!g.nodes[i].visited) {
                        cnode = i;
                        break;
                    }
                }
                pick = (cnode == SIZE_MAX) ? g.len - 1 : cnode;
                (void)fprintf(stderr, "tsort: cycle in data: %s\n",
                              g.nodes[pick].name);
            } else {
                pick = cnode;
            }
        }
        g.nodes[pick].visited = 1;
        if (puts(g.nodes[pick].name) == EOF) {
            perror("stdout");
            exit(1);
        }
        emitted++;
        for (size_t j = 0; j < g.nodes[pick].adj_len; j++) {
            size_t nxt = g.nodes[pick].adj[j];
            if (!g.nodes[nxt].visited && g.nodes[nxt].indeg > 0) {
                g.nodes[nxt].indeg--;
            }
        }
    }
    if (fflush(stdout) != 0 || ferror(stdout) != 0) {
        perror("stdout");
        exit(1);
    }

    if (cycles != 0) {
        if (want_w) {
            rc = (cycles > MAX_CYCLES_REPORTED) ? MAX_CYCLES_REPORTED
                                                : (int)cycles;
        } else {
            rc = 1;
        }
    }

    graph_free(&g);
    return rc;
}
