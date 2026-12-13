#include <iostream>
#include <string>
#include <utility>
#include <vector>

struct Checks {
    bool client_running = false;
    std::string app_id;
    bool same_user_context = false;
    bool license_present = false;
    bool app_available = false;
};

bool parse_yes_no(const std::string& value, bool& result) {
    if (value == "yes" || value == "true" || value == "1") {
        result = true;
        return true;
    }
    if (value == "no" || value == "false" || value == "0") {
        result = false;
        return true;
    }
    return false;
}

void print_usage(const char* executable) {
    std::cout << "Usage: " << executable << " [options]\n"
              << "  --client-running yes|no\n"
              << "  --appid <id>\n"
              << "  --user-context same|different\n"
              << "  --license yes|no\n"
              << "  --app-available yes|no\n"
              << "  --help\n";
}

int main(int argc, char* argv[]) {
    Checks checks;
    bool app_id_supplied = false;

    for (int i = 1; i < argc; ++i) {
        const std::string key = argv[i];
        if (key == "--help") {
            print_usage(argv[0]);
            return 0;
        }
        if (i + 1 >= argc) {
            std::cerr << "Missing value for " << key << "\n";
            print_usage(argv[0]);
            return 2;
        }

        const std::string value = argv[++i];
        bool parsed = false;

        if (key == "--client-running") {
            parsed = parse_yes_no(value, checks.client_running);
        } else if (key == "--appid") {
            checks.app_id = value;
            app_id_supplied = !value.empty();
            parsed = app_id_supplied;
        } else if (key == "--user-context") {
            if (value == "same") {
                checks.same_user_context = true;
                parsed = true;
            } else if (value == "different") {
                checks.same_user_context = false;
                parsed = true;
            }
        } else if (key == "--license") {
            parsed = parse_yes_no(value, checks.license_present);
        } else if (key == "--app-available") {
            parsed = parse_yes_no(value, checks.app_available);
        } else {
            std::cerr << "Unknown option: " << key << "\n";
            print_usage(argv[0]);
            return 2;
        }

        if (!parsed) {
            std::cerr << "Invalid value for " << key << ": " << value << "\n";
            print_usage(argv[0]);
            return 2;
        }
    }

    const std::vector<std::pair<std::string, bool>> results = {
        {"Steam client is running", checks.client_running},
        {"An App ID was supplied", app_id_supplied},
        {"Game and client share the expected user context", checks.same_user_context},
        {"A valid application license is reported", checks.license_present},
        {"Application availability is confirmed", checks.app_available}
    };

    std::cout << "Steam Partner Support Diagnostic (simulation)\n"
              << "App ID: " << (app_id_supplied ? checks.app_id : "not supplied") << "\n\n";

    bool all_passed = true;
    for (const auto& item : results) {
        std::cout << (item.second ? "[PASS] " : "[CHECK] ") << item.first << "\n";
        all_passed = all_passed && item.second;
    }

    std::cout << "\n";
    if (all_passed) {
        std::cout << "All simulated preconditions passed. If the issue persists, "
                     "collect a redacted reproduction and escalate with timestamps, "
                     "application context, and relevant logs.\n";
    } else {
        std::cout << "One or more simulated preconditions need investigation. "
                     "Resolve the checks above, then reproduce the issue.\n";
    }

    std::cout << "\nNote: this program does not inspect Steam or contact Valve services.\n";
    return all_passed ? 0 : 1;
}
