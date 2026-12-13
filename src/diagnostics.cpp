#include "diagnostics.hpp"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>
#include <set>
#include <sstream>
#include <unordered_map>

namespace support {
namespace {

std::string trim(const std::string& value) {
    const auto first = std::find_if_not(value.begin(), value.end(),
        [](unsigned char c) { return std::isspace(c) != 0; });
    if (first == value.end()) return {};
    const auto last = std::find_if_not(value.rbegin(), value.rend(),
        [](unsigned char c) { return std::isspace(c) != 0; }).base();
    return std::string(first, last);
}

bool parse_bool(const std::string& value, bool& result) {
    if (value == "true" || value == "yes" || value == "1") {
        result = true;
        return true;
    }
    if (value == "false" || value == "no" || value == "0") {
        result = false;
        return true;
    }
    return false;
}

bool valid_app_id(const std::string& value) {
    return !value.empty() &&
        std::all_of(value.begin(), value.end(),
            [](unsigned char c) { return std::isdigit(c) != 0; });
}

} // namespace

Logger::Logger(std::ostream& output) : output_(output) {}

void Logger::write(Level level, const std::string& message) {
    const char* label = "INFO";
    if (level == Level::Warning) label = "WARN";
    if (level == Level::Error) label = "ERROR";
    output_ << "[" << label << "] " << message << '\n';
}

ConfigResult load_config(std::istream& input) {
    ConfigResult result;
    std::unordered_map<std::string, std::string> values;
    std::string line;
    std::size_t line_number = 0;
    const std::set<std::string> allowed = {
        "client_running", "app_id", "user_context",
        "license_present", "app_available"
    };

    while (std::getline(input, line)) {
        ++line_number;
        line = trim(line);
        if (line.empty() || line[0] == '#' || line[0] == ';') continue;

        const auto separator = line.find('=');
        if (separator == std::string::npos) {
            result.errors.push_back("Line " + std::to_string(line_number) +
                                    ": expected key=value.");
            continue;
        }

        const std::string key = trim(line.substr(0, separator));
        const std::string value = trim(line.substr(separator + 1));
        if (allowed.count(key) == 0) {
            result.errors.push_back("Line " + std::to_string(line_number) +
                                    ": unknown key '" + key + "'.");
            continue;
        }
        if (value.empty()) {
            result.errors.push_back("Line " + std::to_string(line_number) +
                                    ": value for '" + key + "' is empty.");
            continue;
        }
        if (values.count(key) != 0) {
            result.errors.push_back("Line " + std::to_string(line_number) +
                                    ": duplicate key '" + key + "'.");
            continue;
        }
        values.emplace(key, value);
    }

    const std::vector<std::string> required = {
        "client_running", "app_id", "user_context",
        "license_present", "app_available"
    };
    for (const auto& key : required) {
        if (values.count(key) == 0) {
            result.errors.push_back("Missing required key '" + key + "'.");
        }
    }

    if (!result.errors.empty()) return result;

    if (!parse_bool(values["client_running"], result.config.client_running))
        result.errors.push_back("client_running must be true/false, yes/no, or 1/0.");

    result.config.app_id = values["app_id"];
    if (!valid_app_id(result.config.app_id))
        result.errors.push_back("app_id must contain digits only.");

    if (values["user_context"] == "same") {
        result.config.same_user_context = true;
    } else if (values["user_context"] == "different") {
        result.config.same_user_context = false;
    } else {
        result.errors.push_back("user_context must be 'same' or 'different'.");
    }

    if (!parse_bool(values["license_present"], result.config.license_present))
        result.errors.push_back("license_present must be true/false, yes/no, or 1/0.");

    if (!parse_bool(values["app_available"], result.config.app_available))
        result.errors.push_back("app_available must be true/false, yes/no, or 1/0.");

    result.ok = result.errors.empty();
    return result;
}

std::vector<std::string> evaluate(const Config& config) {
    std::vector<std::string> findings;
    if (!config.client_running) findings.emplace_back("Steam client is not reported as running.");
    if (config.app_id.empty()) findings.emplace_back("No application ID was supplied.");
    if (!config.same_user_context) findings.emplace_back("Game/client user context differs.");
    if (!config.license_present) findings.emplace_back("Application license is not reported as present.");
    if (!config.app_available) findings.emplace_back("Application availability is not confirmed.");
    return findings;
}

bool all_checks_passed(const std::vector<std::string>& findings) {
    return findings.empty();
}

} // namespace support
