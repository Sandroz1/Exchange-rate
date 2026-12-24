#include "api.h"

#include <httplib.h>

#include <ctime>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

// The host is intentionally fixed: callers may only choose the path and query.
constexpr char kCbrHost[] = "www.cbr.ru";
constexpr int kCbrPort = 443;

// Every network operation has a finite timeout so that a hanging CBR request
// cannot keep an /api/... request alive forever.
constexpr time_t kConnectTimeoutSeconds = 5;
constexpr time_t kReadTimeoutSeconds = 15;
constexpr time_t kWriteTimeoutSeconds = 15;

void validateRequestTarget(std::string_view pathAndQuery) {
    if (pathAndQuery.empty() || pathAndQuery.front() != '/' ||
        pathAndQuery.find_first_of("\r\n") != std::string_view::npos) {
        throw std::runtime_error(
            "CBR request target must be an absolute path beginning with '/'");
    }
}

}  // namespace

std::string fetchCbrXml(const std::string& pathAndQuery) {
    validateRequestTarget(pathAndQuery);

    httplib::SSLClient client(kCbrHost, kCbrPort);
    client.set_connection_timeout(kConnectTimeoutSeconds, 0);
    client.set_read_timeout(kReadTimeoutSeconds, 0);
    client.set_write_timeout(kWriteTimeoutSeconds, 0);
    // Never disable TLS verification; the certificate chain and host name are
    // both checked. On Windows cpp-httplib also uses the system certificate
    // store, on Linux/macOS it relies on OpenSSL's default trust paths.
    client.enable_server_certificate_verification(true);
    client.enable_server_hostname_verification(true);
    client.set_follow_location(false);
    client.set_default_headers({
        {"User-Agent", "CurrencyDashboard/1.0"},
        {"Accept", "application/xml, text/xml, */*"},
    });

    const httplib::Result result = client.Get(pathAndQuery);
    if (!result) {
        throw std::runtime_error("Failed to request CBR: " +
                                 httplib::to_string(result.error()));
    }

    const httplib::Response& response = *result;
    if (response.status != 200) {
        throw std::runtime_error("CBR responded with HTTP status " +
                                 std::to_string(response.status));
    }
    if (response.body.empty()) {
        throw std::runtime_error("CBR returned an empty response");
    }
    return response.body;
}
