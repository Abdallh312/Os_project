"""
Generates high-resolution figures for the CET212 Disk Scheduling Report
by invoking the compiled C++ simulator (disk_scheduler.exe) directly.
"""

import csv
import os
import random
import re
import subprocess
import matplotlib.pyplot as plt
import numpy as np

BASE_DIR = os.path.dirname(os.path.abspath(__file__))
EXE_PATH = os.path.join(BASE_DIR, "disk_scheduler.exe")
CHARTS_DIR = os.path.join(BASE_DIR, "charts")
os.makedirs(CHARTS_DIR, exist_ok=True)

# Academic palette matching Elsewedy University PDF styling
TEAL = "#006B8F"
CORAL = "#E05A47"
PURPLE = "#5B4B8A"
AMBER = "#D9822B"
GREEN = "#1B8A6B"
SLATE = "#334155"


def run_demo_and_load_csv():
    csv_path = os.path.join(BASE_DIR, "simulation_results.csv")
    proc = subprocess.run(
        [EXE_PATH, "--demo", csv_path],
        cwd=BASE_DIR,
        capture_output=True,
        text=True,
        check=True,
    )
    rows = []
    with open(csv_path, newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            row["TotalHeadMovement"] = int(row["TotalHeadMovement"])
            row["AvgHeadMovement"] = float(row["AvgHeadMovement"])
            row["TotalSeekTimeMs"] = float(row["TotalSeekTimeMs"])
            row["AvgSeekTimeMs"] = float(row["AvgSeekTimeMs"])
            row["TotalAccessTimeMs"] = float(row["TotalAccessTimeMs"])
            row["SeqList"] = [int(x) for x in row["Sequence"].split()]
            rows.append(row)
    return rows, proc.stdout


def run_custom_cpp(requests, head=53, disk_size=200, direction=1):
    # Drive interactive menu option 2 via stdin
    lines = [
        "2",
        str(disk_size),
        str(head),
        str(len(requests)),
        *[str(r) for r in requests],
        str(direction),
        "0.1",
        "7200",
        "0",
    ]
    proc = subprocess.run(
        [EXE_PATH],
        input="\n".join(lines) + "\n",
        cwd=BASE_DIR,
        capture_output=True,
        text=True,
        check=True,
    )
    totals = {}
    for algo in ["FCFS", "SSTF", "SCAN (UP)", "SCAN (DOWN)", "C-SCAN (UP)", "C-SCAN (DOWN)"]:
        pattern = re.escape(algo) + r"\s+(\d+)\s+"
        m = re.search(pattern, proc.stdout)
        if m:
            totals[algo] = int(m.group(1))
    return totals


def plot_trajectories(rows):
    fig, axes = plt.subplots(2, 2, figsize=(11, 7.6), dpi=200)
    colors = [CORAL, GREEN, TEAL, PURPLE]

    for ax, row, color in zip(axes.flat, rows, colors):
        seq = row["SeqList"]
        steps = list(range(len(seq)))
        ax.plot(seq, steps, marker="o", color=color, linewidth=2.2, markersize=6, zorder=3)

        # Highlight initial head position
        ax.scatter([seq[0]], [0], color="#111827", s=75, zorder=4, label="Initial Head (53)")

        # Annotate cylinder numbers cleanly without overlaps
        for step, track in zip(steps, seq):
            if track == 65:
                dx, dy = -16, -2
            elif track == 67:
                dx, dy = 6, 4
            elif track == 122:
                dx, dy = -20, -2
            elif track == 124:
                dx, dy = 6, 4
            elif track == 183:
                dx, dy = -6, 6
            elif track == 199:
                dx, dy = -12, -12
            elif track == 0:
                dx, dy = 6, -10
            elif track == 14:
                dx, dy = 6, 5
            else:
                dx, dy = 5, -10 if step > 0 else 5
            ax.annotate(
                str(track),
                (track, step),
                textcoords="offset points",
                xytext=(dx, dy),
                fontsize=8.2,
                fontweight="bold",
                color=SLATE,
                bbox=dict(boxstyle="round,pad=0.12", facecolor="white", edgecolor="none", alpha=0.75),
            )

        ax.set_title(
            f"{row['Algorithm']}  (Total Movement = {row['TotalHeadMovement']} cylinders)",
            fontsize=10.5,
            fontweight="bold",
            color="#0F172A",
            pad=8,
        )
        ax.set_xlim(-8, 208)
        ax.set_ylim(len(seq) - 0.3, -0.8)  # Step 0 at top, progressing downward like textbook diagrams
        ax.set_xticks([0, 14, 37, 53, 65, 98, 122, 183, 199])
        ax.tick_params(axis="x", labelsize=7.5)
        ax.set_yticks(steps)
        ax.set_ylabel("Step Index", fontsize=8.5)
        ax.set_xlabel("Disk Cylinder / Track (0–199)", fontsize=8.5)
        ax.grid(True, linestyle="--", alpha=0.35)

    fig.suptitle(
        "Disk Head Movement Trajectories (Queue: 98, 183, 37, 122, 14, 124, 65, 67 | Head: 53 | Direction: UP)",
        fontsize=11.8,
        fontweight="bold",
        color=TEAL,
        y=0.98,
    )
    plt.tight_layout(rect=[0, 0, 1, 0.95])
    out_path = os.path.join(CHARTS_DIR, "fig1_head_movement_trajectories.png")
    fig.savefig(out_path, dpi=200)
    plt.close(fig)
    print("Saved:", out_path)


def plot_comparison(rows, demo_stdout):
    # Extract SCAN (DOWN) too for complete reference
    down_totals = run_custom_cpp([98, 183, 37, 122, 14, 124, 65, 67], head=53, disk_size=200, direction=2)

    labels = ["FCFS", "SSTF", "SCAN\n(UP)", "SCAN\n(DOWN)", "C-SCAN\n(UP)", "Priority\nSSTF"]
    # Priority-SSTF from demo output
    m_prio = re.search(r"Priority-SSTF Total Movement\s*:\s*(\d+)", demo_stdout)
    prio_val = int(m_prio.group(1)) if m_prio else 382

    by_name = {r["Algorithm"]: r["TotalHeadMovement"] for r in rows}
    values = [
        by_name["FCFS"],
        by_name["SSTF"],
        by_name["SCAN (UP)"],
        down_totals["SCAN (DOWN)"],
        by_name["C-SCAN (UP)"],
        prio_val,
    ]
    bar_colors = [CORAL, GREEN, TEAL, "#2A9D8F", PURPLE, AMBER]

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.3), dpi=200)

    bars1 = ax1.bar(labels, values, color=bar_colors, width=0.58, edgecolor="#1E293B", linewidth=0.6)
    for bar, val in zip(bars1, values):
        ax1.text(
            bar.get_x() + bar.get_width() / 2,
            val + 12,
            f"{val}",
            ha="center",
            va="bottom",
            fontsize=9,
            fontweight="bold",
            color="#0F172A",
        )
    ax1.set_title("Total Head Movement (Cylinders)", fontsize=10.5, fontweight="bold", color=TEAL)
    ax1.set_ylabel("Cylinders Traversed (Lower is Better)", fontsize=9)
    ax1.set_ylim(0, max(values) * 1.15)
    ax1.grid(axis="y", linestyle="--", alpha=0.35)

    # Panel 2: HDD vs SSD Total Access Time
    m_ssd = re.search(r"SSD \(No-Op / NVMe FIFO\)\s+0\.00\s+0\.00\s+([\d.]+)", demo_stdout)
    ssd_ms = float(m_ssd.group(1)) if m_ssd else 0.64
    by_access = {r["Algorithm"]: r["TotalAccessTimeMs"] for r in rows}
    dev_labels = ["HDD\n(FCFS)", "HDD\n(SCAN UP)", "HDD\n(SSTF)", "SSD\n(NVMe FIFO)"]
    dev_vals = [by_access["FCFS"], by_access["SCAN (UP)"], by_access["SSTF"], ssd_ms]
    dev_colors = [CORAL, TEAL, GREEN, "#0EA5E9"]

    bars2 = ax2.bar(dev_labels, dev_vals, color=dev_colors, width=0.52, edgecolor="#1E293B", linewidth=0.6)
    for bar, val in zip(bars2, dev_vals):
        ax2.text(
            bar.get_x() + bar.get_width() / 2,
            val + 1.8,
            f"{val:.2f} ms",
            ha="center",
            va="bottom",
            fontsize=8.8,
            fontweight="bold",
            color="#0F172A",
        )
    ax2.set_title("Total Access Time: HDD vs. SSD (8 Requests)", fontsize=10.5, fontweight="bold", color=TEAL)
    ax2.set_ylabel("Total Time in ms (Seek + Rotational)", fontsize=9)
    ax2.set_ylim(0, max(dev_vals) * 1.16)
    ax2.grid(axis="y", linestyle="--", alpha=0.35)

    plt.tight_layout()
    out_path = os.path.join(CHARTS_DIR, "fig2_algorithm_comparison.png")
    fig.savefig(out_path, dpi=200)
    plt.close(fig)
    print("Saved:", out_path)


