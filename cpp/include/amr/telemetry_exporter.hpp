#pragma once
#include "amr/fleet_manager.hpp"
#include <filesystem>
namespace amr { class TelemetryExporter { public: static void export_all(const FleetManager&,const std::filesystem::path&); }; }
