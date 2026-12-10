import os
import pandas as pd
import matplotlib.pyplot as plt

os.makedirs("results/plots", exist_ok=True)
df = pd.read_csv("results/results.csv")

labels = {
    "ca-HepTh": "ca-HepTh",
    "ca-AstroPh": "ca-AstroPh",
    "com-amazon.ungraph": "com-Amazon",
    "com-dblp.ungraph": "com-DBLP",
    "com-youtube.ungraph": "com-Youtube",
}
order = ["ca-HepTh", "ca-AstroPh", "com-Amazon", "com-DBLP", "com-Youtube"]
df["name"] = df["dataset"].map(labels)

plt.rcParams.update({
    "font.size": 11,
    "axes.titlesize": 12,
    "axes.grid": True,
    "grid.alpha": 0.3,
})

# 1. merge vs binary (sequential)
fig, ax = plt.subplots(figsize=(8, 5))
t_seq = (df.groupby(["name", "intersect"], sort=False)["seq_median"].median().unstack() * 1000).loc[order]
t_seq[["Merge", "Binary"]].plot(kind="bar", ax=ax, width=0.7)
ax.set_yscale("log")
ax.set_title("Merge vs Binary Search (Sequential)")
ax.set_xlabel("Dataset")
ax.set_ylabel("Median Time (ms)")
ax.tick_params(axis="x", rotation=15)
plt.tight_layout()
plt.savefig("results/plots/fig1_merge_vs_binary.png", dpi=300)
plt.close()

# 2. strong scaling
fig, ax = plt.subplots(figsize=(8, 5))
s_df = df[(df["intersect"] == "Merge") & (df["bind"] == "close")]
scaling = s_df.groupby(["name", "threads"], sort=False)["speedup"].max().unstack(0)

for ds in order:
    ax.plot(scaling.index, scaling[ds], marker="o", label=ds)
ax.plot([1, 2, 4, 8], [1, 2, 4, 8], "k--", alpha=0.4, label="Ideal")
ax.set_title("Strong Scaling (Merge, bind=close)")
ax.set_xlabel("Threads")
ax.set_ylabel("Speedup")
ax.set_xticks([1, 2, 4, 8])
ax.legend()
plt.tight_layout()
plt.savefig("results/plots/fig2_strong_scaling.png", dpi=300)
plt.close()

# 3. scheduling at 8 threads
fig, ax = plt.subplots(figsize=(8, 5))
sc_df = df[(df["intersect"] == "Merge") & (df["bind"] == "close") & (df["threads"] == 8)]
sched = sc_df.pivot(index="name", columns="schedule", values="speedup").loc[order]
sched[["static", "guided", "dynamic,16"]].plot(kind="bar", ax=ax, width=0.75)
ax.set_title("OpenMP Scheduling at 8 Threads (Merge, bind=close)")
ax.set_xlabel("Dataset")
ax.set_ylabel("Speedup")
ax.tick_params(axis="x", rotation=15)
plt.tight_layout()
plt.savefig("results/plots/fig3_scheduling_comparison.png", dpi=300)
plt.close()

# 4. build time vs parallel count
fig, ax = plt.subplots(figsize=(8, 5))
stats = df.groupby("name", sort=False).agg(
    V=("V", "first"),
    E=("E", "first"),
    max_deg=("max_deg", "first"),
    avg_deg=("avg_deg", "first"),
    triangles=("triangles", "first"),
    t_io=("t_io", lambda x: x.median() * 1000),
    t_sym=("t_build_sym", lambda x: x.median() * 1000),
    t_dag=("t_build_dag", lambda x: x.median() * 1000),
).loc[order]

t_omp = df[(df["threads"] == 8) & (df["intersect"] == "Merge")].groupby("name", sort=False)["omp_median"].min().loc[order] * 1000

comp = pd.DataFrame({
    "Build CSR (Sym)": stats["t_sym"],
    "Build CSR (DAG)": stats["t_dag"],
    "Count OMP (8T)": t_omp,
})
comp.plot(kind="bar", ax=ax, width=0.75)
ax.set_yscale("log")
ax.set_title("Preprocessing vs Parallel Count (8 Threads)")
ax.set_xlabel("Dataset")
ax.set_ylabel("Median Time (ms)")
ax.tick_params(axis="x", rotation=15)
plt.tight_layout()
plt.savefig("results/plots/fig4_preprocessing_breakdown.png", dpi=300)
plt.close()

print(stats.round(2).to_string())