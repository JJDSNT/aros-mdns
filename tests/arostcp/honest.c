/* honest.c - linked into every test by build-tests.sh, in front of two of
 * CUnit's functions (ld --wrap), so the tests' sources stay as they are, those
 * of older branches too. CUnit counts a test that checked nothing as passed.
 * Here it says so, in the form that summary.sh reads as a skip:
 *   - CU_PASS("... skipping"), as tests did before ST_SKIP() (socktest.h);
 *   - a test that came back without one check and without a word: a condition
 *     that was wrongly false, a variable overwritten.
 * What it cannot see: a test that checks something, and not what it is for. */
#include <stdio.h>
#include <string.h>
#include <CUnit/Basic.h>

CU_BOOL __real_CU_assertImplementation(CU_BOOL, unsigned int, const char *, const char *, const char *, CU_BOOL);
CU_ErrorCode __real_CU_basic_run_tests(void);

#define MAX 256
static CU_pTest seen[MAX];      /* checked something, or said why not */
static int nseen;

static int is_seen(CU_pTest t)
{
    int i;

    for (i = 0; i < nseen; i++)
        if (seen[i] == t)
            return 1;
    return 0;
}

CU_BOOL __wrap_CU_assertImplementation(CU_BOOL v, unsigned int line, const char *cond, const char *file, const char *fn, CU_BOOL fatal)
{
    CU_pTest t = CU_get_current_test();

    /* ST_SKIP() has printed its line; a CU_PASS() of another kind is a check */
    if (strncmp(cond, "CU_PASS(", 8) == 0 && strstr(cond, "skipping") != NULL)
        printf("\nSKIP %s: %s\n", t != NULL ? t->pName : "?", cond);
    if (nseen < MAX && !is_seen(t))
        seen[nseen++] = t;
    return __real_CU_assertImplementation(v, line, cond, file, fn, fatal);
}

CU_ErrorCode __wrap_CU_basic_run_tests(void)
{
    CU_ErrorCode r = __real_CU_basic_run_tests();
    CU_pTestRegistry reg = CU_get_registry();
    CU_pSuite s;
    CU_pTest t;

    for (s = reg != NULL ? reg->pSuite : NULL; s != NULL; s = s->pNext)
        for (t = s->pTest; t != NULL; t = t->pNext)
            if (!is_seen(t))
                printf("\nSKIP %s: it made no check\n", t->pName);
    return r;
}
