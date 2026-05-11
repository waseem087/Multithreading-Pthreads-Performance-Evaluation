/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK1-V1.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>

#define FEATURES 18

// Fixed constants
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

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <input_csv_file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    // Count records first
    long total_records = 0;
    char line[2048];
    while (fgets(line, sizeof(line), file)) {
        total_records++;
    }
    rewind(file);

    // Allocate memory for records
    Record *records = (Record *)malloc(total_records * sizeof(Record));
    if (!records) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }

    // Parse CSV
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

    // Start timing
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Compute predictions
    long pred_pos = 0, tp = 0, false_pos = 0, true_neg = 0, false_neg = 0;

    for (long i = 0; i < total_records; i++) {
        // Calculate linear score
        double score = BIAS;
        for (int j = 0; j < FEATURES; j++) {
            score += WEIGHTS[j] * records[i].features[j];
        }

        // Calculate probability
        double prob = 1.0 / (1.0 + exp(-score));

        // Make prediction
        int prediction = (prob >= 0.5) ? 1 : 0;

        // Update counters
        if (prediction == 1) {
            pred_pos++;
            if (records[i].true_label == 1) {
                tp++;
            } else {
                false_pos++;
            }
        } else {
            if (records[i].true_label == 0) {
                true_neg++;
            } else {
                false_neg++;
            }
        }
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

    free(records);
    return 0;
}
