#include <stdio.h>
#include "contract.h"

int main() {
    int command;
    printf("Program 1 (Compile-time linking)\n");
    printf("Commands:\n");
    printf("  1 <a> <dx> - calculate cos derivative\n");
    printf("  2 <a> <b>  - count primes in range\n");
    printf("  -1         - exit\n");

    while (1) {
        printf("\n> ");
        if (scanf("%d", &command) != 1) break;

        if (command == -1) break;

        if (command == 1) {
            float a, dx;
            printf("Enter a and dx: ");
            scanf("%f %f", &a, &dx);
            printf("Result: %f\n", cos_derivative(a, dx));
        } 
        else if (command == 2) {
            int a, b;
            printf("Enter a and b: ");
            scanf("%d %d", &a, &b);
            printf("Result: %d\n", prime_count(a, b));
        } 
        else {
            printf("Unknown command!\n");
        }
    }
    return 0;
}