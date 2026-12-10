#!/bin/bash

# Compila il codice per sicurezza
make || exit 1

mkdir -p results
OUT_FILE="results/results.csv"

# Intestazione del CSV
echo "dataset,V,E,max_deg,avg_deg,t_io,t_build_sym,t_build_dag,triangles,intersect,threads,schedule,bind,seq_median,seq_p90,omp_median,omp_p90,speedup,efficiency" > "$OUT_FILE"

DATASETS=(
    "data/ca-HepTh.txt"
    "data/ca-AstroPh.txt"
    "data/com-amazon.ungraph.txt"
    "data/com-dblp.ungraph.txt"
    "data/com-youtube.ungraph.txt"
)

THREADS=(1 2 4 8)
SCHEDULES=("static" "dynamic,16" "guided")
BINDS=("close" "spread")
INTERSECTS=(0 1) # 0 = Merge, 1 = Binary

total_runs=$(( ${#DATASETS[@]} * ${#THREADS[@]} * ${#SCHEDULES[@]} * ${#BINDS[@]} * ${#INTERSECTS[@]} ))
current=0

echo "Avvio di $total_runs configurazioni di benchmark..."

for g in "${DATASETS[@]}"; do
    ds_name=$(basename "$g" .txt)
    for inter in "${INTERSECTS[@]}"; do
        inter_name=$([ "$inter" -eq 0 ] && echo "Merge" || echo "Binary")
        for t in "${THREADS[@]}"; do
            for sched in "${SCHEDULES[@]}"; do
                for bind in "${BINDS[@]}"; do
                    current=$((current + 1))
                    printf "[%3d/%3d] %-22s | %-6s | T=%d | %-10s | bind=%-6s\n" \
                           "$current" "$total_runs" "$ds_name" "$inter_name" "$t" "$sched" "$bind"

                    # Esegue il binario e cattura tutto l'output
                    raw_out=$(OMP_SCHEDULE="$sched" OMP_PROC_BIND="$bind" ./tc "$g" "$t" "$inter")

                    # Estrae i dati, calcola mediana e 90° percentile e appende una riga al CSV
                    python3 -c '
import sys, re

raw = sys.stdin.read()
stats_m = re.search(r"GRAPH_STATS: V=(\d+) E=(\d+) max_id=\d+ max_deg=(\d+) avg_deg=([\d.]+) t_io=([\d.]+) t_build_sym=([\d.]+) t_build_dag=([\d.]+)", raw)
seq_m = re.search(r"SEQ_TIMES: ([\d. ]+)", raw)
omp_m = re.search(r"OMP_TIMES: ([\d. ]+)", raw)
res_m = re.search(r"Triangles=(\d+)", raw)

if not (stats_m and seq_m and omp_m and res_m):
    sys.exit(1)

V, E, max_deg, avg_deg, t_io, t_sym, t_dag = stats_m.groups()
triangles = res_m.group(1)

seq_t = sorted(float(x) for x in seq_m.group(1).split())
omp_t = sorted(float(x) for x in omp_m.group(1).split())

# Su 5 run ordinate [0..4]: mediana = indice 2, 90° percentile = indice 4 (o interpolazione lineare)
def pct90(arr):
    idx = 0.9 * (len(arr) - 1)
    lo = int(idx)
    hi = min(lo + 1, len(arr) - 1)
    return arr[lo] + (idx - lo) * (arr[hi] - arr[lo])

seq_med = seq_t[2]
seq_p90 = pct90(seq_t)
omp_med = omp_t[2]
omp_p90 = pct90(omp_t)

threads = int(sys.argv[1])
speedup = seq_med / omp_med
eff = (speedup / threads) * 100.0

row = [
    sys.argv[2], V, E, max_deg, avg_deg, t_io, t_sym, t_dag, triangles,
    sys.argv[3], str(threads), f"\"{sys.argv[4]}\"", sys.argv[5],
    f"{seq_med:.6f}", f"{seq_p90:.6f}", f"{omp_med:.6f}", f"{omp_p90:.6f}",
    f"{speedup:.2f}", f"{eff:.2f}"
]
print(",".join(row))
' "$t" "$ds_name" "$inter_name" "$sched" "$bind" <<< "$raw_out" >> "$OUT_FILE"

                done
            done
        done
    done
done

echo "Completato! Dati salvati in $OUT_FILE"