#include "api.h"

#include <libxml/parser.h>
#include <libxml/tree.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <iomanip>
#include <locale>
#include <limits>
#include <map>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

namespace
{
    struct XmlDocumentDeleter
    {
        void operator()(xmlDoc* document) const
        {
            if (document != nullptr)
            {
                xmlFreeDoc(document);
            }
        }
    };

    using XmlDocument = std::unique_ptr<xmlDoc, XmlDocumentDeleter>;

    std::string getNodeText(xmlNode* node)
    {
        if (node == nullptr)
        {
            throw std::runtime_error("Invalid CBR XML: missing element");
        }

        xmlChar* content = xmlNodeGetContent(node);

        if (content == nullptr)
        {
            throw std::runtime_error("Invalid CBR XML: empty element");
        }

        std::string result(reinterpret_cast<const char*>(content));
        xmlFree(content);

        return result;
    }

    std::string getAttribute(xmlNode* node, const char* name)
    {
        xmlChar* value = xmlGetProp(node, BAD_CAST name);

        if (value == nullptr)
        {
            throw std::runtime_error("Invalid CBR XML: missing attribute");
        }

        std::string result(reinterpret_cast<const char*>(value));
        xmlFree(value);

        return result;
    }

    std::chrono::sys_days parseIsoDate(const std::string& value)
    {
        if (value.size() != 10 || value[4] != '-' || value[7] != '-')
        {
            throw std::runtime_error("endDate must have YYYY-MM-DD format");
        }

        for (std::size_t i = 0; i < value.size(); ++i)
        {
            if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9'))
                throw std::runtime_error("Invalid date");
        }

        int year = 0;
        unsigned int month = 0;
        unsigned int day = 0;

        try
        {
            year = std::stoi(value.substr(0, 4));
            month = static_cast<unsigned int>(std::stoi(value.substr(5, 2)));
            day = static_cast<unsigned int>(std::stoi(value.substr(8, 2)));
        }
        catch (...)
        {
            throw std::runtime_error("endDate is not a valid date");
        }

        const std::chrono::year_month_day date{
            std::chrono::year{year},
            std::chrono::month{month},
            std::chrono::day{day}
        };

        if (year < 1 || !date.ok())
        {
            throw std::runtime_error("endDate is not a valid date");
        }

        return std::chrono::sys_days{date};
    }

    std::string formatCbrDate(std::chrono::sys_days date)
    {
        const std::chrono::year_month_day value{date};

        std::ostringstream result;
        result << std::setfill('0')
               << std::setw(2) << static_cast<unsigned int>(value.day()) << '/'
               << std::setw(2) << static_cast<unsigned int>(value.month()) << '/'
               << std::setw(4) << static_cast<int>(value.year());

        return result.str();
    }

    std::string formatIsoDate(const std::string& value)
    {
        if (value.size() != 10 || value[2] != '.' || value[5] != '.')
        {
            throw std::runtime_error("Invalid date in CBR XML");
        }

        const std::string day = value.substr(0, 2);
        const std::string month = value.substr(3, 2);
        const std::string year = value.substr(6, 4);

        const std::string isoDate = year + "-" + month + "-" + day;
        parseIsoDate(isoDate);

        if (isoDate.substr(8, 2) + "." + isoDate.substr(5, 2) + "." +
            isoDate.substr(0, 4) != value)
        {
            throw std::runtime_error("Invalid date in CBR XML");
        }

        return isoDate;
    }

    std::string trim(std::string value)
    {
        const std::string whitespace = " \t\n\r\f\v";
        const std::size_t first = value.find_first_not_of(whitespace);

        if (first == std::string::npos)
        {
            return {};
        }

        const std::size_t last = value.find_last_not_of(whitespace);
        return value.substr(first, last - first + 1);
    }

    double parsePositiveNumber(std::string value)
    {
        value = trim(value);
        std::replace(value.begin(), value.end(), ',', '.');

        std::istringstream input(value);
        input.imbue(std::locale::classic());

        double result = 0.0;
        input >> result;

        if (!input || !input.eof() || !std::isfinite(result) || result <= 0.0)
        {
            throw std::runtime_error("Invalid numeric value in CBR XML");
        }

        return result;
    }

