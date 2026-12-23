/*
 * skipcheck.c - the skip convention of socktest.h, checked by itself: what
 * ST_SKIP() and ST_SKIP_PART() print, that CUnit goes on as before, and that
 * summary.sh reads it right. Needs no stack. Built once per CASE by
 * skipcheck.sh; four of the cases fail on purpose.
 */
#include "socktest.h"
#include <proto/dos.h>

struct Library *SocketBase = NULL;

static int run;         /* 0 in the first of the two runs, 1 in the second */

static void testGOOD(void) { CU_ASSERT_EQUAL(1 + 1, 2); }
static void testSKIP(void) { ST_SKIP("nothing here"); }
static void testPART(void) { CU_ASSERT_EQUAL(2 + 2, 4); ST_SKIP_PART("only half here"); }
static void testFAIL_SKIP(void) { CU_ASSERT_EQUAL(1, 2); ST_SKIP("gone after a failure"); }
static void testFAIL_PART(void) { CU_ASSERT_EQUAL(3, 4); ST_SKIP_PART("gone after a failure"); }
static void testPART_FAIL(void) { ST_SKIP_PART("half gone"); CU_ASSERT_EQUAL(5, 6); }
static void testMANY(void) { ST_SKIP_PART("first"); CU_ASSERT(1); ST_SKIP_PART("second"); }
static void testHANG(void) { for (;;) Delay(50); }
static void testLATE(void) { CU_ASSERT_EQUAL(run, 0); }
static void testSILENT(void) { }
static void testOLD(void) { CU_PASS("no interface - skipping"); }
static void testLATESKIP(void) { if (run) ST_SKIP("gone meanwhile"); else CU_ASSERT(1); }

static const struct { const char *name; CU_TestFunc f; } tests[] = {
#if CASE == 1           /* pass */
    { "good one", testGOOD }, { "good two", testGOOD },
#elif CASE == 2         /* skip */
    { "skip one", testSKIP }, { "skip two", testSKIP },
#elif CASE == 3         /* part */
    { "good one", testGOOD }, { "skip one", testSKIP }, { "part one", testPART },
    { "many", testMANY },
#elif CASE == 4         /* fail */
    { "good one", testGOOD }, { "fail, then skip", testFAIL_SKIP },
    { "fail, then part", testFAIL_PART }, { "part, then fail", testPART_FAIL },
    { "skip one", testSKIP },
#elif CASE == 5         /* failonly: every test skips, one failed before */
    { "skip one", testSKIP }, { "fail, then skip", testFAIL_SKIP },
#elif CASE == 6         /* late: a failure, and a skip, in the second run only */
    { "late failure", testLATE }, { "late skip", testLATESKIP },
#elif CASE == 7         /* crash: never ends */
    { "good one", testGOOD }, { "hangs", testHANG },
#elif CASE == 8         /* silent: skips that CUnit calls passed (honest.c) */
    { "good one", testGOOD }, { "checks nothing", testSILENT }, { "old form", testOLD },
#endif
};

int main(void)
{
    CU_pSuite p;
    unsigned int i;

    if (CU_initialize_registry() != CUE_SUCCESS)
        return CU_get_error();
    p = CU_add_suite("SKIPCHECK_Suite", NULL, NULL);
    for (i = 0; p != NULL && i < sizeof(tests) / sizeof(tests[0]); i++)
        CU_add_test(p, tests[i].name, tests[i].f);
    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();
    run = 1;
    CU_basic_set_mode(CU_BRM_SILENT);
    CU_set_output_filename("Skipcheck");
    CU_automated_enable_junit_xml(CU_TRUE);
    CU_automated_run_tests();
    CU_cleanup_registry();
    return CU_get_error();
}
