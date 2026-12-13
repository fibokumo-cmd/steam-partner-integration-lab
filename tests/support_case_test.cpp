#include "support_case.hpp"
#include <cassert>
int main() {
    support::SupportCase item;
    item.case_id = "CASE-1001";
    item.summary = "Application launch fails after recent update";
    item.app_id = "480";
    item.impact = support::Impact::MultipleUsers;
    auto result = support::triage(item);
    assert(result.state == support::CaseState::NeedsInformation);
    assert(!result.escalation_package_ready && !result.actions.empty());
    item.reproduction_steps_recorded = true;
    item.expected_and_actual_recorded = true;
    item.timestamp_recorded = true;
    item.recent_changes_checked = true;
    result = support::triage(item);
    assert(result.state == support::CaseState::Investigating);
    item.logs_redacted = true;
    result = support::triage(item);
    assert(result.state == support::CaseState::ReadyToEscalate);
    assert(result.escalation_package_ready);
    item.reporter_confirmed_resolution = true;
    result = support::triage(item);
    assert(result.state == support::CaseState::Resolved);
    item.reporter_confirmed_resolution = false;
    item.app_id = "not-an-app-id";
    result = support::triage(item);
    assert(result.state == support::CaseState::NeedsInformation);
    assert(!result.escalation_package_ready);
    return 0;
}
