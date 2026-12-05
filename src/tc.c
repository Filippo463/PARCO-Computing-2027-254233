#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <omp.h>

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

int compare_ints(const void *a, const void *b) {
    int ia = *(const int *)a;
    int ib = *(const int *)b;
    return (ia > ib) - (ia < ib);
}

int compare_doubles(const void *a, const void *b) {
    double da = *(const double *)a;
    double db = *(const double *)b;
    return (da > db) - (da < db);
}

CSRGraph build_csr (const Edge *edges, int count, int max_id) {
    CSRGraph G;
    G.num_edges = count * 2;
    G.num_vertices = max_id + 1;
    G.row_ptr = malloc((G.num_vertices + 1) * sizeof(int));
    G.col = malloc(G.num_edges * sizeof(int));
    int *deg = calloc(G.num_vertices, sizeof(int));
    int counter = 0;
    int *cursor = calloc(G.num_vertices, sizeof(int));

    // calculate the degree
    for (int i = 0; i < count; i++) {
        deg[edges[i].u]++;
        deg[edges[i].v]++;
    }

    // create the row_ptr array 
    for (int j = 0; j < G.num_vertices; j++) {
        G.row_ptr[j] = counter;
        counter += deg[j];
    }
    // add the end of the last node
    G.row_ptr[G.num_vertices] = counter;

    // assign to each index of col its node
    for (int k = 0; k < count; k++) {
        G.col[G.row_ptr[edges[k].u] + cursor[edges[k].u]] = edges[k].v;
        cursor[edges[k].u]++;

        G.col[G.row_ptr[edges[k].v] + cursor[edges[k].v]] = edges[k].u;
        cursor[edges[k].v]++;
    }
    free(deg);
    free(cursor);
    return G;
}

CSRGraph build_csr_dag (const Edge *edges, int count, int max_id) {
    CSRGraph G;
    G.num_edges = count;
    G.num_vertices = max_id + 1;
    G.row_ptr = malloc((G.num_vertices + 1) * sizeof(int));
    G.col = malloc(G.num_edges * sizeof(int));
    int *deg = calloc(G.num_vertices, sizeof(int));
    int *out_deg = calloc(G.num_vertices, sizeof(int));
    int counter = 0;
    int *cursor = calloc(G.num_vertices, sizeof(int));

    // calculate the degree
    for (int i = 0; i < count; i++) {
        deg[edges[i].u]++;
        deg[edges[i].v]++;
    }

    // calculate the out-degree
    for (int i = 0; i < G.num_edges; i++) {
        if (deg[edges[i].u] <= deg[edges[i].v]) out_deg[edges[i].u]++;
        else out_deg[edges[i].v]++;
    }

    // create the row_ptr array 
    for (int j = 0; j < G.num_vertices; j++) {
        G.row_ptr[j] = counter;
        counter += out_deg[j];
    }
    // add the end of the last node
    G.row_ptr[G.num_vertices] = counter;

    // assign to each index of col its node
    for (int k = 0; k < G.num_edges; k++) {
        if (deg[edges[k].u] <= deg[edges[k].v]) {
            G.col[G.row_ptr[edges[k].u] + cursor[edges[k].u]] = edges[k].v;
            cursor[edges[k].u]++;
        } else {
            G.col[G.row_ptr[edges[k].v] + cursor[edges[k].v]] = edges[k].u;
            cursor[edges[k].v]++;
        }  
    }
    free(deg);
    free(out_deg);
    free(cursor);

    for (int i = 0; i < G.num_vertices; i++) {
        int start = G.row_ptr[i];
        int len = G.row_ptr[i + 1] - start;
        if (len > 1) {
            qsort(&G.col[start], len, sizeof(int), compare_ints);
        }
    }
    return G;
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

long long intersect_binary(const int *a, int len_a, const int *b, int len_b) {
    // a shorter
    if (len_a > len_b) {
        const int *tmp_ptr = a;
        a = b;
        b = tmp_ptr;

        int tmp_len = len_a;
        len_a = len_b;
        len_b = tmp_len;
    }

    long long count = 0;

    for (int i = 0; i < len_a; i++) {
        int target = a[i];
        int base = 0;
        int top = len_b - 1;

        while (base <= top) {
            int mid = base + (top - base) / 2;
            if (b[mid] == target) {
                count++;
                break; // found
            } else if (b[mid] < target) {
                base = mid + 1;
            } else {
                top = mid - 1;
            }
        }
    }

    return count;
}

// sequential triangle counting
long long count_triangles_seq(const CSRGraph *G, int use_binary) {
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
            if (use_binary)
                triangles_found += intersect_binary(
                    &G->col[u_start], len_u,
                    &G->col[v_start], len_v
                );
            else
                triangles_found += intersect_merge(
                    &G->col[u_start], len_u,
                    &G->col[v_start], len_v
                );
        }
    }
    return triangles_found;
}

