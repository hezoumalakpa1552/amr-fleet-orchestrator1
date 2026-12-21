#include "amr/telemetry_exporter.hpp"
#include <fstream>
#include <iomanip>
#include <stdexcept>
namespace amr {
void TelemetryExporter::export_all(const FleetManager& f,const std::filesystem::path& dir){
 std::filesystem::create_directories(dir);
 auto mapfile=std::ofstream(dir/"warehouse_map.json");if(!mapfile)throw std::runtime_error("cannot write warehouse_map.json");
 mapfile<<"{\n  \"width\": "<<f.map_.width()<<",\n  \"height\": "<<f.map_.height()<<",\n  \"grid\": [\n";
 for(int y=0;y<f.map_.height();++y){mapfile<<"    [";for(int x=0;x<f.map_.width();++x){if(x)mapfile<<", ";mapfile<<'"'<<to_string(f.map_.at({x,y}))<<'"';}mapfile<<"]"<<(y+1<f.map_.height()?",":"")<<"\n";}mapfile<<"  ],\n  \"charging_stations\": [";
 auto write_positions=[&](const std::vector<Position>& ps){for(std::size_t i=0;i<ps.size();++i){if(i)mapfile<<", ";mapfile<<"{\"x\":"<<ps[i].x<<",\"y\":"<<ps[i].y<<"}";}};
 write_positions(f.map_.get_charging_stations());mapfile<<"],\n  \"pickup_zones\": [";write_positions(f.map_.pickups());mapfile<<"],\n  \"dropoff_zones\": [";write_positions(f.map_.dropoffs());mapfile<<"]\n}\n";
 auto trace=std::ofstream(dir/"simulation_trace.csv");trace<<"tick,robot_id,x,y,battery,status,task_id\n"<<std::fixed<<std::setprecision(2);
 for(std::size_t t=0;t<f.trace_positions_.size();++t)for(std::size_t r=0;r<f.robots_.size();++r)trace<<t+1<<','<<f.robots_[r].id<<','<<f.trace_positions_[t][r].x<<','<<f.trace_positions_[t][r].y<<','<<f.trace_batteries_[t][r]<<','<<to_string(f.trace_statuses_[t][r])<<','<<(f.trace_task_ids_[t][r]<0?"":std::to_string(f.trace_task_ids_[t][r]))<<'\n';
 auto tasks=std::ofstream(dir/"tasks_log.csv");tasks<<"task_id,priority,pickup_x,pickup_y,dropoff_x,dropoff_y,created_tick,assigned_tick,completed_tick,wait_time,completion_time,status\n";
 for(const auto&t:f.tasks_){tasks<<t.id<<','<<t.priority<<','<<t.pickup.x<<','<<t.pickup.y<<','<<t.dropoff.x<<','<<t.dropoff.y<<','<<t.created_tick<<',';if(t.assignment_tick)tasks<<*t.assignment_tick;tasks<<',';if(t.completion_tick)tasks<<*t.completion_tick;tasks<<',';if(t.assignment_tick)tasks<<*t.assignment_tick-t.created_tick;tasks<<',';if(t.completion_tick)tasks<<*t.completion_tick-t.created_tick;tasks<<','<<to_string(t.status)<<'\n';}
 auto summary=std::ofstream(dir/"robot_summary.csv");summary<<"robot_id,tasks_completed,cells_traveled,ticks_idle,ticks_working,ticks_charging,final_battery\n"<<std::fixed<<std::setprecision(2);
 for(const auto&r:f.robots_)summary<<r.id<<','<<r.tasks_completed<<','<<r.cells_traveled<<','<<r.idle_ticks<<','<<r.working_ticks<<','<<r.charging_ticks<<','<<r.battery<<'\n';
}
}
