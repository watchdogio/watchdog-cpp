# Watchdog for C++

Send a screen view or a custom action to your [Watchdog](https://watchdog.io) site. Each call submits one event and returns the HTTP status. Run the example only after consent and replace the sample values with your public site ID and your own HTTPS endpoint.

## Set up

Build `watchdog.cpp` with C++17, Boost.JSON and libcurl 7.85+. Initialize libcurl once at startup and clean up after all your worker threads exit.

Configure [POST /insights](https://watchdog.io/docs/first-party#wire-contract-for-any-server) on your server. Keep the proxy key there. Use a fixed URL from trusted configuration. A native client typically sends no Origin header. For strict websites use a separate app site with relaxed origins. Never invent an Origin.

## Record an event

```cpp
#include "watchdog.hpp"
#include <curl/curl.h>

int main() {
    if (curl_global_init(CURL_GLOBAL_DEFAULT)) return 1;
    auto status = watchdog::send("https://example.org/insights", "wd_YOUR_SITE_ID",
                                 "SortChanged", "/catalog", {{"sort", "price"}});
    curl_global_cleanup();
    return status == 202 ? 0 : 1;
}
```

Pass valid UTF-8. Invalid events throw std::invalid_argument. Zero means invalid endpoint or transport failure.

Use `pageview` once per visible screen change. An action like `SortChanged` counts separately and does not extend the five-minute online window. Use stable paths without queries, fragments, user IDs or search terms. Keep labels and properties free of personal data. Watchdog stores them in your archive.

## Check delivery

| Result | Meaning |
| --- | --- |
| 202 | Accepted. Look for the path or action in Real-time. |
| 204 | Discarded. Do not retry. |
| 400 or 413 | Check JSON, UTF-8 byte limits and field names. |
| 403 or 404 | Check site, route, server key and origin settings. |
| Other status or network failure | Delivery is unconfirmed. Avoid automatic retries to prevent duplicates. |

The [collection guide](https://watchdog.io/docs/native-apps) covers the wire format. These calls represent the device sending them. A backend sending requests on behalf of visitors must follow the [proxy rules](https://watchdog.io/docs/first-party) to preserve visitor attribution.

## Test locally

```sh
c++ -std=c++17 watchdog.cpp test.cpp -lboost_json -lcurl -o test-client
./test-client
```
