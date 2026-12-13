#pragma once

#include <string>
#include <utility>

namespace platform_demo {

enum class AsyncOperationStatus {
    Idle,
    Pending,
    Succeeded,
    Failed,
    Cancelled
};

struct AsyncOperationSnapshot {
    AsyncOperationStatus status{AsyncOperationStatus::Idle};
    std::string operation_id;
    std::string message;
};

// Small SDK-independent state tracker for callback-driven operations.
// A terminal operation must be reset before it can be reused.
class AsyncOperation {
public:
    bool begin(std::string operation_id, std::string message = "Operation pending.") {
        if (status_ == AsyncOperationStatus::Pending || operation_id.empty()) {
            return false;
        }
        operation_id_ = std::move(operation_id);
        message_ = std::move(message);
        status_ = AsyncOperationStatus::Pending;
        return true;
    }

    bool complete(bool success, std::string message) {
        if (status_ != AsyncOperationStatus::Pending) {
            return false;
        }
        status_ = success ? AsyncOperationStatus::Succeeded : AsyncOperationStatus::Failed;
        message_ = std::move(message);
        return true;
    }

    bool cancel(std::string message = "Operation cancelled.") {
        if (status_ != AsyncOperationStatus::Pending) {
            return false;
        }
        status_ = AsyncOperationStatus::Cancelled;
        message_ = std::move(message);
        return true;
    }

    bool reset() {
        if (status_ == AsyncOperationStatus::Pending) {
            return false;
        }
        status_ = AsyncOperationStatus::Idle;
        operation_id_.clear();
        message_.clear();
        return true;
    }

    AsyncOperationSnapshot snapshot() const {
        return {status_, operation_id_, message_};
    }

private:
    AsyncOperationStatus status_{AsyncOperationStatus::Idle};
    std::string operation_id_;
    std::string message_;
};

} // namespace platform_demo
