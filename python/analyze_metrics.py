#!/usr/bin/env python3
"""Analyze AMR simulator telemetry and create a 2x2 KPI dashboard."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("output"))
    args = parser.parse_args()
    root = args.input
    trace = pd.read_csv(root / "simulation_trace.csv")
    tasks = pd.read_csv(root / "tasks_log.csv")
    robots = pd.read_csv(root / "robot_summary.csv")
    warehouse = json.loads((root / "warehouse_map.json").read_text(encoding="utf-8"))
    complete = tasks[tasks.status == "completed"]
    wait = pd.to_numeric(complete.wait_time, errors="coerce").dropna()
    cycle = pd.to_numeric(complete.completion_time, errors="coerce").dropna()
    total_ticks = int(trace.tick.max()) if not trace.empty else 0
    usage_den = max(1, int(robots[["ticks_idle", "ticks_working", "ticks_charging"]].to_numpy().sum()))
    kpis = {"tasks_generated": int(len(tasks)), "tasks_completed": int(len(complete)), "throughput_per_100_ticks": (100 * len(complete) / total_ticks if total_ticks else 0), "average_wait_ticks": float(wait.mean()) if len(wait) else 0, "median_wait_ticks": float(wait.median()) if len(wait) else 0, "average_cycle_ticks": float(cycle.mean()) if len(cycle) else 0, "fleet_utilization_percent": 100 * int(robots.ticks_working.sum()) / usage_den if len(robots) else 0, "charging_time_percent": 100 * int(robots.ticks_charging.sum()) / usage_den if len(robots) else 0, "idle_time_percent": 100 * int(robots.ticks_idle.sum()) / usage_den if len(robots) else 0, "total_distance_cells": int(robots.cells_traveled.sum()), "average_distance_per_robot": float(robots.cells_traveled.mean()) if len(robots) else 0, "average_battery_consumption_percent": float(100 - robots.final_battery.mean()) if len(robots) else 0}
    print(json.dumps(kpis, indent=2))
    plt.style.use("seaborn-v0_8-whitegrid")
    fig, axes = plt.subplots(2, 2, figsize=(14, 10), constrained_layout=True)
    fig.suptitle("AMR Fleet Operations Dashboard", fontsize=17, fontweight="bold")
    ax = axes[0, 0]
    if not trace.empty:
        for rid, group in trace.groupby("robot_id"):
            ax.plot(group.tick, group.battery, linewidth=1.5, label=f"Robot {rid}")
    ax.axhline(25, color="#c0392b", linestyle="--", linewidth=1, label="Critical 25%")
    ax.set(title="Battery evolution", xlabel="Simulation tick", ylabel="Battery (%)", ylim=(0, 105))
    ax.legend(fontsize=8, ncol=2)
    ax = axes[0, 1]
    if not robots.empty:
        x = np.arange(len(robots)); ax.bar(x, robots.ticks_working, label="Working", color="#2878b5"); ax.bar(x, robots.ticks_charging, bottom=robots.ticks_working, label="Charging", color="#f39c12"); ax.bar(x, robots.ticks_idle, bottom=robots.ticks_working + robots.ticks_charging, label="Idle", color="#95a5a6"); ax.set_xticks(x, robots.robot_id.astype(str))
    ax.set(title="Fleet time by robot", xlabel="Robot ID", ylabel="Ticks"); ax.legend()
    ax = axes[1, 0]
    data = [wait.to_numpy(dtype=float), cycle.to_numpy(dtype=float)]
    if any(len(d) for d in data): ax.boxplot(data, tick_labels=["Wait", "Cycle"], showmeans=True)
    else: ax.text(.5, .5, "No completed tasks", ha="center", va="center", transform=ax.transAxes)
    ax.set(title="Task performance", ylabel="Ticks")
    ax = axes[1, 1]
    h, w = int(warehouse["height"]), int(warehouse["width"]); heat = np.zeros((h, w), dtype=float)
    if not trace.empty:
        counts = trace.groupby(["y", "x"]).size()
        for (y, x), value in counts.items(): heat[int(y), int(x)] = value
    ax.imshow(heat, cmap="YlOrRd", interpolation="nearest", origin="upper")
    grid = np.array(warehouse["grid"]); oy, ox = np.where(grid == "obstacle"); ax.scatter(ox, oy, marker="s", s=18, color="#333333", label="Rack")
    ax.set(title="Warehouse traffic density", xlabel="X cell", ylabel="Y cell", aspect="equal"); ax.legend(loc="upper right", fontsize=8)
    fig.savefig(root / "kpi_dashboard.png", dpi=300, bbox_inches="tight")
    plt.close(fig)

if __name__ == "__main__":
    main()
