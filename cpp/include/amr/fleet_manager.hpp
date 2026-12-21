#pragma once
#include "amr/pathfinder.hpp"
#include <random>
#include <string>
namespace amr {
struct SimulationConfig { int robots{6}; int tasks{30}; int ticks{300}; unsigned seed{42}; double empty_cost{0.4}; double loaded_cost{0.7}; double charge_rate{5.0}; double critical_battery{25.0}; double safety_reserve{15.0}; int task_generation_frequency{0}; };
class FleetManager {
public:
 explicit FleetManager(SimulationConfig config={},WarehouseMap map=WarehouseMap());
 void step(); void run(int max_ticks);
 const std::vector<Robot>& robots()const{return robots_;} const std::vector<Task>& tasks()const{return tasks_;} const WarehouseMap& map()const{return map_;} int tick()const{return tick_;}
private:
 void dispatch(); void generate_task(); void plan_charging(Robot&); void trace();
 SimulationConfig config_; WarehouseMap map_; std::vector<Robot> robots_; std::vector<Task> tasks_; int tick_{}; std::mt19937 rng_;
 std::vector<std::vector<Position>> trace_positions_; std::vector<std::vector<double>> trace_batteries_; std::vector<std::vector<RobotStatus>> trace_statuses_; std::vector<std::vector<int>> trace_task_ids_;
 friend class TelemetryExporter;
};
}
