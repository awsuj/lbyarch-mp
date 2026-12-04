#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <windows.h>

#define RUNS 30
#define EPSILON 1e-9

extern void distance_asm(size_t n, const double* X1, const double* X2,
    const double* Y1, const double* Y2, double* Z);

void distance_c(size_t n, const double* X1, const double* X2,
    const double* Y1, const double* Y2, double* Z) {
    for (size_t i = 0; i < n; i++) {
        double dx = X2[i] - X1[i];
        double dy = Y2[i] - Y1[i];
        Z[i] = sqrt(dx * dx + dy * dy);
    }
}

void run_example_check(void) {
    double X1[4] = { 1.5, 4.0, 3.5, 2.0 };
    double X2[4] = { 3.0, 2.5, 2.5, 1.0 };
    double Y1[4] = { 4.0, 3.0, 3.5, 3.0 };
    double Y2[4] = { 2.0, 2.5, 1.0, 1.5 };
    double Z_c[4], Z_asm[4];

    distance_c(4, X1, X2, Y1, Y2, Z_c);
    distance_asm(4, X1, X2, Y1, Y2, Z_asm);

    printf("=== Example Sanity Check (n = 4) ===\n");
    printf("C      Z: ");
    for (int i = 0; i < 4; i++) printf("%.8f ", Z_c[i]);
    printf("\nx86-64 Z: ");
    for (int i = 0; i < 4; i++) printf("%.8f ", Z_asm[i]);
    printf("\n\n");
}

int verify_results(size_t n, const double* Z_c, const double* Z_asm) {
    for (size_t i = 0; i < n; i++) {
        if (fabs(Z_c[i] - Z_asm[i]) > EPSILON) {
            printf("Mismatch at index %zu: C = %.10f, x86-64 = %.10f\n",
                i, Z_c[i], Z_asm[i]);
            return 0;
        }
    }
    return 1;
}

int main(void) {
    run_example_check();

    // adjust 28 to 29 or 30 depende if system has sufficient RAM
    int exponents[] = { 20, 24, 28 };
    int num_sizes = sizeof(exponents) / sizeof(exponents[0]);

    LARGE_INTEGER freq, start, end;
    QueryPerformanceFrequency(&freq);

    srand(42);

    for (int s = 0; s < num_sizes; s++) {
        size_t n = (size_t)1 << exponents[s];
        printf("=== Vector Size n = 2^%d (%zu elements) ===\n", exponents[s], n);

        double* X1 = (double*)malloc(n * sizeof(double));
        double* X2 = (double*)malloc(n * sizeof(double));
        double* Y1 = (double*)malloc(n * sizeof(double));
        double* Y2 = (double*)malloc(n * sizeof(double));
        double* Z_c = (double*)malloc(n * sizeof(double));
        double* Z_asm = (double*)malloc(n * sizeof(double));

        if (!X1 || !X2 || !Y1 || !Y2 || !Z_c || !Z_asm) {
            fprintf(stderr, "Memory allocation failed for n = 2^%d\n", exponents[s]);
            free(X1); free(X2); free(Y1); free(Y2); free(Z_c); free(Z_asm);
            continue;
        }

        for (size_t i = 0; i < n; i++) {
            X1[i] = ((double)rand() / RAND_MAX) * 100.0;
            X2[i] = ((double)rand() / RAND_MAX) * 100.0;
            Y1[i] = ((double)rand() / RAND_MAX) * 100.0;
            Y2[i] = ((double)rand() / RAND_MAX) * 100.0;
        }

        // Time C kernel
        double total_c_ms = 0.0;
        for (int r = 0; r < RUNS; r++) {
            QueryPerformanceCounter(&start);
            distance_c(n, X1, X2, Y1, Y2, Z_c);
            QueryPerformanceCounter(&end);
            total_c_ms += (double)(end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;
        }

        // Time x86-64 kernel
        double total_asm_ms = 0.0;
        for (int r = 0; r < RUNS; r++) {
            QueryPerformanceCounter(&start);
            distance_asm(n, X1, X2, Y1, Y2, Z_asm);
            QueryPerformanceCounter(&end);
            total_asm_ms += (double)(end.QuadPart - start.QuadPart) * 1000.0 / freq.QuadPart;
        }

        printf("First 10 elements (C):\n");
        for (int i = 0; i < 10; i++) printf("  Z[%d] = %.8f\n", i, Z_c[i]);

        printf("First 10 elements (x86-64):\n");
        for (int i = 0; i < 10; i++) printf("  Z[%d] = %.8f\n", i, Z_asm[i]);

        if (verify_results(n, Z_c, Z_asm)) {
            printf("Correctness check: The x86-64 kernel output is CORRECT.\n");
        }
        else {
            printf("Correctness check: The x86-64 kernel output is INCORRECT.\n");
        }

        printf("Average Execution Time (%d runs):\n", RUNS);
        printf("  C Kernel      : %.4f ms\n", total_c_ms / RUNS);
        printf("  x86-64 Kernel : %.4f ms\n\n", total_asm_ms / RUNS);

        free(X1); free(X2); free(Y1); free(Y2); free(Z_c); free(Z_asm);
    }

    return 0;
}
