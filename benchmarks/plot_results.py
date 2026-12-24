"""plot_results.py - turns benchmarks/results/results.csv into plots + a summary table.
Usage:  python benchmarks/plot_results.py        (needs:  pip install matplotlib)
Takes the MEDIAN of the repeated runs of each (structure, N).
Outputs (in benchmarks/results/): time_by_operation.png, memory.png, steps.png, summary.md
"""
import csv, os, statistics, sys
from collections import defaultdict

HERE = os.path.dirname(os.path.abspath(__file__))
RES = os.path.join(HERE, "results")
SRC = os.path.join(RES, "results.csv")
if not os.path.exists(SRC):
    sys.exit("results.csv not found - run run_all first")

rows = list(csv.DictReader(open(SRC)))
NUM = ["N", "load_ms", "lookup_ms", "range_ms", "insert_ms", "delete_ms", "mixed_ms",
       "load_steps", "lookup_steps", "range_steps", "insert_steps", "delete_steps", "mixed_steps",
       "aux_count", "struct_peak_mb", "process_peak_mb", "checksum"]
groups = defaultdict(list)
for r in rows:
    for k in NUM: r[k] = float(r[k])
    groups[(r["structure"], int(r["N"]))].append(r)

def med(structure, n, col):
    return statistics.median(r[col] for r in groups[(structure, n)])

structs = sorted({s for s, _ in groups}, key=["DoublyLinkedList", "AVLTree", "HashTable"].index)
sizes = sorted({n for _, n in groups})

# --- correctness check: every structure must give the same checksum at the same N
ok = True
for n in sizes:
    sums = {r["checksum"] for s in structs for r in groups[(s, n)]}
    if len(sums) != 1:
        ok = False; print(f"WARNING: checksums differ at N={n}: {sums}")
print("Checksums identical across all structures and runs: ", "YES" if ok else "NO")

phases = [("load_ms", "Bulk load"), ("lookup_ms", "10,000 lookups"), ("range_ms", "1,000 range queries"),
          ("insert_ms", "5,000 inserts"), ("delete_ms", "5,000 deletes"), ("mixed_ms", "10,000 mixed ops")]

try:
    import matplotlib; matplotlib.use("Agg")
    import matplotlib.pyplot as plt
except ImportError:
    plt = None
    print("matplotlib not installed - skipping PNG plots (summary.md is still written). Install: pip install matplotlib")

colors = {"DoublyLinkedList": "#d62728", "AVLTree": "#1f77b4", "HashTable": "#2ca02c"}
if plt:
    fig, axes = plt.subplots(2, 3, figsize=(15, 8))
    for ax, (col, title) in zip(axes.flat, phases):
        for s in structs:
            ax.plot(sizes, [med(s, n, col) for n in sizes], marker="o", label=s, color=colors.get(s))
        ax.set_title(title); ax.set_xlabel("N (records)"); ax.set_ylabel("time (ms), log scale")
        ax.set_yscale("log"); ax.grid(True, alpha=0.3)
    axes[0][0].legend()
    fig.suptitle("Execution time by operation (median of repeated runs, lower is better)")
    fig.tight_layout(); fig.savefig(os.path.join(RES, "time_by_operation.png"), dpi=150); plt.close(fig)

    fig, axes = plt.subplots(1, 2, figsize=(11, 4.2))
    for s in structs:
        axes[0].plot(sizes, [med(s, n, "struct_peak_mb") for n in sizes], marker="o", label=s, color=colors.get(s))
        axes[1].plot(sizes, [med(s, n, "process_peak_mb") for n in sizes], marker="o", label=s, color=colors.get(s))
    axes[0].set_title("Structure memory (computed from node/slot sizes)"); axes[1].set_title("Peak process RAM (OS-reported)")
    for ax in axes: ax.set_xlabel("N (records)"); ax.set_ylabel("MB"); ax.grid(True, alpha=0.3)
    axes[0].legend(); fig.tight_layout(); fig.savefig(os.path.join(RES, "memory.png"), dpi=150); plt.close(fig)

    fig, ax = plt.subplots(figsize=(7, 4.5))
    for s in structs:
        ax.plot(sizes, [med(s, n, "lookup_steps") / 10000 for n in sizes], marker="o", label=s, color=colors.get(s))
    ax.set_yscale("log"); ax.set_xlabel("N (records)"); ax.set_ylabel("average steps per lookup (log scale)")
    ax.set_title("Work per exact lookup"); ax.grid(True, alpha=0.3); ax.legend()
    fig.tight_layout(); fig.savefig(os.path.join(RES, "steps.png"), dpi=150); plt.close(fig)

# --- summary.md: full table at every N + ranking at the largest N
big = sizes[-1]
out = ["# Benchmark summary (median of repeated runs)\n"]
for n in sizes:
    out.append(f"\n## N = {n:,}\n")
    out.append("| Structure | load ms | lookup ms | range ms | insert ms | delete ms | mixed ms | struct MB | peak RAM MB | aux |")
    out.append("|---|---|---|---|---|---|---|---|---|---|")
    for s in structs:
        m = lambda c: med(s, n, c)
        aux = groups[(s, n)][0]["aux_name"]
        out.append(f"| {s} | {m('load_ms'):.2f} | {m('lookup_ms'):.2f} | {m('range_ms'):.2f} | {m('insert_ms'):.2f} | "
                   f"{m('delete_ms'):.2f} | {m('mixed_ms'):.2f} | {m('struct_peak_mb'):.2f} | {m('process_peak_mb'):.2f} | "
                   f"{aux} {int(m('aux_count'))} |")
out.append(f"\n## Ranking at N = {big:,} (1 = fastest)\n")
out.append("| Operation | " + " | ".join(structs) + " | Best | Worst |")
out.append("|---|" + "---|" * (len(structs) + 2))
for col, title in phases + [("struct_peak_mb", "Structure memory")]:
    vals = {s: med(s, big, col) for s in structs}
    order = sorted(structs, key=lambda s: vals[s])
    out.append(f"| {title} | " + " | ".join(f"{vals[s]:.2f} (#{order.index(s) + 1})" for s in structs) +
               f" | **{order[0]}** | **{order[-1]}** |")
open(os.path.join(RES, "summary.md"), "w").write("\n".join(out) + "\n")
print("\n".join(out[-12:]))
print("\nwrote summary.md" + (" and 3 PNG plots" if plt else ""))
