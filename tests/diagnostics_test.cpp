#include "diagnostics.hpp"
#include <cassert>
#include <sstream>
int main() {
    {
        std::istringstream input("# sample\nclient_running=true\napp_id=480\nuser_context=same\nlicense_present=yes\napp_available=1\n");
        const auto result = support::load_config(input);
        assert(result.ok);
        assert(result.config.client_running);
        assert(result.config.app_id == "480");
        assert(support::all_checks_passed(support::evaluate(result.config)));
    }
    {
        std::istringstream input("client_running=perhaps\napp_id=abc\nuser_context=unknown\nlicense_present=true\napp_available=false\n");
        const auto result = support::load_config(input);
        assert(!result.ok && !result.errors.empty());
    }
    {
        std::istringstream input("client_running=true\napp_id=480\nuser_context=same\nlicense_present=true\napp_available=true\napp_available=false\n");
        const auto result = support::load_config(input);
        assert(!result.ok);
    }
    {
        support::Config config;
        config.app_id = "480";
        config.same_user_context = true;
        config.license_present = true;
        config.app_available = true;
        const auto findings = support::evaluate(config);
        assert(findings.size() == 1);
        assert(!support::all_checks_passed(findings));
    }
    return 0;
}
