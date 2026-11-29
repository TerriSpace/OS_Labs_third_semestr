#include <math.h>
#include "contract.h"

float cos_derivative(float a, float dx) {
    if (dx == 0.0f) return 0.0f;
    return (cos(a + dx) - cos(a)) / dx;
}

int prime_count(int a, int b) {
    if (a > b) {
        int temp = a; a = b; b = temp;
    }
    int count = 0;
    
    for (int i = a; i <= b; i++) {
        if (i < 2) continue;
        int is_prime = 1;
        for (int j = 2; j * j <= i; j++) {
            if (i % j == 0) {
                is_prime = 0;
                break;
            }
        }
        if (is_prime) count++;
    }
    return count;
}