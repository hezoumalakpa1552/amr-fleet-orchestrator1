#pragma once
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace amr {
struct Position { int x{}; int y{}; friend bool operator==(const Position&, const Position&) = default; int manhattan(const Position& o) const { return std::abs(x-o.x)+std::abs(y-o.y); } };
enum class RobotStatus { Idle, MovingToPickup, CarryingTask, MovingToCharger, Charging };
enum class TaskStatus { Pending, InProgress, Completed };
enum class CellType { Empty, Obstacle, ChargingStation, PickupZone, DropoffZone };
inline std::string to_string(RobotStatus s) { switch(s) { case RobotStatus::Idle:return "idle"; case RobotStatus::MovingToPickup:return "moving_to_pickup"; case RobotStatus::CarryingTask:return "carrying_task"; case RobotStatus::MovingToCharger:return "moving_to_charger"; case RobotStatus::Charging:return "charging"; } return "unknown"; }
inline std::string to_string(TaskStatus s) { switch(s) { case TaskStatus::Pending:return "pending"; case TaskStatus::InProgress:return "in_progress"; case TaskStatus::Completed:return "completed"; } return "unknown"; }
inline std::string to_string(CellType s) { switch(s) { case CellType::Empty:return "empty"; case CellType::Obstacle:return "obstacle"; case CellType::ChargingStation:return "charging_station"; case CellType::PickupZone:return "pickup_zone"; case CellType::DropoffZone:return "dropoff_zone"; } return "unknown"; }
struct Robot { int id{}; Position position{}; double battery{100.0}; RobotStatus status{RobotStatus::Idle}; RobotStatus resume_status{RobotStatus::Idle}; int current_task_id{-1}; std::vector<Position> path; std::size_t cells_traveled{}; int tasks_completed{}; int idle_ticks{}; int working_ticks{}; int charging_ticks{}; int blocked_ticks{}; };
struct Task { int id{}; Position pickup{}; Position dropoff{}; int priority{1}; int created_tick{}; std::optional<int> assignment_tick; std::optional<int> completion_tick; TaskStatus status{TaskStatus::Pending}; };
}
