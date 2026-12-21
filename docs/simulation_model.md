# Simulation model

## Warehouse and navigation

The default map is 25 × 18 cells with long rack banks, cross aisles, reception and shipping endpoints, and four corner charging points. Cells are stored as one contiguous vector at `y * width + x`. Four-directional A* uses Manhattan distance and deterministic tie breaking.

## State machines

Tasks move from pending to in progress when an idle robot with sufficient estimated energy is assigned, then to completed after delivery. Robots move between idle, moving to pickup, carrying a task, moving to charger, and charging. Each movement advances one cell per tick. Task wait time is assignment minus creation; completion time is completion minus creation.

## Dispatch and energy

Pending tasks sort by descending priority and then age. Candidate robots need routes to pickup and dropoff and sufficient battery for empty travel, loaded travel, a route from delivery to a charger, plus a reserve of at least the critical battery threshold. Among feasible robots, dispatch favors shorter pickup routes. Empty travel consumes 0.4 percentage points per cell, loaded travel consumes 0.7, and charging adds 5 points per tick up to 95. Robots below 25 percent seek an unreserved charger; an active task pauses while the robot charges and resumes its prior pickup or delivery leg afterward.

## Traffic and deterministic behavior

Movement proposals are considered in stable robot ID order. Destination reservations prevent two robots entering the same cell; checking current occupancy prevents swaps and collisions. Robots can wait while blocked; after repeated blocks, the manager recalculates their route. The seeded `mt19937` generator selects task endpoints and priorities reproducibly.

## KPIs

Throughput is completed tasks per 100 observed ticks. Fleet utilization, charging time, and idle time are each their tick counts divided by the sum of those three counters. Distance is accumulated successful cell moves. Waiting and cycle-time distributions use completed tasks with valid timestamps. Traffic heatmap counts trace samples per cell.
