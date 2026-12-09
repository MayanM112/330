#include "mylib.h"
#include <string.h>

double add_numbers(double a, double b) {
    return a + b;
}

int divide_numbers(double a, double b, double *result) {
    if (b == 0.0 || result == NULL) {
        return -1; 
    }
    *result = a / b;
    return 0;
}

long long fibonacci(int n) {
    if (n <= 0) return 0;
    if (n == 1) return 1;
    long long prev = 0, curr = 1, next = 0;
    for (int i = 2; i <= n; i++) {
        next = prev + curr;
        prev = curr;
        curr = next;
    }
    return curr;
}

void reverse_string(const char *input, char *output, int max_len) {
    if (input == NULL || output == NULL || max_len <= 0) return;
    int len = (int)strlen(input);
    if (len >= max_len) len = max_len - 1;
    for (int i = 0; i < len; i++) {
        output[i] = input[len - 1 - i];
    }
    output[len] = '\0';
}
