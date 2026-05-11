/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK3-V3.c
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <sched.h>
#include <unistd.h>

typedef struct Node {
    int vertex;
    struct Node *next;
} Node;

typedef struct {
    Node **adj_list;
    int *dist;
    int num_nodes;
    int *current_frontier;
    int *next_frontier;
    int *current_size;
    int *next_size;
    pthread_mutex_t *mutex;
    pthread_barrier_t *barrier;
} Graph;

typedef struct {
    Graph *g;
    int thread_id;
    int num_threads;
    int current_dist;
    int cpu_id;
} ThreadData;

void add_edge(Graph *g, int u, int v) {
    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->vertex = v;
    new_node->next = g->adj_list[u];
    g->adj_list[u] = new_node;
}

void *bfs_worker(void *arg) {
    ThreadData *data = (ThreadData *)arg;
    Graph *g = data->g;
    
    // Set CPU affinity
    cpu_set_t cpuset;
    CPU_ZERO(&cpuset);
    CPU_SET(data->cpu_id, &cpuset);
    pthread_setaffinity_np(pthread_self(), sizeof(cpu_set_t), &cpuset);
    
    while (*g->current_size > 0) {
        int chunk = (*g->current_size + data->num_threads - 1) / data->num_threads;
        int start = data->thread_id * chunk;
        int end = start + chunk;
        if (end > *g->current_size) end = *g->current_size;
        
        for (int i = start; i < end; i++) {
            int u = g->current_frontier[i];
            
            Node *neighbor = g->adj_list[u];
            while (neighbor != NULL) {
                int v = neighbor->vertex;
                
                if (__sync_bool_compare_and_swap(&g->dist[v], -1, data->current_dist + 1)) {
                    int pos = __sync_fetch_and_add(g->next_size, 1);
                    g->next_frontier[pos] = v;
                }
                neighbor = neighbor->next;
            }
        }
        
        pthread_barrier_wait(g->barrier);
        
        if (data->thread_id == 0) {
            int *temp = g->current_frontier;
            g->current_frontier = g->next_frontier;
            g->next_frontier = temp;
            
            *g->current_size = *g->next_size;
            *g->next_size = 0;
            data->current_dist++;
        }
        
        pthread_barrier_wait(g->barrier);
    }
    
    return NULL;
}

void parallel_bfs(Graph *g, int source, int num_threads) {
    g->current_frontier = (int *)malloc(g->num_nodes * sizeof(int));
    g->next_frontier = (int *)malloc(g->num_nodes * sizeof(int));
    g->current_size = (int *)malloc(sizeof(int));
    g->next_size = (int *)malloc(sizeof(int));
    g->mutex = (pthread_mutex_t *)malloc(sizeof(pthread_mutex_t));
    g->barrier = (pthread_barrier_t *)malloc(sizeof(pthread_barrier_t));
    
    pthread_mutex_init(g->mutex, NULL);
    pthread_barrier_init(g->barrier, NULL, num_threads);
    
    for (int i = 0; i < g->num_nodes; i++) {
        g->dist[i] = -1;
    }
    
    g->dist[source] = 0;
    g->current_frontier[0] = source;
    *g->current_size = 1;
    *g->next_size = 0;
    
    int num_cpus = sysconf(_SC_NPROCESSORS_ONLN);
    
    pthread_t *threads = (pthread_t *)malloc(num_threads * sizeof(pthread_t));
    ThreadData *thread_data = (ThreadData *)malloc(num_threads * sizeof(ThreadData));
    
    for (int i = 0; i < num_threads; i++) {
        thread_data[i].g = g;
        thread_data[i].thread_id = i;
        thread_data[i].num_threads = num_threads;
        thread_data[i].current_dist = 0;
        thread_data[i].cpu_id = i % num_cpus;  // Round-robin CPU assignment
        pthread_create(&threads[i], NULL, bfs_worker, &thread_data[i]);
    }
    
    for (int i = 0; i < num_threads; i++) {
        pthread_join(threads[i], NULL);
    }
    
    free(threads);
    free(thread_data);
    free(g->current_frontier);
    free(g->next_frontier);
    free(g->current_size);
    free(g->next_size);
    pthread_mutex_destroy(g->mutex);
    pthread_barrier_destroy(g->barrier);
    free(g->mutex);
    free(g->barrier);
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <edge_list_file> <num_threads>\n", argv[0]);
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

    char line[256];
    int max_node = 0;
    
    // First pass: find max node ID
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        
        int u, v;
        if (sscanf(line, "%d %d", &u, &v) == 2) {
            if (u > max_node) max_node = u;
            if (v > max_node) max_node = v;
        }
    }
    
    int num_nodes = max_node + 1;
    
    // Allocate graph
    Graph g;
    g.num_nodes = num_nodes;
    g.adj_list = (Node **)calloc(num_nodes, sizeof(Node *));
    g.dist = (int *)malloc(num_nodes * sizeof(int));
    
    if (!g.adj_list || !g.dist) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }
    
    // Second pass: build adjacency list
    rewind(file);
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        
        int u, v;
        if (sscanf(line, "%d %d", &u, &v) == 2) {
            add_edge(&g, u, v);
        }
    }
    fclose(file);

    // Start timing
    struct timespec start, end;
    clock_gettime(CLOCK_MONOTONIC, &start);

    // Run parallel BFS
    parallel_bfs(&g, 0, num_threads);

    // End timing
    clock_gettime(CLOCK_MONOTONIC, &end);
    double time_ms = (end.tv_sec - start.tv_sec) * 1000.0 + 
                     (end.tv_nsec - start.tv_nsec) / 1000000.0;

    // Compute statistics
    int reachable = 0;
    int max_dist = 0;
    
    for (int i = 0; i < num_nodes; i++) {
        if (g.dist[i] != -1) {
            reachable++;
            if (g.dist[i] > max_dist) {
                max_dist = g.dist[i];
            }
        }
    }
    
    // Count nodes at each level
    int *level_count = (int *)calloc(max_dist + 1, sizeof(int));
    for (int i = 0; i < num_nodes; i++) {
        if (g.dist[i] != -1) {
            level_count[g.dist[i]]++;
        }
    }

    // Output
    printf("SOURCE 0\n");
    printf("REACHABLE %d\n", reachable);
    printf("MAXDIST %d\n", max_dist);
    for (int k = 0; k <= max_dist; k++) {
        printf("%d %d\n", k, level_count[k]);
    }

    fprintf(stderr, "Computation time: %.2f ms\n", time_ms);

    // Cleanup
    for (int i = 0; i < num_nodes; i++) {
        Node *curr = g.adj_list[i];
        while (curr) {
            Node *temp = curr;
            curr = curr->next;
            free(temp);
        }
    }
    free(g.adj_list);
    free(g.dist);
    free(level_count);
    
    return 0;
}
