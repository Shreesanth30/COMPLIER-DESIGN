/* symtab.h : identifier symbol table (hashing with chaining).
   The bucket array doubles when it fills, so lookup stays O(1). */
#include <stdlib.h>
#include <string.h>
struct sym { char *name; int line, uses, index; unsigned hash; struct sym *next; };
static struct sym **htab, **order;       /* buckets; entries by index */
static size_t hsize = 0, ocap = 0;
static int n_syms = 0;

static void grow(void)
{
    size_t ns = hsize ? hsize * 2 : 1024;
    struct sym **nt = calloc(ns, sizeof *nt);
    for (int i = 0; i < n_syms; i++) {
        struct sym *p = order[i];
        p->next = nt[p->hash & (ns - 1)]; nt[p->hash & (ns - 1)] = p;
    }
    free(htab); htab = nt; hsize = ns;
}

static int install_id(const char *s, int len, int line)
{
    unsigned h = 2166136261u;                    /* FNV-1a hash */
    for (int i = 0; i < len; i++) h = (h ^ (unsigned char)s[i]) * 16777619u;
    if ((size_t)n_syms * 4 >= hsize * 3) grow();
    for (struct sym *p = htab[h & (hsize - 1)]; p; p = p->next)
        if (p->hash == h && !strncmp(p->name, s, len) && !p->name[len]) {
            p->uses++; return p->index; }
    struct sym *p = malloc(sizeof *p);
    p->name = strndup(s, len); p->hash = h; p->line = line; p->uses = 1;
    p->index = n_syms + 1;
    p->next = htab[h & (hsize - 1)]; htab[h & (hsize - 1)] = p;
    if ((size_t)n_syms == ocap) {
        ocap = ocap ? ocap * 2 : 1024;
        order = realloc(order, ocap * sizeof *order);
    }
    order[n_syms++] = p;
    return p->index;
}
