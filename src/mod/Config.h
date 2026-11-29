#pragma once

#include <pl/Config.hpp>
#include <nlohmann/json.hpp>
#include <string>

namespace clange_me {

struct ModConfig {
    int version = 1;
    bool enabled = true;
    double stretchFactor = 1.35;
};

nlohmann::json makeDefaultConfigJson();
nlohmann::json makeConfigSchemaJson();

} // namespace clange_me
