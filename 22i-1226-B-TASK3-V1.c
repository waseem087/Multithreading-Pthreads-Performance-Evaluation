/*
 * Name: [Your Name]
 * Student ID: 22i-1226
 * Assignment: 1
 * File: 22i-1226-B-TASK3-V1.c
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct Node {
    int vertex;
    struct Node *next;
} Node;

typedef struct {
    Node **adj_list;
    int *dist;
    int num_nodes;
} Graph;

void add_edge(Graph *g, int u, int v) {
    Node *new_node = (Node *)malloc(sizeof(Node));
    new_node->vertex = v;
    new_node->next = g->adj_list[u];
    g->adj_list[u] = new_node;
}

void bfs(Graph *g, int source) {
    int *queue = (int *)malloc(g->num_nodes * sizeof(int));
    int front = 0, rear = 0;
    
    for (int i = 0; i < g->num_nodes; i++) {
        g->dist[i] = -1;
    }
    
    g->dist[source] = 0;
    queue[rear++] = source;
    
    while (front < rear) {
        int u = queue[front++];
        
        Node *neighbor = g->adj_list[u];
        while (neighbor != NULL) {
            int v = neighbor->vertex;
            if (g->dist[v] == -1) {
                g->dist[v] = g->dist[u] + 1;
                queue[rear++] = v;
            }
            neighbor = neighbor->next;
        }
    }
    
    free(queue);
}

int main(int argc, char *argv[]) {
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <edge_list_file>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");
    if (!file) {
        perror("Error opening file");
        return 1;
    }

    char line[256];
    int max_node = 0;
    int edge_count = 0;
    
    // First pass: find max node ID
    while (fgets(line, sizeof(line), file)) {
        if (line[0] == '#') continue;
        
        int u, v;
        if (sscanf(line, "%d %d", &u, &v) == 2) {
            if (u > max_node) max_node = u;
            if (v > max_node) max_node = v;
            edge_count++;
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

    // Run BFS from source 0
    bfs(&g, 0);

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
