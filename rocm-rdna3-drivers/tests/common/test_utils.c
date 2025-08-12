#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Common test utilities */

void test_print_header(const char *test_name)
{
    printf("\n=== %s ===\n", test_name);
}

void test_print_result(const char *test_name, int passed)
{
    if (passed) {
        printf("✅ %s: PASSED\n", test_name);
    } else {
        printf("❌ %s: FAILED\n", test_name);
    }
}

int test_compare_strings(const char *expected, const char *actual)
{
    if (!expected || !actual) {
        return 0;
    }
    return strcmp(expected, actual) == 0;
}