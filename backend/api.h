#pragma once
#include <string>
#include <nlohmann/json.hpp>

nlohmann::json getRates();
nlohmann::json getHistory(const std::string& currency,
                          const std::string& endDate);
std::string fetchCbrXml(const std::string& pathAndQuery);
