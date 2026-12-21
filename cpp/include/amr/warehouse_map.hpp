#pragma once
#include "amr/types.hpp"
#include <vector>
namespace amr {
class WarehouseMap {
public:
 explicit WarehouseMap(int width=25,int height=18);
 int width() const{return width_;} int height() const{return height_;}
 bool in_bounds(Position p) const; bool is_walkable(Position p) const;
 CellType at(Position p) const; void set(Position p,CellType t);
 std::vector<Position> get_neighbors(Position p) const;
 const std::vector<Position>& get_charging_stations() const{return chargers_;}
 const std::vector<Position>& pickups() const{return pickups_;} const std::vector<Position>& dropoffs() const{return dropoffs_;}
 std::string to_ascii() const;
private: int width_,height_; std::vector<CellType> cells_; std::vector<Position> chargers_,pickups_,dropoffs_;
};
}
