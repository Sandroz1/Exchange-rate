#include "api.h"

#include <libxml/parser.h>
#include <libxml/tree.h>

#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>
#include <memory>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <tuple>

namespace {

constexpr std::string_view kDailyRatesPath = "/scripts/XML_daily.asp";
constexpr std::array<std::string_view, 4> kCurrencyCodes{"USD", "EUR", "CNY", "GBP"};

struct Date {
    int year = 0;
    int month = 0;
    int day = 0;
};

bool operator<(const Date& lhs, const Date& rhs) {
    return std::tie(lhs.year, lhs.month, lhs.day) <
           std::tie(rhs.year, rhs.month, rhs.day);
}

std::string_view trim(std::string_view value) {
    const auto isSpace = [](char ch) {
        return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' ||
               ch == '\v';
    };
    while (!value.empty() && isSpace(value.front())) {
        value.remove_prefix(1);
    }
    while (!value.empty() && isSpace(value.back())) {
        value.remove_suffix(1);
    }
    return value;
}

std::string trimCopy(std::string_view value) {
    value = trim(value);
    return std::string(value);
}

bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || year % 400 == 0;
}

int daysInMonth(int year, int month) {
    static constexpr std::array<int, 12> kDays{
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return kDays[static_cast<std::size_t>(month - 1)];
}

std::optional<Date> makeDate(int year, int month, int day) {
    if (year < 1 || year > 9999 || month < 1 || month > 12 || day < 1 ||
        day > daysInMonth(year, month)) {
        return std::nullopt;
    }
    return Date{year, month, day};
}

bool isDigits(std::string_view value) {
    for (const char ch : value) {
        if (ch < '0' || ch > '9') {
            return false;
        }
    }
    return true;
}

int parseDigits(std::string_view digits) {
    int result = 0;
    for (const char ch : digits) {
        result = result * 10 + (ch - '0');
    }
    return result;
}

// Parses the ISO calendar date YYYY-MM-DD, rejecting impossible dates.
std::optional<Date> parseIsoDate(std::string_view value) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') {
        return std::nullopt;
    }
    const std::string_view year = value.substr(0, 4);
    const std::string_view month = value.substr(5, 2);
    const std::string_view day = value.substr(8, 2);
    if (!isDigits(year) || !isDigits(month) || !isDigits(day)) {
        return std::nullopt;
    }
    return makeDate(parseDigits(year), parseDigits(month), parseDigits(day));
}

// Parses the CBR date format DD.MM.YYYY.
std::optional<Date> parseCbrDate(std::string_view value) {
    if (value.size() != 10 || value[2] != '.' || value[5] != '.') {
        return std::nullopt;
    }
    const std::string_view day = value.substr(0, 2);
    const std::string_view month = value.substr(3, 2);
    const std::string_view year = value.substr(6, 4);
    if (!isDigits(day) || !isDigits(month) || !isDigits(year)) {
        return std::nullopt;
    }
    return makeDate(parseDigits(year), parseDigits(month), parseDigits(day));
}

std::string formatIsoDate(const Date& date) {
    char buffer[11];
    const int written = std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d",
                                      date.year, date.month, date.day);
    if (written != 10) {
        throw std::runtime_error("Failed to format a rate date");
    }
    return std::string(buffer, 10);
}

std::string formatCbrRequestDate(const Date& date) {
    char buffer[11];
    const int written = std::snprintf(buffer, sizeof(buffer), "%02d/%02d/%04d",
                                      date.day, date.month, date.year);
    if (written != 10) {
        throw std::runtime_error("Failed to format a CBR request date");
    }
    return std::string(buffer, 10);
}

Date previousCalendarDay(const Date& date) {
    using namespace std::chrono;
    const sys_days current = sys_days{year{date.year} /
                                      month{static_cast<unsigned>(date.month)} /
                                      day{static_cast<unsigned>(date.day)}};
    const year_month_day previous{current - days{1}};
    return Date{static_cast<int>(previous.year()),
                static_cast<int>(static_cast<unsigned>(previous.month())),
                static_cast<int>(static_cast<unsigned>(previous.day()))};
}

