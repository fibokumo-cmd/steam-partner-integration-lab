#include "diagnostics.hpp"
#include <fstream>
#include <iostream>
#include <string>
namespace {
void print_usage(const char* executable) {
    std::cout << "Usage: " << executable << " --config <path>\n"
              << "       " << executable << " --help\n";
}
}
int main(int argc, char* argv[]) {
    if (argc == 2 && std::string(argv[1]) == "--help") { print_usage(argv[0]); return 0; }
    if (argc != 3 || std::string(argv[1]) != "--config") { print_usage(argv[0]); return 2; }
    std::ifstream input(argv[2]);
    support::Logger logger(std::cout);
    if (!input) { logger.write(support::Level::Error, "Unable to open configuration file."); return 2; }
    const support::ConfigResult loaded = support::load_config(input);
    if (!loaded.ok) {
        for (const auto& error : loaded.errors) logger.write(support::Level::Error, error);
        return 2;
    }
    logger.write(support::Level::Info, "Diagnostic simulation started.");
    logger.write(support::Level::Info, "Illustrative App ID: " + loaded.config.app_id);
    const auto findings = support::evaluate(loaded.config);
    if (support::all_checks_passed(findings)) {
        logger.write(support::Level::Info, "All simulated preconditions passed.");
        logger.write(support::Level::Info, "If the issue persists, collect a redacted reproduction and relevant logs.");
        return 0;
    }
    for (const auto& finding : findings) logger.write(support::Level::Warning, finding);
    logger.write(support::Level::Warning, "Investigate the listed conditions, then reproduce the issue.");
    logger.write(support::Level::Info, "Simulation complete; no live Steam or Valve services were queried.");
    return 1;
}
