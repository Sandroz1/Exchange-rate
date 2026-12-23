#include "api.h"

// ВРЕМЕННАЯ ЗАГЛУШКА (стартовый PR setup/backend).
// Условные тестовые данные по контракту раздела 5 ТЗ, не курсы ЦБ.
// Будет заменена реальной реализацией getRates() в ветке feature/backend-rates.
nlohmann::json getRates() {
    return nlohmann::json{
        {"date", "2025-12-23"},
        {"currencies",
         nlohmann::json::array({
             nlohmann::json{{"code", "USD"}, {"rate", 91.8}, {"change", 2}},
             nlohmann::json{{"code", "EUR"}, {"rate", 99.0}, {"change", -1}},
             nlohmann::json{{"code", "CNY"}, {"rate", 12.75}, {"change", 2}},
             nlohmann::json{{"code", "GBP"}, {"rate", 120.0}, {"change", 0}},
         })},
    };
}
