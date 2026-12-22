/* Usage: cc -Isrc tests/test_core.c -o test_core && ./test_core path/to/malie.exe
 * Needs an unpatched malie.exe; the file itself is not modified. */
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "core.h"

static unsigned char a[1 << 23], b[1 << 23];

int main(int argc, char **argv)
{
    FILE *f;
    unsigned n;

    assert(argc == 2);
    f = fopen(argv[1], "rb");
    assert(f);
    n = (unsigned)fread(a, 1, sizeof a, f);
    fclose(f);
    memcpy(b, a, n);

    assert(state(a, n) == ST_ORIGINAL);
    transform(a, n, 1);
    assert(state(a, n) == ST_PATCHED);
    transform(a, n, 0);
    assert(!memcmp(a, b, n));

    a[PATCHES[0].rva] ^= 1; /* .text file offset equals RVA in this exe */
    assert(state(a, n) == ST_UNKNOWN);
    assert(state(a, 100) == ST_UNKNOWN);
    puts("All tests passed.");
    return 0;
}