    int parseNominal(const std::string& value)
    {
        std::istringstream input(trim(value));
        input.imbue(std::locale::classic());

        int nominal = 0;
        input >> nominal;

        if (!input || !input.eof() || nominal <= 0)
        {
            throw std::runtime_error("Invalid nominal in CBR XML");
        }

        return nominal;
    }

    std::string getCurrencyId(const std::string& currency)
    {
        if (currency == "USD")
        {
            return "R01235";
        }

        if (currency == "EUR")
        {
            return "R01239";
        }

        if (currency == "CNY")
        {
            return "R01375";
        }

        if (currency == "GBP")
        {
            return "R01035";
        }

        throw std::runtime_error("Unsupported currency");
    }
}

nlohmann::json getHistory(const std::string& currency, const std::string& endDate)
{
    const std::string currencyId = getCurrencyId(currency);
    const std::chrono::sys_days end = parseIsoDate(endDate);
    const auto start = std::max(end - std::chrono::days{89},
        std::chrono::sys_days{std::chrono::year{1}/1/1});

    const std::string path =
        "/scripts/XML_dynamic.asp?date_req1=" + formatCbrDate(start) +
        "&date_req2=" + formatCbrDate(end) +
        "&VAL_NM_RQ=" + currencyId;

    const std::string xml = fetchCbrXml(path);

    if (xml.empty())
    {
        throw std::runtime_error("CBR returned an empty history response");
    }
    if (xml.size() > static_cast<std::size_t>(std::numeric_limits<int>::max()))
    {
        throw std::runtime_error("CBR returned an oversized history response");
    }

    XmlDocument document(
        xmlReadMemory(
            xml.data(),
            static_cast<int>(xml.size()),
            "cbr-history.xml",
            nullptr,
            XML_PARSE_NONET | XML_PARSE_NOBLANKS | XML_PARSE_NOERROR | XML_PARSE_NOWARNING
        )
    );

    if (!document)
    {
        throw std::runtime_error("Failed to parse CBR history XML");
    }

    xmlNode* root = xmlDocGetRootElement(document.get());

    if (root == nullptr || xmlStrcmp(root->name, BAD_CAST "ValCurs") != 0)
    {
        throw std::runtime_error("Unexpected CBR history XML structure");
    }

    std::map<std::string, double> records;

    for (xmlNode* node = root->children; node != nullptr; node = node->next)
    {
        if (node->type != XML_ELEMENT_NODE ||
            xmlStrcmp(node->name, BAD_CAST "Record") != 0)
        {
            continue;
        }

        const std::string date = formatIsoDate(getAttribute(node, "Date"));

        const auto recordDate = parseIsoDate(date);

        if (recordDate < start || recordDate > end)
        {
            continue;
        }

        xmlNode* nominalNode = nullptr;
        xmlNode* valueNode = nullptr;

        for (xmlNode* child = node->children; child != nullptr; child = child->next)
        {
            if (child->type != XML_ELEMENT_NODE)
            {
                continue;
            }

            if (xmlStrcmp(child->name, BAD_CAST "Nominal") == 0)
            {
                nominalNode = child;
            }
            else if (xmlStrcmp(child->name, BAD_CAST "Value") == 0)
            {
                valueNode = child;
            }
        }

        const int nominal = parseNominal(getNodeText(nominalNode));
        const double value = parsePositiveNumber(getNodeText(valueNode));
        const double rate = value / static_cast<double>(nominal);

        if (!std::isfinite(rate) || rate <= 0.0)
        {
            throw std::runtime_error("Invalid normalized rate in CBR XML");
        }

        if (!records.emplace(date, rate).second)
        {
            throw std::runtime_error("Duplicate date in CBR history XML");
        }
    }

    if (records.empty())
    {
        throw std::runtime_error("CBR returned no history records");
    }
    if (records.rbegin()->first != endDate)
    {
        throw std::runtime_error("CBR history does not contain the requested end date");
    }

    nlohmann::json history = nlohmann::json::array();

    for (const auto& [date, rate] : records)
    {
        history.push_back({
            {"date", date},
            {"rate", rate}
        });
    }

    return {
        {"currency", currency},
        {"history", history}
    };
}
