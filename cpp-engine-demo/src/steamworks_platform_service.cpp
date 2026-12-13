#include "steamworks_platform_service.hpp"
#include <utility>

namespace platform_demo {
SteamworksPlatformService::~SteamworksPlatformService() {
    if (owns_steam_initialization_) shutdown();
}
PlatformResult SteamworksPlatformService::initialize() {
    if (state_ == PlatformState::Ready) return PlatformResult::ok("Steamworks is already initialized.");
    if (state_ != PlatformState::Uninitialized) return PlatformResult::fail(PlatformError::BackendRejected, "Invalid Steamworks lifecycle transition.");
    state_ = PlatformState::Initializing;
    if (!SteamAPI_Init()) {
        state_ = PlatformState::Failed;
        return PlatformResult::fail(PlatformError::BackendRejected, "SteamAPI_Init failed. Check Steam client, App ID, and account access.");
    }
    owns_steam_initialization_ = true;
    user_stats_stored_callback_ = std::make_unique<CCallback<SteamworksPlatformService, UserStatsStored_t>>(this, &SteamworksPlatformService::on_user_stats_stored);
    state_ = PlatformState::Ready;
    return PlatformResult::ok("Steamworks initialized.");
}
void SteamworksPlatformService::run_callbacks() {
    if (state_ == PlatformState::Ready) SteamAPI_RunCallbacks();
}
PlatformResult SteamworksPlatformService::shutdown() {
    if (!owns_steam_initialization_) {
        state_ = PlatformState::Uninitialized;
        return PlatformResult::ok("Steamworks was not initialized by this adapter.");
    }
    state_ = PlatformState::ShuttingDown;
    leaderboard_find_call_.Cancel();
    leaderboard_upload_call_.Cancel();
    user_stats_stored_callback_.reset();
    achievement_operation_.cancel("Steamworks adapter is shutting down.");
    leaderboard_operation_.cancel("Steamworks adapter is shutting down.");
    pending_leaderboard_id_.clear();
    pending_score_ = -1;
    SteamAPI_Shutdown();
    owns_steam_initialization_ = false;
    state_ = PlatformState::Uninitialized;
    return PlatformResult::ok("Steamworks shut down.");
}
PlatformState SteamworksPlatformService::state() const { return state_; }
PlatformUser SteamworksPlatformService::current_user() const {
    if (state_ != PlatformState::Ready || SteamUser() == nullptr || SteamFriends() == nullptr) return {"", false};
    const CSteamID id = SteamUser()->GetSteamID();
    if (!id.IsValid()) return {"", false};
    const char* persona = SteamFriends()->GetPersonaName();
    return {persona != nullptr ? persona : "", true};
}
PlatformResult SteamworksPlatformService::unlock_achievement(const std::string& id) {
    if (state_ != PlatformState::Ready) return PlatformResult::fail(PlatformError::NotInitialized, "Steamworks is not initialized.");
    if (id.empty()) return PlatformResult::fail(PlatformError::InvalidArgument, "Achievement API name cannot be empty.");
    ISteamUserStats* stats = SteamUserStats();
    if (stats == nullptr) return PlatformResult::fail(PlatformError::BackendRejected, "ISteamUserStats is unavailable.");
    if (achievement_operation_.snapshot().status == AsyncOperationStatus::Pending)
        return PlatformResult::fail(PlatformError::BackendRejected, "An achievement store request is already pending.");
    if (achievement_operation_.snapshot().status != AsyncOperationStatus::Idle) achievement_operation_.reset();
    if (!stats->SetAchievement(id.c_str()))
        return PlatformResult::fail(PlatformError::BackendRejected, "SetAchievement rejected the API name or application configuration.");
    if (!achievement_operation_.begin(id, "Waiting for Steam user-stats store confirmation."))
        return PlatformResult::fail(PlatformError::BackendRejected, "Could not begin achievement operation.");
    if (!stats->StoreStats()) {
        achievement_operation_.complete(false, "Steam did not accept the StoreStats request.");
        achievement_store_result_ = PlatformResult::fail(PlatformError::BackendRejected, "StoreStats did not accept the request; no persistence is confirmed.");
        return achievement_store_result_;
    }
    achievement_store_result_ = PlatformResult::ok("StoreStats request accepted; awaiting UserStatsStored_t confirmation.");
    return achievement_store_result_;
}
AsyncOperationSnapshot SteamworksPlatformService::achievement_operation() const { return achievement_operation_.snapshot(); }
PlatformResult SteamworksPlatformService::submit_score(const std::string& id, int score) {
    if (state_ != PlatformState::Ready) return PlatformResult::fail(PlatformError::NotInitialized, "Steamworks is not initialized.");
    if (id.empty() || score < 0) return PlatformResult::fail(PlatformError::InvalidArgument, "Leaderboard name and non-negative score are required.");
    if (!pending_leaderboard_id_.empty()) return PlatformResult::fail(PlatformError::BackendRejected, "A leaderboard request is already in progress.");
    ISteamUserStats* stats = SteamUserStats();
    if (stats == nullptr) return PlatformResult::fail(PlatformError::BackendRejected, "ISteamUserStats is unavailable.");
    if (leaderboard_operation_.snapshot().status != AsyncOperationStatus::Pending) leaderboard_operation_.reset();
    if (!leaderboard_operation_.begin(id, "Leaderboard lookup pending.")) return PlatformResult::fail(PlatformError::BackendRejected, "A previous leaderboard operation must finish or be reset first.");
    pending_leaderboard_id_ = id;
    pending_score_ = score;
    const SteamAPICall_t call = stats->FindLeaderboard(pending_leaderboard_id_.c_str());
    if (call == k_uAPICallInvalid) {
        leaderboard_operation_.complete(false, "FindLeaderboard could not start.");
        pending_leaderboard_id_.clear();
        pending_score_ = -1;
        return PlatformResult::fail(PlatformError::BackendRejected, "FindLeaderboard could not start.");
    }
    leaderboard_find_call_.Set(call, this, &SteamworksPlatformService::on_leaderboard_found);
    leaderboard_result_ = PlatformResult::ok("Leaderboard lookup accepted; upload result will arrive asynchronously.");
    return leaderboard_result_;
}
PlatformResult SteamworksPlatformService::last_achievement_store_result() const { return achievement_store_result_; }
PlatformResult SteamworksPlatformService::last_leaderboard_result() const { return leaderboard_result_; }
AsyncOperationSnapshot SteamworksPlatformService::leaderboard_operation() const { return leaderboard_operation_.snapshot(); }
void SteamworksPlatformService::on_user_stats_stored(UserStatsStored_t* callback) {
    if (callback == nullptr) return;
    if (callback->m_eResult == k_EResultOK) {
        achievement_operation_.complete(true, "Steam confirmed that user stats and achievements were stored.");
        achievement_store_result_ = PlatformResult::ok("Steam confirmed that user stats and achievements were stored.");
    } else {
        achievement_operation_.complete(false, "Steam did not confirm the user-stats store.");
        achievement_store_result_ = PlatformResult::fail(PlatformError::BackendRejected, "Steam returned a non-success result while storing user stats.");
    }
}
void SteamworksPlatformService::on_leaderboard_found(LeaderboardFindResult_t* callback, bool io_failure) {
    if (io_failure || callback == nullptr || callback->m_bLeaderboardFound == 0 || callback->m_hSteamLeaderboard == 0) {
        leaderboard_operation_.complete(false, "Leaderboard lookup failed or leaderboard was not found.");
        leaderboard_result_ = PlatformResult::fail(PlatformError::BackendRejected, "Leaderboard lookup failed or was not found.");
        pending_leaderboard_id_.clear(); pending_score_ = -1; return;
    }
    ISteamUserStats* stats = SteamUserStats();
    if (stats == nullptr) {
        leaderboard_operation_.complete(false, "ISteamUserStats became unavailable.");
        leaderboard_result_ = PlatformResult::fail(PlatformError::BackendRejected, "ISteamUserStats became unavailable.");
        pending_leaderboard_id_.clear(); pending_score_ = -1; return;
    }
    const SteamAPICall_t call = stats->UploadLeaderboardScore(callback->m_hSteamLeaderboard, k_ELeaderboardUploadScoreMethodKeepBest, pending_score_, nullptr, 0);
    if (call == k_uAPICallInvalid) {
        leaderboard_operation_.complete(false, "UploadLeaderboardScore could not start.");
        leaderboard_result_ = PlatformResult::fail(PlatformError::BackendRejected, "UploadLeaderboardScore could not start.");
        pending_leaderboard_id_.clear(); pending_score_ = -1; return;
    }
    leaderboard_upload_call_.Set(call, this, &SteamworksPlatformService::on_leaderboard_score_uploaded);
}
void SteamworksPlatformService::on_leaderboard_score_uploaded(LeaderboardScoreUploaded_t* callback, bool io_failure) {
    if (io_failure || callback == nullptr || callback->m_bSuccess == 0) {
        leaderboard_operation_.complete(false, "Steam did not confirm the leaderboard score upload.");
        leaderboard_result_ = PlatformResult::fail(PlatformError::BackendRejected, "Steam did not confirm the leaderboard score upload.");
    } else {
        leaderboard_operation_.complete(true, "Steam confirmed the leaderboard score upload.");
        leaderboard_result_ = PlatformResult::ok("Steam confirmed the leaderboard score upload.");
    }
    pending_leaderboard_id_.clear(); pending_score_ = -1;
}
} // namespace platform_demo
