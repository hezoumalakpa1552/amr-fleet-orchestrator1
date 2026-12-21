# Architecture

## Components

- `WarehouseMap` owns a contiguous row-major cell grid, operational zones, bounds checks, and four-neighbor queries.
- `Pathfinder` provides deterministic A* search and returns an optional path excluding the start cell.
- `FleetManager` owns robots and tasks, creates tasks from a seeded generator, dispatches by priority and age, advances state, accounts for energy, and resolves per-tick movement conflicts.
- `TelemetryExporter` serializes map, trace, task, and robot data to JSON and CSV.
- `amr_demo` validates CLI arguments and invokes the simulation and exporter.
- `analyze_metrics.py` calculates KPIs and plots measurements. `visualize_fleet.py` renders robot traces as an animated GIF.

## Data flow

The CLI creates a `SimulationConfig`, constructs the map and fleet, and calls `run`. Each tick generates due work, dispatches feasible tasks, plans charging, arbitrates proposed moves, updates task and robot states, and saves one trace sample per robot. At the end, the exporter writes the simulation artifacts. Python consumes those artifacts without modifying the C++ simulation.

## Movement arbitration

Robots are processed in stable ID order. A move is rejected if its destination is already reserved in the current tick or is occupied by another robot at the beginning of the tick. This prevents shared destinations and edge swaps, with conservative blocking for robots attempting to enter a cell that another robot may vacate. Repeatedly blocked routes are recalculated after a bounded wait.

## Build organization

`amr_core` is a static C++20 library. `amr_demo` and `amr_tests` link to it. GoogleTest is provided by CMake FetchContent. CTest discovers the unit and integration tests. The workflow performs the same build and runs both Python deliverables.
