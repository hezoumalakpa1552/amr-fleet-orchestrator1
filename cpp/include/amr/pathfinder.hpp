#pragma once
#include "amr/warehouse_map.hpp"
#include <optional>
namespace amr { class Pathfinder { public: static std::optional<std::vector<Position>> find_path(const WarehouseMap&,Position start,Position goal); }; }
