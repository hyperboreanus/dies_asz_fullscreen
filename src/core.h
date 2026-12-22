/* Portable patching logic: no OS calls, so it can be tested on any host. */
#ifndef CORE_H
#define CORE_H

#include "patches.h"

enum { ST_ORIGINAL, ST_PATCHED, ST_UNKNOWN };

/* VirtualSize of .text before and after. The added code sits just past the
 * original end, inside space already present in the file. */
#define VS_OLD 0x0BA43Au
#define VS_NEW 0x0BB000u

static unsigned rd16(const unsigned char *p) { return p[0] | p[1] << 8; }

static unsigned rd32(const unsigned char *p)
{
    return rd16(p) | (unsigned)rd16(p + 2) << 16;
}

static void wr32(unsigned char *p, unsigned v)
{
    int i;
    for (i = 0; i < 4; i++)
        p[i] = (unsigned char)(v >> 8 * i);
}

/* Returns the section table of a 32-bit x86 PE image, or 0 if invalid. */
static unsigned char *sections(unsigned char *f, unsigned size, unsigned *count)
{
    unsigned pe, table;

    if (size < 0x1000 || rd16(f) != 0x5A4D)
        return 0;
    pe = rd32(f + 0x3C);
    if (pe > size - 0x400)
        return 0;
    if (rd32(f + pe) != 0x4550 || rd16(f + pe + 4) != 0x14C || rd16(f + pe + 24) != 0x10B)
        return 0;
    *count = rd16(f + pe + 6);
    table = pe + 24 + rd16(f + pe + 20);
    if (!*count || *count > 16 || table + 40u * *count > size)
        return 0;
    return f + table;
}

/* Maps an RVA range to a pointer into the file, or 0 if out of bounds. */
static unsigned char *at(unsigned char *f, unsigned size, unsigned rva, unsigned len)
{
    unsigned n, i;
    unsigned char *s = sections(f, size, &n);

    if (!s)
        return 0;
    for (i = 0; i < n; i++, s += 40) {
        unsigned va = rd32(s + 12), raw = rd32(s + 16), ptr = rd32(s + 20);
        if (rva >= va && rva - va < raw && len <= raw - (rva - va)) {
            if (ptr > size || rva - va + len > size - ptr)
                return 0;
            return f + ptr + (rva - va);
        }
    }
    return 0;
}

/* Is every location original, every location patched, or neither? */
static int state(unsigned char *f, unsigned size)
{
    int i, orig = 0, patched = 0;
    unsigned j;

    for (i = 0; i < NPATCH; i++) {
        unsigned char *p = at(f, size, PATCHES[i].rva, PATCHES[i].len);
        int is_orig = 1, is_new = 1;

        if (!p)
            return ST_UNKNOWN;
        for (j = 0; j < PATCHES[i].len; j++) {
            if (p[j] != PATCHES[i].orig[j]) is_orig = 0;
            if (p[j] != PATCHES[i].neu[j]) is_new = 0;
        }
        orig += is_orig;
        patched += is_new;
    }
    if (orig == NPATCH)
        return ST_ORIGINAL;
    return patched == NPATCH ? ST_PATCHED : ST_UNKNOWN;
}

/* apply=1 patches, apply=0 restores. The caller must check state() first. */
static void transform(unsigned char *f, unsigned size, int apply)
{
    int i;
    unsigned j, n;
    unsigned char *text;

    for (i = 0; i < NPATCH; i++) {
        unsigned char *p = at(f, size, PATCHES[i].rva, PATCHES[i].len);
        const unsigned char *src = apply ? PATCHES[i].neu : PATCHES[i].orig;

        for (j = 0; j < PATCHES[i].len; j++)
            p[j] = src[j];
    }
    text = sections(f, size, &n);
    if (rd32(text + 12) == 0x1000 && rd32(text + 8) == (apply ? VS_OLD : VS_NEW))
        wr32(text + 8, apply ? VS_NEW : VS_OLD);
}

#endif
