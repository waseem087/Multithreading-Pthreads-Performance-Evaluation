/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK1-V3.c
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>  // <-- ADD THIS LINE

#define FEATURES 18

const double BIAS = -0.35;
const double WEIGHTS[FEATURES] = {
    0.12, -0.07, 0.05, 0.09, -0.11, 0.03, 0.08, -0.02,
    0.06, 0.04, -0.05, 0.10, -0.08, 0.07, 0.02, -0.03,
    0.11, -0.06
};

typedef struct {
    int true_label;
    double features[FEATURES];
} Record;

typedef struct {
    Record *records;
    long start_idx;
    long end_idx;
    long pred_pos;
    long tp;
    long false_pos;
    long true_neg;
    long false_neg;
    int cpu_id;
} ThreadData;

void *worker_thread(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    
    // Set CPU affinity
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(data->cpu_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    
    data->pred_pos = 0;
    data->tp = 0;
    data->false_pos = 0;
    data->true_neg = 0;
    data->false_neg = 0;

    for (long i = data->start_idx; i < data->end_idx; i++) {
        double score = BIAS;
        for (int j = 0; j < FEATURES; j++) {
            score += WEIGHTS[j] * data->records[i].features[j];
        }

        double prob = 1.0 / (1.0 + exp(-score));
        int prediction = (prob >= 0.5) ? 1 : 0;

        if (prediction == 1) {
            data->pred_pos++;
            if (data->records[i].true_label == 1) {
                data->tp++;
            } else {
                data->false_pos++;
            }
        } else {
            if (data->records[i].true_label == 0) {
                data->true_neg++;
            } else {
                data->false_neg++;
            }
        }
    }

    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <input_csv_file> <num_threads>\n", argv[0]);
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

    // Count and parse records
    long total_records = 0;
    char line[2048];
    while (fgets(line, sizeof(line), file)) {
        total_records++;
    }
    rewind(file);

    Record *records = (Record *)malloc(total_records * sizeof(Record));
    if (!records) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }

    long idx = 0;
    while (fgets(line, sizeof(line), file) && idx < total_records) {
        char *token = strtok(line, ",");
        if (!token) continue;
        
        records[idx].true_label = (int)atof(token);
        
        for (int i = 0; i < FEATURES; i++) {
            token = strtok(NULL, ",");
            if (!token) break;
            records[idx].features[i] = atof(token);
        }
        idx++;
    }
    fclose(file);
    total_records = idx;

    // Get number of CPUs
    int num_cpus = sysconf(_SC_NPROCESSORS_ONLN);

    // Start timing
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Create threads with affinity
    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    ThreadData *thread_data = (ThreadData *)malloc(num_threads * sizeof(ThreadData));

    // Round-robin scheduling strategy with balanced load
    long chunk_size = total_records / num_threads;
    long remainder = total_records % num_threads;

    for (int i = 0; i < num_threads; i++) {
        thread_data[i].records = records;
        thread_data[i].start_idx = i * chunk_size + (i < remainder ? i : remainder);
        thread_data[i].end_idx = thread_data[i].start_idx + chunk_size + (i < remainder ? 1 : 0);
        thread_data[i].cpu_id = i % num_cpus;  // Round-robin CPU assignment
        
        pthread_create(&threads[i], NULL, worker_thread, &thread_data[i]);
    }

    // Wait for threads and aggregate results
    long pred_pos = 0, tp = 0, false_pos = 0, true_neg = 0, false_neg = 0;
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
        pred_pos += thread_data[i].pred_pos;
        tp += thread_data[i].tp;
        false_pos += thread_data[i].false_pos;
        true_neg += thread_data[i].true_neg;
        false_neg += thread_data[i].false_neg;
    }

    // End timing
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_ms = (end.tv_sec - start.tv_sec) * 1000.0 + 
                     (end.tv_nsec - start.tv_nsec) / 1000000.0;

    // Output results
    printf("N %ld\n", total_records);
    printf("PRED_POS %ld\n", pred_pos);
    printf("TP %ld\n", tp);
    printf("FP %ld\n", false_pos);
    printf("TN %ld\n", true_neg);
    printf("FN %ld\n", false_neg);

    fprintf(stderr, "Computation time: %.2f ms\n", time_ms);

    free(threads);
    free(thread_data);
    free(records);
    return 0;
}
