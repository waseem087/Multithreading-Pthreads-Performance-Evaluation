/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK2-V1.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    int row;
    int col;
    double value;
} NonZero;

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <matrix_market_file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    char line[1024];
    
    // Skip comments
    while (fgets(line, sizeof(line), file)) {
        if (line[0] != '%') break;
    }

    // Read dimensions
    int m, n, nz;
    sscanf(line, "%d %d %d", &m, &n, &nz);

    // Allocate arrays
    NonZero *nonzeros = (NonZero *)malloc(nz * sizeof(NonZero));
    double *x = (double *)malloc((n + 1) * sizeof(double));
    double *y = (double *)calloc((m + 1), sizeof(double));

    if (!nonzeros || !x || !y) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }

    // Initialize x vector (1-based indexing)
    for (int j = 1; j <= n; j++) {
        x[j] = ((j % 1000) / 1000.0);
    }

    // Read nonzeros
    int idx = 0;
    while (fgets(line, sizeof(line), file) && idx < nz) {
        int row, col;
        double value = 1.0;
        
        int tokens = sscanf(line, "%d %d %lf", &row, &col, &value);
        if (tokens < 2) continue;
        if (tokens == 2) value = 1.0;  // Default value if not provided
        
        nonzeros[idx].row = row;
        nonzeros[idx].col = col;
        nonzeros[idx].value = value;
        idx++;
    }
    fclose(file);
    nz = idx;  // Actual number of nonzeros read

    // Start timing
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Compute SpMV: y = A * x
    for (int i = 0; i < nz; i++) {
        int row = nonzeros[i].row;
        int col = nonzeros[i].col;
        double val = nonzeros[i].value;
        
        y[row] += val * x[col];
    }

    // Compute checksum
    double checksum = 0.0;
    for (int i = 1; i <= m; i++) {
        checksum += y[i];
    }

    // End timing
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_ms = (end.tv_sec - start.tv_sec) * 1000.0 + 
                     (end.tv_nsec - start.tv_nsec) / 1000000.0;

    // Output
    printf("M %d N %d NZ %d\n", m, n, nz);
    printf("CHECKSUM %.6f\n", checksum);

    fprintf(stderr, "Computation time: %.2f ms\n", time_ms);

    free(nonzeros);
    free(x);
    free(y);
    return 0;
}
