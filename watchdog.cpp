#include "watchdog.hpp"
#include <curl/curl.h>
#include <cstring>
#include <stdexcept>

namespace watchdog {
std::string payload(const std::string& site, const std::string& name,
                    const std::string& path, const boost::json::object& props) {
    if (site.empty() || name.find_first_not_of(' ') == std::string::npos || name.size() > 80 ||
        path.empty() || path.front() != '/' || path.size() > 1024 ||
        path.find_first_of("?#") != std::string::npos || boost::json::serialize(props).size() > 2048)
        throw std::invalid_argument("Invalid event");
    unsigned char previous = 0;
    for (unsigned char c : name + path) {
        if (c < 32 || c == 127 || (previous == 194 && c >= 128 && c <= 159))
            throw std::invalid_argument("Control character");
        previous = c;
    }
    boost::json::object event{{"name", name}, {"path", path}, {"props", props}};
    boost::json::object batch{{"site", site}, {"events", boost::json::array{event}}};
    auto body = boost::json::serialize(batch);
    if (body.size() > 32768) throw std::invalid_argument("Batch too large");
    return body;
}

static size_t discard(char *ptr, size_t size, size_t n, void *context) {
    (void)ptr;
    (void)context;
    return size * n;
}

static long post(const char *endpoint, const char *body) {
    if (!endpoint || strncmp(endpoint, "https://", 8) != 0 || strpbrk(endpoint, "?#@"))
        return 0;
    CURL *http = curl_easy_init();
    if (!http) return 0;
    struct curl_slist *headers = curl_slist_append(nullptr, "Content-Type: text/plain;charset=UTF-8");
    long status = 0;
    if (headers &&
        curl_easy_setopt(http, CURLOPT_URL, endpoint) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_PROTOCOLS_STR, "https") == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_FOLLOWLOCATION, 0L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_NOSIGNAL, 1L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_TIMEOUT, 10L) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_HTTPHEADER, headers) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_USERAGENT, "WatchdogCpp/1") == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_POSTFIELDS, body) == CURLE_OK &&
        curl_easy_setopt(http, CURLOPT_WRITEFUNCTION, discard) == CURLE_OK &&
        curl_easy_perform(http) == CURLE_OK) {
        curl_easy_getinfo(http, CURLINFO_RESPONSE_CODE, &status);
    }
    curl_easy_cleanup(http);
    curl_slist_free_all(headers);
    return status;
}

long send(const std::string& endpoint, const std::string& site, const std::string& name,
          const std::string& path, const boost::json::object& props) {
    if (endpoint.find('\0') != std::string::npos) return 0;
    return post(endpoint.c_str(), payload(site, name, path, props).c_str());
}
}
