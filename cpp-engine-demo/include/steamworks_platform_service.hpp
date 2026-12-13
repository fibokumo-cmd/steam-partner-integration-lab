#pragma once

#include "platform_service.hpp"
#include "async_operation.hpp"

#include <steam/steam_api.h>

#include <memory>
#include <string>

namespace platform_demo {

// Optional adapter compiled only when PLATFORM_DEMO_ENABLE_STEAMWORKS=ON.
// All Steamworks types remain inside this implementation boundary.
class SteamworksPlatformService final : public IPlatformService {
public:
    SteamworksPlatformService() = default;
    ~SteamworksPlatformService() override;

    PlatformResult initialize() override;
    void run_callbacks() override;
    PlatformResult shutdown() override;
    PlatformState state() const override;
    PlatformUser current_user() const override;
    PlatformResult unlock_achievement(const std::string& achievement_id) override;
    PlatformResult submit_score(const std::string& leaderboard_id, int score) override;

    // These report the latest asynchronous outcomes; an accepted request is not
    // equivalent to a server-confirmed achievement store or score upload.
    PlatformResult last_achievement_store_result() const;
    PlatformResult last_leaderboard_result() const;
    AsyncOperationSnapshot achievement_operation() const;
    AsyncOperationSnapshot leaderboard_operation() const;

private:
    void on_user_stats_stored(UserStatsStored_t* callback);
    void on_leaderboard_found(LeaderboardFindResult_t* callback, bool io_failure);
    void on_leaderboard_score_uploaded(LeaderboardScoreUploaded_t* callback, bool io_failure);

    PlatformState state_{PlatformState::Uninitialized};
    bool owns_steam_initialization_{false};
    std::string pending_leaderboard_id_;
    int pending_score_{-1};
    PlatformResult achievement_store_result_ =
        PlatformResult::fail(PlatformError::NotInitialized, "No achievement store result yet.");
    AsyncOperation achievement_operation_;
    AsyncOperation leaderboard_operation_;
    PlatformResult leaderboard_result_ =
        PlatformResult::fail(PlatformError::NotInitialized, "No leaderboard request yet.");

    CCallResult<SteamworksPlatformService, LeaderboardFindResult_t> leaderboard_find_call_;
    CCallResult<SteamworksPlatformService, LeaderboardScoreUploaded_t> leaderboard_upload_call_;
    std::unique_ptr<CCallback<SteamworksPlatformService, UserStatsStored_t>> user_stats_stored_callback_;
};

} // namespace platform_demo
