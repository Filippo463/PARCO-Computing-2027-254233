# Parallel Triangle Counting in Shared Memory with OpenMP

Shared-memory parallel implementation of exact triangle counting on undirected simple graphs in C using OpenMP.

## Overview
- **Graph Representation:** Compressed Sparse Row (CSR) with degree-based edge orientation ($\text{deg}(u) < \text{deg}(v)$, tie-breaking by vertex ID) to build a Directed Acyclic Graph (DAG) and ensure each triangle is counted once in $O(\vert{}E\vert{}^{3/2})$ work.
- **Intersection Kernels:** Two selectable sorted list intersection strategies (`intersect_merge` and `intersect_binary`).
- **Parallelization:** Outer loop parallelized via `#pragma omp parallel for` with `reduction(+:triangles_found)` and `schedule(runtime)`, enabling runtime tuning of `OMP_SCHEDULE` and `OMP_PROC_BIND`.

## Repository Structure
```text
├── src/
│   └── tc.c                  # C source code (CSR/DAG builder, Merge/Binary kernels, OpenMP loop)
├── scripts/
│   ├── run_benchmarks.sh     # Automated benchmark sweep (240 configurations, 1 warm-up + 5 timed runs)
│   └── plot_results.py       # Generates performance figures from results.csv
├── results/
│   ├── results.csv           # Raw benchmark metrics (median & 90th percentile)
│   └── plots/                # Generated PNG plots included in the report
├── report/                   # Deliverable 1 PDF report
└── Makefile                  # Build configuration (-O3 -march=native -fopenmp)
```

## Build Instructions
Requires `gcc` with OpenMP support and `make` (tested with `gcc 15.2.0` on Ubuntu/WSL2):
```bash
make
```

## Datasets and Expected Output
Place the uncompressed edge lists from the [SNAP repository](https://snap.stanford.edu/data/) inside the `data/` directory. Self-loops and duplicate edges are automatically removed during loading.

| Dataset | Filename (`data/`) | $|V|$ | $|E|$ | Expected Triangles |
| :--- | :--- | ---: | ---: | ---: |
| `ca-HepTh` | `ca-HepTh.txt` | 9,875 | 25,973 | **28,339** |
| `ca-AstroPh` | `ca-AstroPh.txt` | 18,771 | 198,050 | **1,351,441** |
| `com-Amazon` | `com-amazon.ungraph.txt` | 334,863 | 925,872 | **667,129** |
| `com-DBLP` | `com-dblp.ungraph.txt` | 317,080 | 1,049,866 | **2,224,385** |
| `com-Youtube` | `com-youtube.ungraph.txt` | 1,134,890 | 2,987,624 | **3,056,386** |

## Running Benchmarks & Generating Plots
1. Run the full benchmark suite across all datasets, intersection methods, thread counts ($1, 2, 4, 8$), scheduling policies (`static`, `dynamic,16`, `guided`), and bindings (`close`, `spread`):
```bash
chmod +x scripts/run_benchmarks.sh
./scripts/run_benchmarks.sh
```
2. Generate the plots in `results/plots/` (requires `pandas` and `matplotlib`):
```bash
python3 scripts/plot_results.py
```
