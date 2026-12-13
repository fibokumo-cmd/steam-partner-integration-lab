#pragma once

#include <string>
#include <vector>

namespace support {
enum class Impact { SingleUser, MultipleUsers, AllUsers, Unknown };
enum class CaseState { NeedsInformation, Investigating, ReadyToEscalate, Resolved };
struct SupportCase {
    std::string case_id;
    std::string app_id;
    std::string summary;
    Impact impact = Impact::Unknown;
    bool reproduction_steps_recorded = false;
    bool expected_and_actual_recorded = false;
    bool timestamp_recorded = false;
    bool recent_changes_checked = false;
    bool logs_redacted = false;
    bool reporter_confirmed_resolution = false;
    bool root_cause_confirmed = false;
};
struct TriageResult {
    CaseState state = CaseState::NeedsInformation;
    std::vector<std::string> actions;
    bool escalation_package_ready = false;
};
TriageResult triage(const SupportCase& support_case);
const char* to_string(CaseState state);
const char* to_string(Impact impact);
} // namespace support
