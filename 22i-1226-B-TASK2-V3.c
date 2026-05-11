/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK2-V3.c
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

typedef struct {
    int row;
    int col;
    double value;
} NonZero;

typedef struct {
    NonZero *nonzeros;
    double *x;
    double *y;
    int start_idx;
    int end_idx;
    pthread_mutex_t *row_locks;
    int m;
    int cpu_id;
} ThreadData;

void *worker_thread(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    
    // Set CPU affinity
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(data->cpu_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);

    for (int i = data->start_idx; i < data->end_idx; i++) {
        int row = data->nonzeros[i].row;
        int col = data->nonzeros[i].col;
        double val = data->nonzeros[i].value;
        
        pthread_mutex_lock(&data->row_locks[row]);
        data->y[row] += val * data->x[col];
        pthread_mutex_unlock(&data->row_locks[row]);
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <matrix_market_file> <num_threads>\n", argv[0]);
        return 1;
    }

    int num_threads = atoi(argv[2]);
    if (num_threads < 1) {
        fprintf(stderr, "Number of threads must be >= 1\n");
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
    pthread_mutex_t *row_locks = (pthread_mutex_t *)malloc((m + 1) * sizeof(pthread_mutex_t));

    if (!nonzeros || !x || !y || !row_locks) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }

    // Initialize mutexes
    for (int i = 0; i <= m; i++) {
        pthread_mutex_init(&row_locks[i], NULL);
    }

    // Initialize x vector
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
        if (tokens == 2) value = 1.0;
        
        nonzeros[idx].row = row;
        nonzeros[idx].col = col;
        nonzeros[idx].value = value;
        idx++;
    }
    fclose(file);
    nz = idx;

    // Get number of CPUs
    int num_cpus = sysconf(_SC_NPROCESSORS_ONLN);

    // Start timing
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Create threads with affinity
    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    ThreadData *thread_data = (ThreadData *)malloc(num_threads * sizeof(ThreadData));

    int chunk_size = nz / num_threads;
    int remainder = nz % num_threads;

    for (int i = 0; i < num_threads; i++) {
        thread_data[i].nonzeros = nonzeros;
        thread_data[i].x = x;
        thread_data[i].y = y;
        thread_data[i].row_locks = row_locks;
        thread_data[i].m = m;
        thread_data[i].start_idx = i * chunk_size + (i < remainder ? i : remainder);
        thread_data[i].end_idx = thread_data[i].start_idx + chunk_size + (i < remainder ? 1 : 0);
        thread_data[i].cpu_id = i % num_cpus;  // Round-robin CPU assignment
        
        pthread_create(&threads[i], NULL, worker_thread, &thread_data[i]);
    }

    // Wait for threads
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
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

    // Cleanup
    for (int i = 0; i <= m; i++) {
        pthread_mutex_destroy(&row_locks[i]);
    }
    free(threads);
    free(thread_data);
    free(nonzeros);
    free(x);
    free(y);
    free(row_locks);
    return 0;
}