// parallel triangle counting with openmp
long long count_triangles_omp(const CSRGraph *G, int num_threads, int use_binary) {
    long long triangles_found = 0;

    #pragma omp parallel for num_threads(num_threads) \
        reduction(+:triangles_found) schedule(runtime)
    for (int i = 0; i < G->num_vertices; i++) {
        int u_start = G->row_ptr[i];
        int u_end = G->row_ptr[i + 1];
        int len_u = u_end - u_start;

        for (int j = 0; j < len_u; j++) {
            int v = G->col[u_start + j];
            int v_start = G->row_ptr[v];
            int v_end = G->row_ptr[v + 1];
            int len_v = v_end - v_start;

            if (use_binary)
                triangles_found += intersect_binary(
                    &G->col[u_start], len_u,
                    &G->col[v_start], len_v
                );
            else
                triangles_found += intersect_merge(
                    &G->col[u_start], len_u,
                    &G->col[v_start], len_v
                );
        }
    }

    return triangles_found;
}

CSRGraph load_graph(const char *filename) {
    double t_io_start = omp_get_wtime();
    FILE *fp = fopen(filename, "r");
    if (!fp) { perror("fopen"); exit(1); };
    char line[256];
    int u, v;
    int max_id = 0;
    size_t cap = 1024;
    size_t count = 0;
    Edge *edges = malloc(cap * sizeof(Edge));
    CSRGraph G;
    while (fgets(line, sizeof(line), fp) != NULL) {
        if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
        else {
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
    double t_io = omp_get_wtime() - t_io_start;

    // degree stats
    int *deg = calloc(max_id + 1, sizeof(int));
    for (size_t i = 0; i < count; i++) {
        deg[edges[i].u]++;
        deg[edges[i].v]++;
    }
    int active_v = 0;
    int max_deg = 0;
    for (int i = 0; i <= max_id; i++) {
        if (deg[i] > 0) {
            active_v++;
            if (deg[i] > max_deg) max_deg = deg[i];
        }
    }
    double avg_deg = (2.0 * count) / active_v;
    free(deg);

    // compare build times for symmetric csr vs dag csr
    double t0 = omp_get_wtime();
    CSRGraph G_sym = build_csr(edges, count, max_id);
    double t_build_sym = omp_get_wtime() - t0;
    free_csr_graph(&G_sym);

    t0 = omp_get_wtime();
    G = build_csr_dag(edges, count, max_id);
    double t_build_dag = omp_get_wtime() - t0;

    printf("GRAPH_STATS: V=%d E=%zu max_id=%d max_deg=%d avg_deg=%.2f t_io=%.6f t_build_sym=%.6f t_build_dag=%.6f\n",
           active_v, count, max_id, max_deg, avg_deg, t_io, t_build_sym, t_build_dag);

    free(edges);
    return G;
}

int main(int argc, char *argv[]) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <graph_file> <num_threads> <use_binary (0/1)>\n", argv[0]);
        return 1;
    }
    const char *filename = argv[1];
    int num_threads = atoi(argv[2]);
    int use_binary = atoi(argv[3]);
    const char *intersect = use_binary ? "Binary" : "Merge";

    CSRGraph G = load_graph(filename);

    const int NUM_RUNS = 5;
    double seq_times[5];
    double omp_times[5];

    // warm-up + 5 runs sequential
    long long seq_ans = count_triangles_seq(&G, use_binary);
    for (int r = 0; r < NUM_RUNS; r++) {
        double t0 = omp_get_wtime();
        long long ans = count_triangles_seq(&G, use_binary);
        seq_times[r] = omp_get_wtime() - t0;
        if (ans != seq_ans) {
            fprintf(stderr, "Error: inconsistent sequential count\n");
            return 1;
        }
    }

    // warm-up + 5 runs openmp
    long long omp_ans = count_triangles_omp(&G, num_threads, use_binary);
    if (seq_ans != omp_ans) {
        fprintf(stderr, "Race condition: seq=%lld vs omp=%lld\n", seq_ans, omp_ans);
        return 1;
    }
    for (int r = 0; r < NUM_RUNS; r++) {
        double t0 = omp_get_wtime();
        long long ans = count_triangles_omp(&G, num_threads, use_binary);
        omp_times[r] = omp_get_wtime() - t0;
        if (ans != seq_ans) {
            fprintf(stderr, "Race condition on run %d\n", r);
            return 1;
        }
    }

    printf("SEQ_TIMES: %.6f %.6f %.6f %.6f %.6f\n",
           seq_times[0], seq_times[1], seq_times[2], seq_times[3], seq_times[4]);
    printf("OMP_TIMES: %.6f %.6f %.6f %.6f %.6f\n",
           omp_times[0], omp_times[1], omp_times[2], omp_times[3], omp_times[4]);

    // sort times to get the median
    qsort(seq_times, NUM_RUNS, sizeof(double), compare_doubles);
    qsort(omp_times, NUM_RUNS, sizeof(double), compare_doubles);
    double med_seq = seq_times[2];
    double med_omp = omp_times[2];
    double speedup = med_seq / med_omp;
    double efficiency = (speedup / num_threads) * 100.0;

    printf("RESULT: Triangles=%lld Intersect=%s Threads=%d Median_Seq=%.6f Median_Omp=%.6f Speedup=%.2f Efficiency=%.2f%%\n",
           seq_ans, intersect, num_threads, med_seq, med_omp, speedup, efficiency);

    free_csr_graph(&G);
    return 0;
}