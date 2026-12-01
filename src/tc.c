#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// CSR Graph Representation
typedef struct {
    int num_vertices;
    int num_edges;
    int *row_ptr;
    int *col; 
} CSRGraph;

// function to free the heap space
void free_csr_graph(CSRGraph *G) {
    free(G->row_ptr);
    free(G->col);
}

// function to check if the two nodes have a common link
long long intersect_merge(const int *a, int len_a, const int *b, int len_b) {
    long long count = 0;
    int i = 0;
    int j = 0;

    while (i < len_a && j < len_b) {
        if (a[i] == b[j]) {
            count++;
            i++;
            j++;
        } else if (a[i] < b[j]) {
            i++;
        } else {
            j++;
        }
    }

    return count;
}


// function to count the triangles using intersect_merge
long long count_triangles_seq(const CSRGraph *G) {
    long long triangles_found = 0;
    for (int i = 0; i < G->num_vertices; i++) {
        int u_start = G->row_ptr[i];
        int u_end = G->row_ptr[i+1];
        int len_u = u_end - u_start;
        for (int j = 0; j < len_u; j++) {
            int v = G->col[u_start + j];
            int v_start = G->row_ptr[v];
            int v_end = G->row_ptr[v+1];
            int len_v = v_end - v_start;
            triangles_found += intersect_merge(&G->col[u_start], len_u, &G->col[v_start], len_v);
        }
    }
    return triangles_found;
}

int main() {
    CSRGraph G;
    G.num_vertices = 6;
    G.num_edges = 10;
    G.row_ptr = malloc((G.num_vertices + 1) * sizeof(int));
    G.col = malloc(G.num_edges * sizeof(int));

    int r[] = {0, 2, 3, 6, 8, 8, 10};
    int c[] = {1, 4, 4, 1, 4, 5, 0, 4, 1, 4};
    memcpy(G.row_ptr, r, 7 * sizeof(int));
    memcpy(G.col, c, 10 * sizeof(int));

    long long ans = count_triangles_seq(&G);
    printf("Triangles: %lld\n", ans);
    free_csr_graph(&G);
    return 0;
}