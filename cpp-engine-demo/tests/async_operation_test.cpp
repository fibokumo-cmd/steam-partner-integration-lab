#include "async_operation.hpp"

#include <cassert>
#include <iostream>

using platform_demo::AsyncOperation;
using platform_demo::AsyncOperationStatus;

int main() {
    AsyncOperation operation;
    assert(operation.snapshot().status == AsyncOperationStatus::Idle);

    // Invalid and duplicate starts must not replace an active request.
    assert(!operation.begin(""));
    assert(operation.begin("leaderboard:daily", "Lookup pending."));
    assert(operation.snapshot().status == AsyncOperationStatus::Pending);
    assert(operation.snapshot().operation_id == "leaderboard:daily");
    assert(!operation.begin("leaderboard:weekly"));
    assert(!operation.reset());

    // Callback success transitions exactly once.
    assert(operation.complete(true, "Upload confirmed."));
    assert(operation.snapshot().status == AsyncOperationStatus::Succeeded);
    assert(operation.snapshot().message == "Upload confirmed.");
    assert(!operation.complete(false, "Late failure callback."));
    assert(!operation.cancel());
    assert(operation.reset());
    assert(operation.snapshot().status == AsyncOperationStatus::Idle);

    // Callback failure is a terminal state and can be reset for a retry.
    assert(operation.begin("achievement:WELCOME"));
    assert(operation.complete(false, "Server rejected the store."));
    assert(operation.snapshot().status == AsyncOperationStatus::Failed);
    assert(operation.snapshot().operation_id == "achievement:WELCOME");
    assert(operation.reset());

    // Retry the same achievement after a confirmed failure. A new attempt
    // starts cleanly and can succeed without inheriting the previous error.
    assert(operation.begin("achievement:WELCOME", "Retry pending."));
    assert(operation.snapshot().status == AsyncOperationStatus::Pending);
    assert(operation.snapshot().message == "Retry pending.");
    assert(operation.complete(true, "Retry confirmed."));
    assert(operation.snapshot().status == AsyncOperationStatus::Succeeded);
    assert(operation.snapshot().message == "Retry confirmed.");
    assert(operation.reset());

    // Shutdown can cancel pending work; late callbacks cannot revive it.
    assert(operation.begin("leaderboard:weekly"));
    assert(operation.cancel("Adapter is shutting down."));
    assert(operation.snapshot().status == AsyncOperationStatus::Cancelled);
    assert(!operation.complete(true, "Late success."));
    assert(operation.reset());

    // A completed operation can be reused.
    assert(operation.begin("achievement:FINISH"));
    assert(operation.complete(true, "Stored."));
    assert(operation.snapshot().status == AsyncOperationStatus::Succeeded);

    std::cout << "All async operation state tests passed.\n";
    return 0;
}
