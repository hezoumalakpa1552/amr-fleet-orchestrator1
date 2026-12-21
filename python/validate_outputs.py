"""Validate simulator telemetry invariants and file consistency."""
from __future__ import annotations
import argparse
import json
from pathlib import Path
import pandas as pd

def validate(root: Path) -> None:
    map_data = json.loads((root / "warehouse_map.json").read_text(encoding="utf-8"))
    trace = pd.read_csv(root / "simulation_trace.csv")
    tasks = pd.read_csv(root / "tasks_log.csv")
    robots = pd.read_csv(root / "robot_summary.csv")
    assert len(map_data["grid"]) == map_data["height"]
    assert all(len(row) == map_data["width"] for row in map_data["grid"])
    assert trace["battery"].between(0, 100).all()
    assert (trace["battery"] > 0).all(), "robot battery depleted during simulation"
    assert trace["x"].between(0, map_data["width"] - 1).all() and trace["y"].between(0, map_data["height"] - 1).all()
    assert not trace.duplicated(["tick", "x", "y"]).any(), "multiple robots occupy a cell in one tick"
    if not trace.empty:
        assert all(map_data["grid"][int(row.y)][int(row.x)] != "obstacle" for row in trace.itertuples())
        ordered = trace.sort_values(["robot_id", "tick"]).copy()
        previous = ordered.groupby("robot_id")[["x", "y"]].shift().rename(columns={"x": "previous_x", "y": "previous_y"})
        moves = pd.concat([ordered, previous], axis=1).dropna(subset=["previous_x", "previous_y"])
        pairs = moves.merge(moves, on="tick", suffixes=("_a", "_b"))
        swaps = pairs[(pairs.robot_id_a < pairs.robot_id_b) & (pairs.x_a == pairs.previous_x_b) & (pairs.y_a == pairs.previous_y_b) & (pairs.x_b == pairs.previous_x_a) & (pairs.y_b == pairs.previous_y_a)]
        assert swaps.empty, "head-on edge-swap collision detected"
        robots_per_tick = trace.groupby("tick").robot_id.nunique()
        assert robots_per_tick.nunique() == 1, "robot samples are missing from some ticks"
    assert (tasks.loc[tasks.status == "completed", "completed_tick"].notna()).all()
    assert (tasks.loc[tasks.status == "completed", "assigned_tick"].notna()).all()
    assert robots["final_battery"].between(0, 100).all()
    assert set(robots.robot_id) == set(trace.robot_id.unique()) if not trace.empty else True

if __name__ == "__main__":
    parser = argparse.ArgumentParser(); parser.add_argument("--input", type=Path, default=Path("output")); args = parser.parse_args()
    validate(args.input); print("Telemetry validation passed")
