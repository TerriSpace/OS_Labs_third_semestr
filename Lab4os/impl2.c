#include <math.h>
#include <stdlib.h>
#include <stdbool.h>
#include "contract.h"

float cos_derivative(float a, float dx) {
    if (dx == 0.0f) return 0.0f;
    return (cos(a + dx) - cos(a - dx)) / (2.0f * dx);
}

int prime_count(int a, int b) {
    if (a > b) {
        int temp = a; a = b; b = temp;
    }
    if (b < 2) return 0;
    if (a < 2) a = 2;

    bool *is_prime = (bool *)malloc((b + 1) * sizeof(bool));
    for (int i = 0; i <= b; i++) is_prime[i] = true;
    
    is_prime[0] = is_prime[1] = false;

    for (int p = 2; p * p <= b; p++) {
        if (is_prime[p]) {
            for (int i = p * p; i <= b; i += p) {
                is_prime[i] = false;
            }
        }
    }

    int count = 0;
    for (int i = a; i <= b; i++) {
        if (is_prime[i]) count++;
    }

    free(is_prime);
    return count;
}