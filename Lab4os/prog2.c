#include <stdio.h>
#include <dlfcn.h>
#include <stdlib.h>
#include "contract.h"

typedef float (*cos_deriv_t)(float, float);
typedef int (*prime_count_t)(int, int);

typedef struct {
    void *handle;
    cos_deriv_t cos_deriv;
    prime_count_t prime_cnt;
} LibContext;

void load_library(LibContext *ctx, int lib_num) {
    if (ctx->handle != NULL) {
        dlclose(ctx->handle);
    }
    
    const char *lib_path = (lib_num == 1) ? "./libimpl1.so" : "./libimpl2.so";
    ctx->handle = dlopen(lib_path, RTLD_LAZY);
    
    if (!ctx->handle) {
        fprintf(stderr, "Error loading library: %s\n", dlerror());
        exit(1);
    }

    dlerror();

    ctx->cos_deriv = (cos_deriv_t)dlsym(ctx->handle, "cos_derivative");
    ctx->prime_cnt = (prime_count_t)dlsym(ctx->handle, "prime_count");

    char *error = dlerror();
    if (error != NULL) {
        fprintf(stderr, "Error finding symbols: %s\n", error);
        exit(1);
    }
    printf("[System] Loaded library: %s\n", lib_path);
}

int main() {
    LibContext ctx = {NULL, NULL, NULL};
    int current_lib = 1;

    load_library(&ctx, current_lib);

    int command;
    printf("Program 2 (Runtime loading)\n");
    printf("Commands:\n");
    printf("  0          - switch implementation\n");
    printf("  1 <a> <dx> - calculate cos derivative\n");
    printf("  2 <a> <b>  - count primes in range\n");
    printf("  -1         - exit\n");

    while (1) {
        printf("\n> ");
        if (scanf("%d", &command) != 1) break;

        if (command == -1) break;

        if (command == 0) {
            current_lib = (current_lib == 1) ? 2 : 1;
            load_library(&ctx, current_lib);
        } 
        else if (command == 1) {
            float a, dx;
            printf("Enter a and dx: ");
            scanf("%f %f", &a, &dx);
            printf("Result: %f\n", ctx.cos_deriv(a, dx));
        } 
        else if (command == 2) {
            int a, b;
            printf("Enter a and b: ");
            scanf("%d %d", &a, &b);
            printf("Result: %d\n", ctx.prime_cnt(a, b));
        } 
        else {
            printf("Unknown command!\n");
        }
    }

    if (ctx.handle != NULL) {
        dlclose(ctx.handle);
    }
    return 0;
}