struct XmlDocDeleter {
    void operator()(xmlDoc* document) const noexcept { xmlFreeDoc(document); }
};
using XmlDocPtr = std::unique_ptr<xmlDoc, XmlDocDeleter>;

struct XmlStringDeleter {
    void operator()(xmlChar* value) const noexcept { xmlFree(value); }
};
using XmlStringPtr = std::unique_ptr<xmlChar, XmlStringDeleter>;

XmlDocPtr parseXmlDocument(const std::string& xml) {
    // libxml2 must be initialized once from the main thread before the server
    // starts parsing requests concurrently.
    static std::once_flag initialization;
    std::call_once(initialization, [] { xmlInitParser(); });

    if (xml.empty()) {
        throw std::runtime_error("CBR returned an empty XML document");
    }
    if (xml.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
        throw std::runtime_error("CBR returned an oversized XML document");
    }
    // The declared encoding (windows-1251 for CBR) is honoured by libxml2.
    // XML_PARSE_NONET forbids any network access from the parser.
    xmlDoc* document = xmlReadMemory(
        xml.data(), static_cast<int>(xml.size()), "cbr-response.xml", nullptr,
        XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING);
    if (document == nullptr) {
        throw std::runtime_error("CBR returned malformed XML");
    }
    return XmlDocPtr(document);
}

std::string nodeText(xmlNode* node) {
    XmlStringPtr content(xmlNodeGetContent(node));
    if (!content) {
        return {};
    }
    return std::string(reinterpret_cast<const char*>(content.get()));
}

std::optional<std::string> attributeValue(xmlNode* node, const char* name) {
    XmlStringPtr value(xmlGetProp(node, BAD_CAST name));
    if (!value) {
        return std::nullopt;
    }
    return std::string(reinterpret_cast<const char*>(value.get()));
}

bool hasName(const xmlNode* node, const char* name) {
    return node != nullptr && node->type == XML_ELEMENT_NODE &&
           xmlStrcmp(node->name, BAD_CAST name) == 0;
}

// Parses a positive decimal number whose fractional separator is a comma or a
// dot, independently of the process locale.
double parsePositiveDecimal(std::string_view raw, const char* fieldName) {
    const std::string_view text = trim(raw);
    if (text.empty()) {
        throw std::runtime_error(std::string("CBR XML has an empty ") + fieldName);
    }
    std::string normalized(text);
    for (char& ch : normalized) {
        if (ch == ',') {
            ch = '.';
        }
    }

    double value = 0.0;
    const char* const begin = normalized.data();
    const char* const end = begin + normalized.size();
    const auto result = std::from_chars(begin, end, value);
    if (result.ec != std::errc{} || result.ptr != end || !std::isfinite(value) ||
        value <= 0.0) {
        throw std::runtime_error(std::string("CBR XML has an invalid ") + fieldName);
    }
    return value;
}

int parseNominal(std::string_view raw) {
    const std::string_view text = trim(raw);
    int value = 0;
    if (text.empty()) {
        throw std::runtime_error("CBR XML has an empty Nominal");
    }
    const char* const begin = text.data();
    const char* const end = begin + text.size();
    const auto result = std::from_chars(begin, end, value);
    if (result.ec != std::errc{} || result.ptr != end || value <= 0) {
        throw std::runtime_error("CBR XML has an invalid Nominal");
    }
    return value;
}

std::optional<std::size_t> currencyIndex(std::string_view code) {
    for (std::size_t i = 0; i < kCurrencyCodes.size(); ++i) {
        if (kCurrencyCodes[i] == code) {
            return i;
        }
    }
    return std::nullopt;
}

struct DailyRates {
    Date date;
    // Rates in kCurrencyCodes order, already divided by each own Nominal.
    std::array<double, 4> rates{};
};

