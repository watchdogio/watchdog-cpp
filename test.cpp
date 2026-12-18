#include "watchdog.hpp"
#include <cassert>
#include <stdexcept>

int main() {
    auto body = watchdog::payload("wd_demo", "Buy", "/shop", {{"size", "S"}});
    auto data = boost::json::parse(body).as_object();
    assert(data.at("site") == "wd_demo");
    assert(data.at("events").as_array().at(0).as_object().at("name") == "Buy");
    assert(!watchdog::send("http://example.org", "wd_demo", "Buy", "/"));
    try {
        watchdog::payload("wd_demo", "Buy", "/?private");
        return 1;
    } catch (const std::invalid_argument&) {}
}
