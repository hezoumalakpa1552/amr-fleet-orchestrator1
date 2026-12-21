#include "amr/fleet_manager.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>
#include <stdexcept>
namespace amr {
FleetManager::FleetManager(SimulationConfig c,WarehouseMap m):config_(c),map_(std::move(m)),rng_(c.seed){
 if(c.robots<1||c.tasks<0||c.ticks<0)throw std::invalid_argument("robots must be positive and tasks/ticks nonnegative");
 std::vector<Position> starts={{1,1},{map_.width()-2,1},{1,map_.height()-2},{map_.width()-2,map_.height()-2},{map_.width()/2,1},{map_.width()/2,map_.height()-2},{1,map_.height()/2},{map_.width()-2,map_.height()/2}};
 std::set<std::pair<int,int>> used;for(auto p:starts)if(map_.is_walkable(p)&&used.emplace(p.x,p.y).second){}
 for(int y=1;y<map_.height()-1;++y)for(int x=1;x<map_.width()-1;++x)if(map_.is_walkable({x,y})&&used.emplace(x,y).second)starts.push_back({x,y});
 if(static_cast<std::size_t>(c.robots)>starts.size())throw std::invalid_argument("robot count exceeds the warehouse's unique start cells");
 for(int i=0;i<c.robots;++i){Robot r;r.id=i;r.position=starts[static_cast<std::size_t>(i)];robots_.push_back(std::move(r));}
}
void FleetManager::generate_task(){
 if(static_cast<int>(tasks_.size())>=config_.tasks)return;
 std::uniform_int_distribution<std::size_t> pu(0,map_.pickups().size()-1),dr(0,map_.dropoffs().size()-1),pr(1,5);
 Task task;task.id=static_cast<int>(tasks_.size());task.pickup=map_.pickups()[pu(rng_)];task.dropoff=map_.dropoffs()[dr(rng_)];task.priority=pr(rng_)==1?2:1;task.created_tick=tick_;tasks_.push_back(std::move(task));
}
void FleetManager::plan_charging(Robot& r){
 std::set<std::pair<int,int>> reserved;for(const auto& other:robots_)if(other.id!=r.id&&other.status==RobotStatus::Charging)reserved.emplace(other.position.x,other.position.y);else if(other.id!=r.id&&other.status==RobotStatus::MovingToCharger&&!other.path.empty())reserved.emplace(other.path.back().x,other.path.back().y);
 std::optional<std::vector<Position>> best;for(auto station:map_.get_charging_stations()){if(reserved.contains({station.x,station.y}))continue;auto p=Pathfinder::find_path(map_,r.position,station);if(p&&(!best||p->size()<best->size()))best=p;}
 if(best){r.path=*best;r.status=r.path.empty()?RobotStatus::Charging:RobotStatus::MovingToCharger;}else{r.status=RobotStatus::Idle;r.path.clear();}
}
void FleetManager::dispatch(){
 std::vector<std::size_t> pending;for(std::size_t i=0;i<tasks_.size();++i)if(tasks_[i].status==TaskStatus::Pending)pending.push_back(i);
 std::stable_sort(pending.begin(),pending.end(),[&](auto a,auto b){if(tasks_[a].priority!=tasks_[b].priority)return tasks_[a].priority>tasks_[b].priority;return tasks_[a].created_tick<tasks_[b].created_tick;});
 for(auto ti:pending){auto& t=tasks_[ti];Robot* chosen=nullptr;std::optional<std::vector<Position>> chosen_path;double best=1e9;
  for(auto& r:robots_)if(r.status==RobotStatus::Idle&&r.current_task_id<0){auto p=Pathfinder::find_path(map_,r.position,t.pickup),q=Pathfinder::find_path(map_,t.pickup,t.dropoff);if(!p||!q)continue;
   std::size_t tocharger=map_.width()+map_.height();for(auto station:map_.get_charging_stations())if(auto z=Pathfinder::find_path(map_,t.dropoff,station))tocharger=std::min(tocharger,z->size());
   double energy=p->size()*config_.empty_cost+q->size()*config_.loaded_cost+tocharger*config_.empty_cost+std::max(config_.safety_reserve,config_.critical_battery);
   if(r.battery<energy)continue;
   double score=static_cast<double>(p->size())+0.2*static_cast<double>(q->size())+(100.0-r.battery)*0.01;
   if(score<best){best=score;chosen=&r;chosen_path=*p;}}
  if(chosen){chosen->status=chosen_path->empty()?RobotStatus::CarryingTask:RobotStatus::MovingToPickup;chosen->current_task_id=t.id;chosen->path=*chosen_path;t.status=TaskStatus::InProgress;t.assignment_tick=tick_;}
 }
}
void FleetManager::trace(){std::vector<Position> ps;std::vector<double> bs;std::vector<RobotStatus> ss;std::vector<int> ids;for(const auto&r:robots_){ps.push_back(r.position);bs.push_back(r.battery);ss.push_back(r.status);ids.push_back(r.current_task_id);}trace_positions_.push_back(std::move(ps));trace_batteries_.push_back(std::move(bs));trace_statuses_.push_back(std::move(ss));trace_task_ids_.push_back(std::move(ids));}
void FleetManager::step(){
 if(config_.task_generation_frequency>0&&tick_%config_.task_generation_frequency==0)generate_task();
 else if(config_.task_generation_frequency<=0&&tasks_.size()<static_cast<std::size_t>(config_.tasks)&&tick_%std::max(1,config_.ticks/std::max(1,config_.tasks))==0)generate_task();
 dispatch();
 for(auto& r:robots_){
  if(r.current_task_id>=0&&(r.status==RobotStatus::MovingToPickup||r.status==RobotStatus::CarryingTask)&&r.battery<config_.critical_battery){r.resume_status=r.status;plan_charging(r);}
  else if(r.status==RobotStatus::Idle&&r.battery<config_.critical_battery)plan_charging(r);
 }
 std::vector<Position> proposed;proposed.reserve(robots_.size());for(const auto&r:robots_)proposed.push_back(r.path.empty()?r.position:r.path.front());
 std::set<std::pair<int,int>> destinations;
 for(std::size_t i=0;i<robots_.size();++i){auto&r=robots_[i];if(r.status==RobotStatus::Charging){if(r.battery>=95.0){r.path.clear();if(r.current_task_id>=0){const auto& t=tasks_[static_cast<std::size_t>(r.current_task_id)];Position goal=r.resume_status==RobotStatus::MovingToPickup?t.pickup:t.dropoff;if(auto route=Pathfinder::find_path(map_,r.position,goal)){r.path=*route;r.status=r.resume_status;}else r.status=RobotStatus::Idle;}else r.status=RobotStatus::Idle;}else{r.battery=std::min(95.0,r.battery+config_.charge_rate);++r.charging_ticks;}continue;}
  if(r.path.empty())continue;
  auto next=proposed[i];bool conflict=destinations.contains({next.x,next.y});
  for(std::size_t j=0;j<robots_.size();++j)if(i!=j){if(next==robots_[j].position)conflict=true;if(proposed[j]==r.position&&next==robots_[j].position)conflict=true;}
  if(conflict){
   ++r.blocked_ticks;
   if(r.blocked_ticks>=3){
    WarehouseMap open_map=map_;
    for(const auto& other:robots_)if(other.id!=r.id&&other.position!=r.position)open_map.set(other.position,CellType::Obstacle);
    std::optional<Position> goal;
    if(r.current_task_id>=0){const auto& task=tasks_[static_cast<std::size_t>(r.current_task_id)];if(r.status==RobotStatus::MovingToPickup)goal=task.pickup;else if(r.status==RobotStatus::CarryingTask)goal=task.dropoff;}
    if(r.status==RobotStatus::MovingToCharger){std::size_t best=std::numeric_limits<std::size_t>::max();for(auto station:map_.get_charging_stations())if(auto route=Pathfinder::find_path(open_map,r.position,station);route&&route->size()<best){best=route->size();goal=station;}}
    if(goal)if(auto route=Pathfinder::find_path(open_map,r.position,*goal))r.path=*route;
    r.blocked_ticks=0;
   }
   continue;
  }
  destinations.emplace(next.x,next.y);r.position=next;r.path.erase(r.path.begin());++r.cells_traveled;r.battery=std::max(0.0,r.battery-(r.status==RobotStatus::CarryingTask?config_.loaded_cost:config_.empty_cost));++r.working_ticks;r.blocked_ticks=0;
 }
 for(auto&r:robots_){if(r.status==RobotStatus::MovingToPickup&&r.path.empty()){auto& t=tasks_[static_cast<std::size_t>(r.current_task_id)];r.status=RobotStatus::CarryingTask;if(auto p=Pathfinder::find_path(map_,r.position,t.dropoff))r.path=*p;}
  else if(r.status==RobotStatus::CarryingTask&&r.path.empty()&&r.current_task_id>=0){auto&t=tasks_[static_cast<std::size_t>(r.current_task_id)];t.status=TaskStatus::Completed;t.completion_tick=tick_+1;++r.tasks_completed;r.current_task_id=-1;r.status=RobotStatus::Idle;}
  else if(r.status==RobotStatus::MovingToCharger&&r.path.empty())r.status=RobotStatus::Charging;
  if(r.status==RobotStatus::Idle)++r.idle_ticks;
 }
 ++tick_;trace();
}
void FleetManager::run(int max_ticks){for(int i=0;i<max_ticks;++i)step();}
}
