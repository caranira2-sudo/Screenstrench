
#pragma once

#include <pl/Config.hpp>
#include <nlohmann/json.hpp>

namespace screenstrench {

struct ModConfig {
    int version = 2;
    bool enabled = true;
    double stretchFactor = 1.35;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace screenstrench
