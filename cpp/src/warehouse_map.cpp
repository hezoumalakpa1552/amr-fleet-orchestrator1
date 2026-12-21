#include "amr/warehouse_map.hpp"
#include <stdexcept>
namespace amr {
WarehouseMap::WarehouseMap(int w,int h):width_(w),height_(h),cells_(static_cast<std::size_t>(w*h),CellType::Empty){
 if(w<8||h<8) throw std::invalid_argument("warehouse dimensions must be at least 8 by 8");
 // Long rack banks leave cross aisles at x=6, 12, 18 and 22.
 for(int y=2;y<h-2;++y) for(int x=3;x<w-2;++x) if(x!=6&&x!=12&&x!=18&&x!=22&&y%5!=0) set({x,y},CellType::Obstacle);
 chargers_={{1,1},{w-2,1},{1,h-2},{w-2,h-2}};
 for(auto p:chargers_)set(p,CellType::ChargingStation);
 pickups_={{1,h/2},{2,h/2},{w/2,1},{w/2,2}}; for(auto p:pickups_)set(p,CellType::PickupZone);
 dropoffs_={{w-2,h/2},{w-3,h/2},{w/2,h-2},{w/2,h-3}}; for(auto p:dropoffs_)set(p,CellType::DropoffZone);
}
bool WarehouseMap::in_bounds(Position p)const{return p.x>=0&&p.y>=0&&p.x<width_&&p.y<height_;}
CellType WarehouseMap::at(Position p)const{if(!in_bounds(p))throw std::out_of_range("position outside warehouse");return cells_[static_cast<std::size_t>(p.y*width_+p.x)];}
bool WarehouseMap::is_walkable(Position p)const{return in_bounds(p)&&at(p)!=CellType::Obstacle;}
void WarehouseMap::set(Position p,CellType t){if(!in_bounds(p))throw std::out_of_range("position outside warehouse");cells_[static_cast<std::size_t>(p.y*width_+p.x)]=t;}
std::vector<Position> WarehouseMap::get_neighbors(Position p)const{std::vector<Position> out;for(auto d:std::vector<Position>{{1,0},{-1,0},{0,1},{0,-1}}){Position n{p.x+d.x,p.y+d.y};if(is_walkable(n))out.push_back(n);}return out;}
std::string WarehouseMap::to_ascii()const{std::string s;for(int y=0;y<height_;++y){for(int x=0;x<width_;++x){switch(at({x,y})){case CellType::Obstacle:s+='#';break;case CellType::ChargingStation:s+='C';break;case CellType::PickupZone:s+='P';break;case CellType::DropoffZone:s+='D';break;case CellType::Empty:s+='.';break;}}s+='\n';}return s;}
}
