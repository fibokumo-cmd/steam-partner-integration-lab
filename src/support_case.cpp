#include "support_case.hpp"
#include <algorithm>
#include <cctype>
namespace support {
namespace {
bool valid_app_id(const std::string& value) {
    return !value.empty() && std::all_of(value.begin(), value.end(),
        [](unsigned char c) { return std::isdigit(c) != 0; });
}
}
TriageResult triage(const SupportCase& item) {
    TriageResult result;
    if (item.reporter_confirmed_resolution) {
        result.state = CaseState::Resolved;
        result.actions.emplace_back("Record the confirmed outcome and close the case.");
        return result;
    }
    if (item.summary.empty()) result.actions.emplace_back("Capture a concise symptom summary.");
    if (!valid_app_id(item.app_id)) result.actions.emplace_back("Confirm the affected application identifier.");
    if (item.impact == Impact::Unknown) result.actions.emplace_back("Determine whether impact is isolated, multi-user, or service-wide.");
    if (!item.reproduction_steps_recorded) result.actions.emplace_back("Collect minimal, repeatable reproduction steps.");
    if (!item.expected_and_actual_recorded) result.actions.emplace_back("Record expected behavior and actual behavior.");
    if (!item.timestamp_recorded) result.actions.emplace_back("Record the first observed timestamp and timezone.");
    if (!item.recent_changes_checked) result.actions.emplace_back("Check recent releases, configuration changes, and environment changes.");
    const bool complete = !item.summary.empty() && valid_app_id(item.app_id) &&
        item.impact != Impact::Unknown && item.reproduction_steps_recorded &&
        item.expected_and_actual_recorded && item.timestamp_recorded && item.recent_changes_checked;
    if (!complete) { result.state = CaseState::NeedsInformation; return result; }
    if (!item.logs_redacted) {
        result.state = CaseState::Investigating;
        result.actions.emplace_back("Review relevant logs and redact personal data, credentials, and tokens before sharing.");
        return result;
    }
    result.escalation_package_ready = true;
    result.state = CaseState::ReadyToEscalate;
    result.actions.emplace_back("Prepare the evidence package and escalate through the authorized partner support channel if platform-side investigation is needed.");
    result.actions.emplace_back("Keep the root cause marked unconfirmed until supported by evidence.");
    return result;
}
const char* to_string(CaseState state) {
    switch (state) {
        case CaseState::NeedsInformation: return "Needs information";
        case CaseState::Investigating: return "Investigating";
        case CaseState::ReadyToEscalate: return "Ready to escalate";
        case CaseState::Resolved: return "Resolved";
    }
    return "Unknown";
}
const char* to_string(Impact impact) {
    switch (impact) {
        case Impact::SingleUser: return "Single user";
        case Impact::MultipleUsers: return "Multiple users";
        case Impact::AllUsers: return "All users";
        case Impact::Unknown: return "Unknown";
    }
    return "Unknown";
}
} // namespace support
