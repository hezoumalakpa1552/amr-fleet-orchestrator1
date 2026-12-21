#!/usr/bin/env python3
"""Render exported fleet telemetry to an animated GIF."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import pandas as pd
import matplotlib.pyplot as plt
from matplotlib.animation import FuncAnimation, PillowWriter

COLORS = {"idle": "#34495e", "moving_to_pickup": "#2980b9", "carrying_task": "#27ae60", "moving_to_charger": "#e67e22", "charging": "#8e44ad"}

def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, default=Path("output"))
    parser.add_argument("--show", action="store_true")
    args = parser.parse_args(); root = args.input
    warehouse = json.loads((root / "warehouse_map.json").read_text(encoding="utf-8"))
    trace = pd.read_csv(root / "simulation_trace.csv")
    tasks = pd.read_csv(root / "tasks_log.csv")
    if trace.empty: raise SystemExit("simulation trace is empty; run amr_demo first")
    ticks = sorted(trace.tick.unique()); width, height = warehouse["width"], warehouse["height"]
    frame_step = max(1, len(ticks) // 600); ticks = ticks[::frame_step]
    fig, ax = plt.subplots(figsize=(12, 8)); fig.subplots_adjust(right=.78)
    palette = {"empty": "#e7e9eb", "obstacle": "#3d4145", "charging_station": "#f1c40f", "pickup_zone": "#3498db", "dropoff_zone": "#2ecc71"}
    from matplotlib.colors import ListedColormap
    values = {name: i for i, name in enumerate(palette)}
    image = [[values[v] for v in row] for row in warehouse["grid"]]
    ax.imshow(image, cmap=ListedColormap(list(palette.values())), vmin=0, vmax=len(palette)-1, origin="upper", interpolation="nearest")
    ax.set_xlim(-.5, width-.5); ax.set_ylim(height-.5, -.5); ax.set_xticks(range(width)); ax.set_yticks(range(height)); ax.grid(color="white", alpha=.25, linewidth=.4); ax.set_xlabel("X cell"); ax.set_ylabel("Y cell")
    ax.set_title("AMR Fleet Simulation")
    for p in warehouse["charging_stations"]: ax.scatter(p["x"],p["y"],marker="*",s=180,color="#f39c12",edgecolor="black")
    robots = sorted(trace.robot_id.unique()); artists = {}; trails = {}
    for rid in robots:
        artists[rid] = ax.scatter([], [], s=150, edgecolor="white", linewidth=1.2, zorder=5)
        trails[rid], = ax.plot([], [], linewidth=1, alpha=.35)
    hud = fig.text(.80,.95,"",va="top",fontsize=10,family="monospace")
    completed = tasks[tasks.status == "completed"]
    def update(frame):
        tick = ticks[frame]; data = trace[trace.tick == tick]
        for rid in robots:
            row = data[data.robot_id == rid].iloc[0]; artists[rid].set_offsets([[row.x,row.y]]); artists[rid].set_color(COLORS.get(row.status,"black"))
            artists[rid].set_label(f"Robot {rid}")
            past = trace[(trace.robot_id == rid) & (trace.tick <= tick)].tail(12); trails[rid].set_data(past.x,past.y); trails[rid].set_color(COLORS.get(row.status,"black"))
        active = data.task_id.notna().sum(); avg = data.battery.mean()
        done_ticks = pd.to_numeric(completed.completed_tick, errors="coerce")
        created = pd.to_numeric(tasks.created_tick, errors="coerce")
        assigned = pd.to_numeric(tasks.assigned_tick, errors="coerce")
        done = int((done_ticks <= tick).sum())
        pending = int(((created <= tick) & (assigned.isna() | (assigned > tick))).sum())
        hud.set_text(f"Tick: {tick} / {max(trace.tick)}\nCompleted: {done}\nPending: {pending}\nActive: {active}\nFleet battery: {avg:.1f}%\n\n" + "\n".join(f"● {name}" for name in COLORS))
        return list(artists.values()) + list(trails.values()) + [hud]
    animation = FuncAnimation(fig, update, frames=len(ticks), interval=100, blit=False, repeat=False)
    animation.save(root / "fleet_simulation.gif", writer=PillowWriter(fps=10))
    if args.show: plt.show()
    plt.close(fig)

if __name__ == "__main__":
    main()
