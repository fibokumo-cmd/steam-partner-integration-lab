#pragma once

#include <iosfwd>
#include <string>
#include <vector>

namespace support {

struct Config {
    bool client_running = false;
    std::string app_id;
    bool same_user_context = false;
    bool license_present = false;
    bool app_available = false;
};

struct ConfigResult {
    bool ok = false;
    Config config;
    std::vector<std::string> errors;
};

enum class Level { Info, Warning, Error };

class Logger {
public:
    explicit Logger(std::ostream& output);
    void write(Level level, const std::string& message);

private:
    std::ostream& output_;
};

ConfigResult load_config(std::istream& input);
std::vector<std::string> evaluate(const Config& config);
bool all_checks_passed(const std::vector<std::string>& findings);

} // namespace support
