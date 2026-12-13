#include "test_check.hpp"

#include <cmath>
#include <cstdio>

namespace {

int failures = 0;

}

void check(bool ok, const char* what) {
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) {
        failures++;
    }
}

void check_near(float actual, float expected, float tolerance, const char* what) {
    if (std::fabs(actual - expected) <= tolerance) {
        std::printf("PASS %s\n", what);
        return;
    }
    std::printf("FAIL %s (got %.4f, want %.4f +/- %.4f)\n",
                what, actual, expected, tolerance);
    failures++;
}

int test_summary() {
    if (failures == 0) {
        std::printf("all checks passed\n");
        return 0;
    }
    std::printf("%d check(s) failed\n", failures);
    return 1;
}
