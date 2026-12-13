#include "achievement_confirmation.hpp"

#include <cassert>
#include <iostream>

using platform_demo::AchievementConfirmation;
using platform_demo::AsyncOperationSnapshot;
using platform_demo::AsyncOperationStatus;

int main() {
    AchievementConfirmation confirmation;

    assert(confirmation.can_request());
    assert(!confirmation.is_pending());
    assert(!confirmation.is_unlocked());

    // An accepted request stays pending and blocks duplicate submissions.
    AsyncOperationSnapshot pending{
        AsyncOperationStatus::Pending, "SIGNAL_COLLECTOR", "Waiting for backend."
    };
    assert(confirmation.request_accepted(pending));
    assert(confirmation.is_pending());
    assert(!confirmation.can_request());
    assert(!confirmation.observe(pending));
    assert(!confirmation.is_unlocked());

    // A backend failure clears the in-flight guard but never unlocks locally.
    AsyncOperationSnapshot failed{
        AsyncOperationStatus::Failed, "SIGNAL_COLLECTOR", "Backend rejected the store."
    };
    assert(!confirmation.observe(failed));
    assert(!confirmation.is_pending());
    assert(!confirmation.is_unlocked());
    assert(confirmation.can_request());

    // Retry the same achievement. A later confirmed success unlocks once.
    assert(confirmation.request_accepted(pending));
    AsyncOperationSnapshot succeeded{
        AsyncOperationStatus::Succeeded, "SIGNAL_COLLECTOR", "Store confirmed."
    };
    assert(confirmation.observe(succeeded));
    assert(!confirmation.is_pending());
    assert(confirmation.is_unlocked());
    assert(!confirmation.can_request());
    assert(!confirmation.observe(succeeded));

    // Confirmed state is terminal; later failures cannot revoke it.
    assert(!confirmation.observe(failed));
    assert(confirmation.is_unlocked());

    // A cancelled request is also retryable, but not a confirmation.
    AchievementConfirmation cancelled_confirmation;
    assert(cancelled_confirmation.request_accepted(pending));
    AsyncOperationSnapshot cancelled{
        AsyncOperationStatus::Cancelled, "SIGNAL_COLLECTOR", "Session shutting down."
    };
    assert(!cancelled_confirmation.observe(cancelled));
    assert(cancelled_confirmation.can_request());
    assert(!cancelled_confirmation.is_unlocked());

    // Synchronous mock success follows the same observation path.
    AchievementConfirmation synchronous_confirmation;
    assert(synchronous_confirmation.request_accepted(succeeded));
    assert(synchronous_confirmation.is_pending());
    assert(synchronous_confirmation.observe(succeeded));
    assert(synchronous_confirmation.is_unlocked());

    std::cout << "All achievement confirmation lifecycle tests passed.\n";
    return 0;
}
