#include "amr/telemetry_exporter.hpp"
#include <algorithm>
#include <iostream>
#include <numeric>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
int main(int argc,char**argv){
 amr::SimulationConfig c;int width=25,height=18;std::string out="output",config_path="config/simulation_config.json";
 try{
  for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--help"){std::cout<<"amr_demo [--robots N] [--ticks N] [--tasks N] [--seed N] [--out DIR] [--config FILE]\n";return 0;}if(i+1>=argc)throw std::invalid_argument("missing value for "+a);std::string v=argv[++i];if(a=="--config")config_path=v;}
  std::ifstream cfg(config_path);if(!cfg)throw std::runtime_error("cannot open configuration: "+config_path);std::ostringstream buffer;buffer<<cfg.rdbuf();const auto json=buffer.str();
  auto number=[&](const std::string& key,double fallback){std::regex rx("\\\""+key+"\\\"\\s*:\\s*(-?[0-9]+(?:\\.[0-9]+)?)");std::smatch match;return std::regex_search(json,match,rx)?std::stod(match[1].str()):fallback;};
  width=static_cast<int>(number("width",width));height=static_cast<int>(number("height",height));c.robots=static_cast<int>(number("robots",c.robots));c.tasks=static_cast<int>(number("tasks",c.tasks));c.ticks=static_cast<int>(number("simulation_ticks",c.ticks));c.seed=static_cast<unsigned>(number("random_seed",c.seed));c.empty_cost=number("empty_movement_percent_per_cell",c.empty_cost);c.loaded_cost=number("loaded_movement_percent_per_cell",c.loaded_cost);c.charge_rate=number("charging_percent_per_tick",c.charge_rate);c.critical_battery=number("critical_battery_percent",c.critical_battery);c.safety_reserve=number("safety_reserve_percent",c.safety_reserve);c.task_generation_frequency=static_cast<int>(number("task_generation_frequency_ticks",c.task_generation_frequency));
  for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--help"){return 0;}if(i+1>=argc)throw std::invalid_argument("missing value for "+a);std::string v=argv[++i];if(a=="--robots")c.robots=std::stoi(v);else if(a=="--ticks")c.ticks=std::stoi(v);else if(a=="--tasks")c.tasks=std::stoi(v);else if(a=="--seed")c.seed=static_cast<unsigned>(std::stoul(v));else if(a=="--out")out=v;else if(a=="--config"){}else throw std::invalid_argument("unknown option "+a);}
  amr::FleetManager fleet(c,amr::WarehouseMap(width,height));fleet.run(c.ticks);amr::TelemetryExporter::export_all(fleet,out);
  int complete=0,pending=0;double battery=0;std::size_t distance=0;int idle=0,working=0;for(auto&t:fleet.tasks())complete+=t.status==amr::TaskStatus::Completed,pending+=t.status!=amr::TaskStatus::Completed;for(auto&r:fleet.robots()){battery+=r.battery;distance+=r.cells_traveled;idle+=r.idle_ticks;working+=r.working_ticks;}
  int charging=0;for(const auto&r:fleet.robots())charging+=r.charging_ticks;
  std::cout<<"AMR fleet simulation complete\nRobots: "<<fleet.robots().size()<<"\nTasks generated: "<<fleet.tasks().size()<<"\nTasks completed: "<<complete<<"\nPending tasks: "<<pending<<"\nAverage battery: "<<(fleet.robots().empty()?0:battery/fleet.robots().size())<<"%\nTotal distance: "<<distance<<" cells\nFleet utilization: "<<(idle+working+charging?100.0*working/(idle+working+charging):0)<<"%\nSimulation ticks: "<<fleet.tick()<<"\nTelemetry: "<<out<<"\n";return 0;
 }catch(const std::exception&e){std::cerr<<"error: "<<e.what()<<"\n";return 2;}}
