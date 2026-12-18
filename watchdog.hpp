#pragma once
#include <boost/json.hpp>
#include <string>

namespace watchdog {
std::string payload(const std::string& site, const std::string& name,
                    const std::string& path, const boost::json::object& props = {});
long send(const std::string& endpoint, const std::string& site, const std::string& name,
          const std::string& path, const boost::json::object& props = {});
}
