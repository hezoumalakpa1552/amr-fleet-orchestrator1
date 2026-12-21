#include "amr/telemetry_exporter.hpp"
#include <gtest/gtest.h>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
TEST(Integration, CompleteRunAndExport){amr::SimulationConfig c;c.robots=4;c.tasks=12;c.ticks=220;c.seed=7;amr::FleetManager f(c);f.run(c.ticks);ASSERT_TRUE(std::any_of(f.tasks().begin(),f.tasks().end(),[](const auto&t){return t.status==amr::TaskStatus::Completed;}));auto dir=std::filesystem::temp_directory_path()/"amr_fleet_test_output";amr::TelemetryExporter::export_all(f,dir);for(auto name:{"warehouse_map.json","simulation_trace.csv","tasks_log.csv","robot_summary.csv"})ASSERT_TRUE(std::filesystem::exists(dir/name));std::ifstream trace(dir/"simulation_trace.csv");std::string line;std::getline(trace,line);EXPECT_EQ(line,"tick,robot_id,x,y,battery,status,task_id");EXPECT_TRUE(std::getline(trace,line));std::filesystem::remove_all(dir);}
