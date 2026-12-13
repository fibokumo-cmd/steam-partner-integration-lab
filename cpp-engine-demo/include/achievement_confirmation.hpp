#pragma once

#include "async_operation.hpp"

namespace platform_demo {

// SDK- and engine-independent state used by the Godot wrapper to decide when
// an achievement is truly confirmed and when a failed request may be retried.
class AchievementConfirmation {
public:
    bool can_request() const {
        return !unlocked_ && !pending_;
    }

    // Call only after the backend accepted the request. Synchronous mock
    // completion is routed through observe() on the next process frame too.
    bool request_accepted(const AsyncOperationSnapshot& operation) {
        if (!can_request()) {
            return false;
        }
        if (operation.status == AsyncOperationStatus::Pending ||
            operation.status == AsyncOperationStatus::Succeeded) {
            pending_ = true;
            return true;
        }
        return false;
    }

    // Returns true exactly once, and only for a confirmed success.
    bool observe(const AsyncOperationSnapshot& operation) {
        if (!pending_) {
            return false;
        }
        if (operation.status == AsyncOperationStatus::Succeeded) {
            pending_ = false;
            unlocked_ = true;
            return true;
        }
        if (operation.status == AsyncOperationStatus::Failed ||
            operation.status == AsyncOperationStatus::Cancelled) {
            pending_ = false;
        }
        return false;
    }

    bool is_pending() const { return pending_; }
    bool is_unlocked() const { return unlocked_; }

private:
    bool pending_{false};
    bool unlocked_{false};
};

} // namespace platform_demo
