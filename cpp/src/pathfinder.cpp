#include "amr/pathfinder.hpp"
#include <algorithm>
#include <limits>
#include <queue>
namespace amr {
std::optional<std::vector<Position>> Pathfinder::find_path(const WarehouseMap& map,Position start,Position goal){
 if(!map.is_walkable(start)||!map.is_walkable(goal))return std::nullopt;
 if(start==goal)return std::vector<Position>{};
 struct Node{int f,g;Position p;}; struct Greater{bool operator()(const Node&a,const Node&b)const{return a.f>b.f||(a.f==b.f&&(a.p.y>b.p.y||(a.p.y==b.p.y&&a.p.x>b.p.x)));}};
 const int w=map.width(),h=map.height(),n=w*h;auto idx=[w](Position p){return p.y*w+p.x;};
 std::vector<int> cost(static_cast<std::size_t>(n),std::numeric_limits<int>::max()),parent(static_cast<std::size_t>(n),-1);
 std::priority_queue<Node,std::vector<Node>,Greater> open;cost[static_cast<std::size_t>(idx(start))]=0;open.push({start.manhattan(goal),0,start});
 while(!open.empty()){auto cur=open.top();open.pop();if(cur.g!=cost[static_cast<std::size_t>(idx(cur.p))])continue;if(cur.p==goal)break;
  for(auto next:map.get_neighbors(cur.p)){int ng=cur.g+1,ni=idx(next);if(ng<cost[static_cast<std::size_t>(ni)]){cost[static_cast<std::size_t>(ni)]=ng;parent[static_cast<std::size_t>(ni)]=idx(cur.p);open.push({ng+next.manhattan(goal),ng,next});}}
 }
 if(cost[static_cast<std::size_t>(idx(goal))]==std::numeric_limits<int>::max())return std::nullopt;
 std::vector<Position> path;for(int cur=idx(goal);cur!=idx(start);cur=parent[static_cast<std::size_t>(cur)])path.push_back({cur%w,cur/w});std::reverse(path.begin(),path.end());return path;
}
}
