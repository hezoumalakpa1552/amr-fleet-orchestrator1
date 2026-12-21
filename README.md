# AMR Fleet Orchestrator

A reproducible C++20 warehouse fleet simulation with grid pathfinding, deterministic multi-robot movement arbitration, battery-aware task dispatch, CSV/JSON telemetry, Python KPI analysis, and GIF visualization.

## Features

- A* pathfinding on a generated 25 × 18 warehouse with racks, cross aisles, pickup/dropoff zones, and four chargers.
- Multiple AMRs with deterministic task generation and priority-aware dispatch.
- Per-cell energy accounting, automatic charging, charger reservation, movement conflict prevention, and blocked-route recovery.
- CMake static core library, command-line simulator, GoogleTest tests, and Python dashboards.

## Architecture

`amr_core` owns the map, pathfinder, fleet state machine, and telemetry exporter. `amr_demo` configures and runs the simulation. The Python scripts read the exported artifacts and create the dashboard and animation. See [docs/architecture.md](docs/architecture.md) and [docs/simulation_model.md](docs/simulation_model.md).

## Requirements

- C++20 compiler (GCC 12+, Clang 15+, or Visual Studio 2022), CMake 3.20+, and Git.
- Python 3.10+ and packages from `python/requirements.txt`.
- CMake downloads GoogleTest with FetchContent on first configure, so network access is needed unless the source is already cached.

## Build and test

### Windows PowerShell

```powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
```

### Linux / macOS

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Run a simulation

```sh
./build/amr_demo --robots 8 --ticks 300 --tasks 40 --seed 42 --out output
```

On Windows, run `build\Release\amr_demo.exe` (Visual Studio) or `build\amr_demo.exe` (MinGW) with the same options. `--help` lists supported arguments. Defaults come from `config/simulation_config.json` (six robots, 30 generated tasks, 300 ticks, seed 42); CLI values override those settings. Pass `--config FILE` to select another JSON config file.

## Analytics and visualization

```sh
python -m venv .venv
# Activate .venv, then:
python -m pip install -r python/requirements.txt
python python/analyze_metrics.py --input output
python python/visualize_fleet.py --input output
```

Add `--show` to the visualizer to display the animation window after saving. Python analysis creates `output/kpi_dashboard.png` at 300 DPI; visualization creates `output/fleet_simulation.gif` using Pillow.

## Outputs

- `warehouse_map.json`: grid and named operational zones.
- `simulation_trace.csv`: per tick and robot positions, battery, status, and task ID.
- `tasks_log.csv`: task lifecycle and timing fields.
- `robot_summary.csv`: distance, task, activity, and battery summary.
- `kpi_dashboard.png` and `fleet_simulation.gif`: generated Python visualizations.

Generated artifacts are ignored by Git; `output/.gitkeep` preserves the directory. CI builds, tests, runs a small simulation, and exercises both Python scripts.

## Git workflow

```sh
git init -b main
git add .
git commit -m "chore: initialize AMR fleet orchestrator"
```

Connect an authenticated GitHub CLI session with `gh auth login`, then create and push a private repository with `gh repo create amr-fleet-orchestrator --private --source=. --remote=origin --push`.

## Known limitations and future work

This is a grid-level simulator. Robot dynamics, traffic time windows, realistic charging curves, map loading from arbitrary layouts, and online replanning against moving reservations are outside this version. Follow-up work could add richer scheduling costs, formal deadlock handling, configurable map geometry, and larger scale benchmarks.
