extern int largest;
/* no more than 1 MB: the loop this file is known for goes on until memory ends */
static inline void *cap_(size_t n) { if ((int)n > largest) largest = n; return n > 1 << 20 ? NULL : malloc(n); }
#define lws_malloc(n, r) cap_(n)
#define lws_zalloc(n, r) calloc(1, n)
#define lws_free(p) free(p)
#define lws_realloc(p, n, r) realloc(p, n)
