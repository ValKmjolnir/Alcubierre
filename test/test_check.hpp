#pragma once

void check(bool ok, const char* what);

void check_near(float actual, float expected, float tolerance, const char* what);

// Prints the final tally and returns the process exit code.
int test_summary();