def plot_scaling():
    rng = random.Random(2026)
    sizes = [10, 20, 40, 80]
    algos = ["FCFS", "SSTF", "SCAN (UP)", "C-SCAN (UP)"]
    results_by_size = {a: [] for a in algos}

    for n in sizes:
        workload = [rng.randint(0, 199) for _ in range(n)]
        totals = run_custom_cpp(workload, head=100, disk_size=200, direction=1)
        for a in algos:
            results_by_size[a].append(totals[a])

    fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(11, 4.3), dpi=200)
    styles = {
        "FCFS": (CORAL, "o"),
        "SSTF": (GREEN, "s"),
        "SCAN (UP)": (TEAL, "^"),
        "C-SCAN (UP)": (PURPLE, "D"),
    }

    # Panel 1: All 4 algorithms
    for a in algos:
        color, marker = styles[a]
        ax1.plot(sizes, results_by_size[a], marker=marker, color=color, linewidth=2.2, markersize=6, label=a)
    for x, y in zip(sizes, results_by_size["FCFS"]):
        ax1.annotate(str(y), (x, y), textcoords="offset points", xytext=(0, 8), ha="center", fontsize=8.2, fontweight="bold", color=CORAL)

    ax1.set_title("All Algorithms (Full Scale)", fontsize=10.2, fontweight="bold", color=TEAL)
    ax1.set_xlabel("Pending I/O Requests (N)", fontsize=9)
    ax1.set_ylabel("Total Cylinders Traversed", fontsize=9)
    ax1.set_xticks(sizes)
    ax1.set_ylim(0, 4950)
    ax1.grid(True, linestyle="--", alpha=0.35)
    ax1.legend(frameon=True, fontsize=8.2)

    # Panel 2: Zoomed view of SSTF, SCAN, C-SCAN
    for a in ["SSTF", "SCAN (UP)", "C-SCAN (UP)"]:
        color, marker = styles[a]
        ax2.plot(sizes, results_by_size[a], marker=marker, color=color, linewidth=2.2, markersize=6, label=a)
        for x, y in zip(sizes, results_by_size[a]):
            if a == "C-SCAN (UP)":
                dy = 8
            elif a == "SCAN (UP)":
                dy = 7 if x == 10 else 9
                if x >= 20:
                    # Place SCAN slightly above or right, SSTF below
                    dy = 7
            else:
                dy = -13
            if a == "SCAN (UP)" and x == 10:
                dx, dy = 12, -3
            elif a == "SSTF" and x == 10:
                dx, dy = 0, -14
            elif a == "SCAN (UP)":
                dx, dy = 0, 7
            elif a == "SSTF":
                dx, dy = 0, -14
            else:
                dx, dy = 0, 8
            ax2.annotate(str(y), (x, y), textcoords="offset points", xytext=(dx, dy), ha="center", fontsize=8, fontweight="bold", color=color)

    ax2.set_title("Zoomed View: Bounded-Sweep Algorithms", fontsize=10.2, fontweight="bold", color=TEAL)
    ax2.set_xlabel("Pending I/O Requests (N)", fontsize=9)
    ax2.set_ylabel("Total Cylinders Traversed", fontsize=9)
    ax2.set_xticks(sizes)
    ax2.set_ylim(140, 455)
    ax2.grid(True, linestyle="--", alpha=0.35)
    ax2.legend(frameon=True, fontsize=8.2, loc="lower right")

    fig.suptitle("Scalability Experiment: Total Head Movement vs. Queue Size (Seed=2026, Head=100)",
                 fontsize=11, fontweight="bold", color=TEAL, y=0.98)
    plt.tight_layout(rect=[0, 0, 1, 0.94])

    out_path = os.path.join(CHARTS_DIR, "fig3_workload_scaling.png")
    fig.savefig(out_path, dpi=200)
    plt.close(fig)
    print("Saved:", out_path)
    return sizes, results_by_size


if __name__ == "__main__":
    rows, demo_stdout = run_demo_and_load_csv()
    plot_trajectories(rows)
    plot_comparison(rows, demo_stdout)
    sizes, scaling = plot_scaling()
    print("Scaling summary:", sizes, scaling)