DailyRates parseDailyRates(const std::string& xml) {
    XmlDocPtr document = parseXmlDocument(xml);
    xmlNode* root = xmlDocGetRootElement(document.get());
    if (!hasName(root, "ValCurs")) {
        throw std::runtime_error("CBR XML has no ValCurs root element");
    }
    const std::optional<std::string> rawDate = attributeValue(root, "Date");
    if (!rawDate) {
        throw std::runtime_error("CBR XML has no rate date");
    }
    const std::optional<Date> date = parseCbrDate(trim(*rawDate));
    if (!date) {
        throw std::runtime_error("CBR XML has an invalid rate date");
    }

    DailyRates result;
    result.date = *date;
    std::array<bool, 4> found{false, false, false, false};

    for (xmlNode* node = root->children; node != nullptr; node = node->next) {
        if (!hasName(node, "Valute")) {
            continue;
        }
        std::optional<std::string> code;
        std::optional<std::string> nominal;
        std::optional<std::string> value;
        for (xmlNode* child = node->children; child != nullptr; child = child->next) {
            if (child->type != XML_ELEMENT_NODE) {
                continue;
            }
            if (xmlStrcmp(child->name, BAD_CAST "CharCode") == 0) {
                code = trimCopy(nodeText(child));
            } else if (xmlStrcmp(child->name, BAD_CAST "Nominal") == 0) {
                nominal = trimCopy(nodeText(child));
            } else if (xmlStrcmp(child->name, BAD_CAST "Value") == 0) {
                value = trimCopy(nodeText(child));
            }
        }
        if (!code) {
            continue;
        }
        const std::optional<std::size_t> index = currencyIndex(*code);
        if (!index) {
            continue;
        }
        if (found[*index]) {
            throw std::runtime_error("CBR XML contains duplicate data for " + *code);
        }
        if (!nominal || !value) {
            throw std::runtime_error("CBR XML has incomplete data for " + *code);
        }

        const double nominalValue = static_cast<double>(parseNominal(*nominal));
        const double rawValue = parsePositiveDecimal(*value, "Value");
        const double rate = rawValue / nominalValue;
        if (!std::isfinite(rate) || rate <= 0.0) {
            throw std::runtime_error("CBR XML has an invalid rate for " + *code);
        }
        result.rates[*index] = rate;
        found[*index] = true;
    }

    for (std::size_t i = 0; i < found.size(); ++i) {
        if (!found[i]) {
            throw std::runtime_error("CBR XML does not contain " +
                                     std::string(kCurrencyCodes[i]));
        }
    }
    return result;
}

}  // namespace

nlohmann::json getRates() {
    // 1. Latest published rates: https://www.cbr.ru/scripts/XML_daily.asp
    const DailyRates current =
        parseDailyRates(fetchCbrXml(std::string(kDailyRatesPath)));

    // 2. Rates for the calendar day before the rate date from the XML.
    //    The previous response must be strictly older than the current date.
    const Date previousDate = previousCalendarDay(current.date);
    if (previousDate.year < 1) {
        throw std::runtime_error("Cannot determine the previous calendar day for " +
                                 formatIsoDate(current.date));
    }
    const std::string previousPath = std::string(kDailyRatesPath) +
                                     "?date_req=" + formatCbrRequestDate(previousDate);
    const DailyRates previous = parseDailyRates(fetchCbrXml(previousPath));
    if (!(previous.date < current.date)) {
        throw std::runtime_error(
            "CBR previous rates are not older than the current rate date");
    }

    // 3. Per-unit rates and percentage change against the previous rates.
    nlohmann::json currencies = nlohmann::json::array();
    for (std::size_t i = 0; i < kCurrencyCodes.size(); ++i) {
        const double changePercent =
            (current.rates[i] / previous.rates[i] - 1.0) * 100.0;
        if (!std::isfinite(changePercent)) {
            throw std::runtime_error("Failed to calculate rate change for " +
                                     std::string(kCurrencyCodes[i]));
        }
        currencies.push_back(nlohmann::json{
            {"code", std::string(kCurrencyCodes[i])},
            {"rate", current.rates[i]},
            {"change", changePercent},
        });
    }
    return nlohmann::json{
        {"date", formatIsoDate(current.date)},
        {"currencies", currencies},
    };
}
