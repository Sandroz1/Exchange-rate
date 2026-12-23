#include "api.h"

#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>

// ВРЕМЕННАЯ ЗАГЛУШКА (стартовый PR setup/backend).
// Условные тестовые данные по контракту раздела 5 ТЗ, не история курсов ЦБ.
// Будет заменена реализацией getHistory() в ветке feature/backend-history.
namespace {

constexpr int kStubHistoryDays = 90;

struct StubCurrency {
    std::string_view code;
    double lastRate;
};

constexpr std::array<StubCurrency, 4> kStubCurrencies{{
    {"USD", 91.8},
    {"EUR", 99.0},
    {"CNY", 12.75},
    {"GBP", 120.0},
}};

double stubLastRate(std::string_view currency) {
    for (const StubCurrency& item : kStubCurrencies) {
        if (item.code == currency) {
            return item.lastRate;
        }
    }
    return 0.0;
}

int parseInt(std::string_view value) {
    int result = 0;
    for (const char ch : value) {
        result = result * 10 + (ch - '0');
    }
    return result;
}

// The server has already validated endDate, so the stub only decodes it.
std::chrono::sys_days parseIsoDate(const std::string& value) {
    using namespace std::chrono;
    return sys_days{year{parseInt(std::string_view(value).substr(0, 4))} /
                    month{static_cast<unsigned>(parseInt(std::string_view(value).substr(5, 2)))} /
                    day{static_cast<unsigned>(parseInt(std::string_view(value).substr(8, 2)))}};
}

std::string formatIsoDate(std::chrono::sys_days value) {
    const std::chrono::year_month_day date{value};
    char buffer[11];
    std::snprintf(buffer, sizeof(buffer), "%04d-%02u-%02u",
                  static_cast<int>(date.year()),
                  static_cast<unsigned>(date.month()),
                  static_cast<unsigned>(date.day()));
    return std::string(buffer);
}

}  // namespace

nlohmann::json getHistory(const std::string& currency, const std::string& endDate) {
    using namespace std::chrono;

    const sys_days end = parseIsoDate(endDate);
    sys_days start = end - days{kStubHistoryDays - 1};
    const sys_days firstSupportedDay = sys_days{year{1} / January / day{1}};
    if (start < firstSupportedDay) {
        start = firstSupportedDay;
    }

    std::vector<sys_days> businessDays;
    for (sys_days current = start; current <= end; current += days{1}) {
        const weekday weekdayOfDate{current};
        if (weekdayOfDate != Saturday && weekdayOfDate != Sunday) {
            businessDays.push_back(current);
        }
    }

    nlohmann::json history = nlohmann::json::array();
    const double lastRate = stubLastRate(currency);
    for (std::size_t i = 0; i < businessDays.size(); ++i) {
        const double stepsFromEnd = static_cast<double>(businessDays.size() - 1 - i);
        // Stub values are rounded to kopecks to keep the conditional test
        // data readable in JSON.
        const double rate =
            std::round((lastRate - stepsFromEnd * 0.05) * 100.0) / 100.0;
        history.push_back(nlohmann::json{{"date", formatIsoDate(businessDays[i])},
                                         {"rate", rate}});
    }
    return nlohmann::json{{"currency", currency}, {"history", history}};
}
