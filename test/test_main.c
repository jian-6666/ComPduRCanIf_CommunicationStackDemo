/**
 * @file test_main.c
 * @brief Test runner entry point.
 *
 * Aggregates all test suites and reports a pass/fail summary.
 * Returns 0 if all tests pass, 1 if any test fails.
 */

#include <stdio.h>

/* External test suite functions — each returns number of failures */
extern int Test_TxPath(void);
extern int Test_RxPath(void);
extern int Test_Timeout(void);
extern int Test_InvalidId(void);
extern int Test_PeriodicTx(void);

int main(void)
{
    int failures = 0;

    printf("============================================================\n");
    printf("  ComPduRCanIf_CommunicationStackDemo — Test Suite\n");
    printf("============================================================\n\n");

    printf("--- TX Path Tests ---\n");
    failures += Test_TxPath();

    printf("\n--- RX Path Tests ---\n");
    failures += Test_RxPath();

    printf("\n--- Timeout Tests ---\n");
    failures += Test_Timeout();

    printf("\n--- Invalid ID Tests ---\n");
    failures += Test_InvalidId();

    printf("\n--- Periodic TX Tests ---\n");
    failures += Test_PeriodicTx();

    printf("\n============================================================\n");
    if (failures == 0)
    {
        printf("  RESULT: ALL TESTS PASSED\n");
    }
    else
    {
        printf("  RESULT: %d TEST(S) FAILED\n", failures);
    }
    printf("============================================================\n");

    return (failures == 0) ? 0 : 1;
}
