#include "CrimsonAchievements.hpp"

#include <windows.h>
#include <cstdint>

namespace {
using SteamClientFn = void* (__cdecl*)();
using GetSteamHandleFn = int32_t (__cdecl*)();
using GetUserStatsFn = void* (__cdecl*)(void*, int32_t, int32_t, const char*);
using SetAchievementFn = bool (__cdecl*)(void*, const char*);
using StoreStatsFn = bool (__cdecl*)(void*);
using IsSteamRunningFn = bool (__cdecl*)();

struct SteamStatsApi {
    void* userStats = nullptr;
    SteamClientFn steamClient = nullptr;
    GetSteamHandleFn getHSteamUser = nullptr;
    GetSteamHandleFn getHSteamPipe = nullptr;
    GetUserStatsFn getUserStats = nullptr;
    SetAchievementFn setAchievement = nullptr;
    StoreStatsFn storeStats = nullptr;
    bool functionsLoaded = false;
};

SteamStatsApi g_api;

void LoadFunctions() {
    if (g_api.functionsLoaded) {
        return;
    }

    HMODULE module = GetModuleHandleA("steam_api64.dll");
    if (!module) {
        module = GetModuleHandleA("steam_api.dll");
    }
    if (!module) {
        return;
    }

    auto isSteamRunning = reinterpret_cast<IsSteamRunningFn>(
        GetProcAddress(module, "SteamAPI_IsSteamRunning"));
    if (isSteamRunning && !isSteamRunning()) {
        return;
    }

    auto steamClient = reinterpret_cast<SteamClientFn>(GetProcAddress(module, "SteamClient"));
    auto getHSteamUser = reinterpret_cast<GetSteamHandleFn>(
        GetProcAddress(module, "SteamAPI_GetHSteamUser"));
    auto getHSteamPipe = reinterpret_cast<GetSteamHandleFn>(
        GetProcAddress(module, "SteamAPI_GetHSteamPipe"));
    auto getUserStats = reinterpret_cast<GetUserStatsFn>(
        GetProcAddress(module, "SteamAPI_ISteamClient_GetISteamUserStats"));
    auto setAchievement = reinterpret_cast<SetAchievementFn>(
        GetProcAddress(module, "SteamAPI_ISteamUserStats_SetAchievement"));
    auto storeStats = reinterpret_cast<StoreStatsFn>(
        GetProcAddress(module, "SteamAPI_ISteamUserStats_StoreStats"));

    if (!steamClient || !getHSteamUser || !getHSteamPipe || !getUserStats ||
        !setAchievement || !storeStats) {
        return;
    }

    g_api.steamClient = steamClient;
    g_api.getHSteamUser = getHSteamUser;
    g_api.getHSteamPipe = getHSteamPipe;
    g_api.getUserStats = getUserStats;
    g_api.setAchievement = setAchievement;
    g_api.storeStats = storeStats;
    g_api.functionsLoaded = true;
}

void* GetUserStats() {
    LoadFunctions();
    if (!g_api.functionsLoaded) {
        return nullptr;
    }

    // SteamUserStats() normally obtains this interface through ISteamClient.
    // The game uses SteamUserStats interface version 011.
    if (!g_api.userStats) {
        void* steamClient = g_api.steamClient();
        if (!steamClient) {
            return nullptr;
        }

        g_api.userStats = g_api.getUserStats(
            steamClient,
            g_api.getHSteamUser(),
            g_api.getHSteamPipe(),
            "STEAMUSERSTATS_INTERFACE_VERSION011");
    }

    return g_api.userStats;
}
} // namespace

namespace CrimsonAchievements {
void Unlock(const char* apiName) {
    if (!apiName || !*apiName) {
        return;
    }

    void* userStats = GetUserStats();
    if (!userStats) {
        return;
    }

    if (g_api.setAchievement(userStats, apiName)) {
        g_api.storeStats(userStats);
    }
}
} // namespace CrimsonAchievements
