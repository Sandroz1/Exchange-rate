#include "api.h"

#include <libxml/parser.h>

#include <httplib.h>

#include <array>
#include <cstddef>
#include <exception>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

constexpr char kBindHost[] = "127.0.0.1";
constexpr int kPort = 8080;
constexpr char kJsonContentType[] = "application/json; charset=utf-8";

constexpr std::array<std::string_view, 4> kCurrencies{"USD", "EUR", "CNY", "GBP"};

bool isValidCurrency(std::string_view value) {
    for (const std::string_view currency : kCurrencies) {
        if (currency == value) {
            return true;
        }
    }
    return false;
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

// Accepts only an existing calendar date in the strict YYYY-MM-DD format.
bool isValidIsoDate(std::string_view value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') {
        return false;
    }
    for (std::size_t i = 0; i < value.size(); ++i) {
        if (i == 4 || i == 7) {
            continue;
        }
        if (value[i] < '0' || value[i] > '9') {
            return false;
        }
    }

    const int year = (value[0] - '0') * 1000 + (value[1] - '0') * 100 +
                     (value[2] - '0') * 10 + (value[3] - '0');
    const int month = (value[5] - '0') * 10 + (value[6] - '0');
    const int day = (value[8] - '0') * 10 + (value[9] - '0');
    if (year < 1 || month < 1 || month > 12 || day < 1) {
        return false;
    }

    static constexpr std::array<int, 12> kDaysInMonth{
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int daysInMonth = kDaysInMonth[static_cast<std::size_t>(month - 1)];
    if (month == 2 && isLeapYear(year)) {
        ++daysInMonth;
    }
    return day <= daysInMonth;
}

void sendJson(httplib::Response& response, int status, const nlohmann::json& body) {
    response.status = status;
    response.set_content(body.dump(), kJsonContentType);
}

void sendError(httplib::Response& response, int status, const std::string& message) {
    sendJson(response, status, nlohmann::json{{"error", message}});
}

void handleRates(httplib::Response& response) {
    try {
        sendJson(response, 200, getRates());
    } catch (const std::runtime_error& error) {
        // External data (CBR) errors, as well as invalid data returned by it.
        sendError(response, 502, error.what());
    } catch (const std::exception&) {
        sendError(response, 500, "Internal server error");
    } catch (...) {
        sendError(response, 500, "Internal server error");
    }
}

struct HistoryQuery {
    std::string currency;
    std::string endDate;
};

// All history parameters are validated before getHistory() is called.
bool parseHistoryQuery(const httplib::Request& request, HistoryQuery& query,
                       std::string& error) {
    for (const auto& parameter : request.params) {
        if (parameter.first != "currency" && parameter.first != "endDate") {
            error = "Unknown query parameter: " + parameter.first;
            return false;
        }
    }

    const std::size_t currencyCount = request.get_param_value_count("currency");
    if (currencyCount == 0) {
        error = "Missing required query parameter: currency";
        return false;
    }
    if (currencyCount != 1) {
        error = "Query parameter currency must be provided once";
        return false;
    }

    const std::size_t endDateCount = request.get_param_value_count("endDate");
    if (endDateCount == 0) {
        error = "Missing required query parameter: endDate";
        return false;
    }
    if (endDateCount != 1) {
        error = "Query parameter endDate must be provided once";
        return false;
    }

    const std::string currency = request.get_param_value("currency");
    if (!isValidCurrency(currency)) {
        error = "Unknown currency: expected USD, EUR, CNY or GBP";
        return false;
    }

    const std::string endDate = request.get_param_value("endDate");
    if (!isValidIsoDate(endDate)) {
        error = "Invalid endDate: expected a valid calendar date in YYYY-MM-DD format";
        return false;
    }

    query.currency = currency;
    query.endDate = endDate;
    return true;
}

void handleHistory(const httplib::Request& request, httplib::Response& response) {
    HistoryQuery query;
    std::string error;
    if (!parseHistoryQuery(request, query, error)) {
        sendError(response, 400, error);
        return;
    }

    try {
        sendJson(response, 200, getHistory(query.currency, query.endDate));
    } catch (const std::runtime_error& err) {
        // External data (CBR) errors, as well as invalid data returned by it.
        sendError(response, 502, err.what());
    } catch (const std::exception&) {
        sendError(response, 500, "Internal server error");
    } catch (...) {
        sendError(response, 500, "Internal server error");
    }
}

}  // namespace

int main() {
    // Initialize libxml2 before cpp-httplib starts handling requests on worker threads.
    xmlInitParser();

    httplib::Server server;
    server.set_read_timeout(15, 0);
    server.set_write_timeout(15, 0);

    server.Get("/api/rates", [](const httplib::Request&, httplib::Response& response) {
        handleRates(response);
    });
    server.Get("/api/history", [](const httplib::Request& request, httplib::Response& response) {
        handleHistory(request, response);
    });

    // Keep error responses for unknown paths/methods JSON as well.
    server.set_error_handler([](const httplib::Request&, httplib::Response& response) {
        if (!response.body.empty()) {
            return;
        }
        const int status = response.status >= 400 ? response.status : 500;
        sendError(response, status, status == 404 ? "Not found" : "Request failed");
    });

    std::error_code filesystemError;
    if (std::filesystem::is_regular_file("web/index.html", filesystemError)) {
        if (!server.set_mount_point("/", "./web")) {
            std::cerr << "Failed to serve frontend files from ./web" << std::endl;
            return 1;
        }
        std::cout << "Frontend available at http://" << kBindHost << ':' << kPort
                  << std::endl;
    } else {
        std::cout << "Frontend build not found in ./web; API-only mode." << std::endl;
    }

    std::cout << "Currency Dashboard backend listening on http://" << kBindHost << ':'
              << kPort << std::endl;
    if (!server.listen(kBindHost, kPort)) {
        std::cerr << "Failed to start HTTP server on " << kBindHost << ':' << kPort
                  << std::endl;
        return 1;
    }
    return 0;
}
