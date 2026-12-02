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


typedef struct {
    int u;
    int v;
} Edge;

// function to free the heap space
void free_csr_graph(CSRGraph *G) {
    free(G->row_ptr);
    free(G->col);
}

int compare_edges(const void *a, const void *b) {
    const Edge *ea = (const Edge *)a;
    const Edge *eb = (const Edge *)b;
    if (ea->u < eb->u) return -1;
    else if (ea->u > eb->u) return 1;
    else if (ea->v < eb->v) return -1;
    else if (ea->v > eb->v) return 1;
    else return 0;
}

int load_graph() {
    FILE *fp = fopen("data/ca-HepTh.txt", "r");
    if (!fp) { perror("fopen"); exit(1); };
    char line[256];
    int u, v;
    int max_id = 0;
    size_t cap = 1024;
    size_t count = 0;
    Edge *edges = malloc(cap * sizeof(Edge));
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        else {
            sscanf(line, "%d %d", &u, &v);
            if (sscanf(line, "%d %d", &u, &v) != 2) continue; 
            if (u == v) continue;
            if (u > v) {
                int tmp = u;
                u = v;
                v = tmp;
            }
            if (v > max_id) max_id = v;
            if (count == cap) {
                cap *= 2;
                edges = realloc(edges, cap * sizeof(Edge));
            }
            edges[count].u = u;
            edges[count].v = v;
            count++;
        }
    }
    fclose(fp);
    qsort(edges, count, sizeof(Edge), compare_edges);
    int unique = 1;
    for (size_t i = 1; i < count; i++) {
        if (edges[i].u != edges[unique-1].u || edges[i].v != edges[unique-1].v) {
            edges[unique] = edges[i];
            unique++;
        }
    }
    count = unique;
    edges = realloc(edges, count * sizeof(Edge));
    printf("Read %zu unique edges, max_id = %d\n", count, max_id);
    free(edges);
    return 0;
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

    int result = load_graph();
    printf("With result: %d \n", result);

    int r[] = {0, 2, 3, 6, 8, 8, 10};
    int c[] = {1, 4, 4, 1, 4, 5, 0, 4, 1, 4};
    memcpy(G.row_ptr, r, 7 * sizeof(int));
    memcpy(G.col, c, 10 * sizeof(int));

    long long ans = count_triangles_seq(&G);
    printf("Triangles: %lld\n", ans);
    free_csr_graph(&G);
    return 0;
}