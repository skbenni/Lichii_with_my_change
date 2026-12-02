// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <catch2/catch_test_macros.hpp>

#include "common/nextendo.h"
#include "common/scope_exit.h"
#include "common/settings.h"

TEST_CASE("Nextendo online play fixes game speed for the whole launch", "[common][nextendo]") {
    auto& config = Settings::values;
    const auto old_nextendo = config.nextendo_enabled.GetValue();
    const auto old_mode = config.current_speed_mode.GetValue();
    const auto old_clock = config.cpu_clock.GetValue();
    const auto old_sync = config.sync_core_speed.GetValue();
    const auto old_host_pacing = config.frame_pacing_mode.GetValue();
    const auto old_limit_global = config.use_speed_limit.UsingGlobal();
    const auto old_percent_global = config.speed_limit.UsingGlobal();
    config.use_speed_limit.SetGlobal(false);
    config.speed_limit.SetGlobal(false);
    const auto old_limit = config.use_speed_limit.GetValue();
    const auto old_percent = config.speed_limit.GetValue();
    SCOPE_EXIT {
        config.nextendo_enabled = old_nextendo;
        config.current_speed_mode = old_mode;
        config.cpu_clock.SetValue(old_clock);
        config.sync_core_speed.SetValue(old_sync);
        config.frame_pacing_mode.SetValue(old_host_pacing);
        config.use_speed_limit.SetValue(old_limit);
        config.speed_limit.SetValue(old_percent);
        config.use_speed_limit.SetGlobal(old_limit_global);
        config.speed_limit.SetGlobal(old_percent_global);
    };

    config.nextendo_enabled = true;
    config.current_speed_mode = Settings::SpeedMode::Standard;
    config.use_speed_limit.SetValue(false);
    config.speed_limit.SetValue(175);
    config.cpu_clock.SetValue(Settings::CpuClock::Overclock);
    config.sync_core_speed.SetValue(true);
    config.frame_pacing_mode.SetValue(Settings::FramePacingMode::Target_30);

    CHECK_FALSE(Settings::OnlineSpeedLocked());
    {
        const Common::Nextendo::GameOnlinePlay online;
        CHECK(Common::Nextendo::OnlinePlayActive());
        CHECK(Settings::OnlineSpeedLocked());
        CHECK(Settings::SpeedLimitEnabled());
        CHECK(Settings::SpeedLimit() == 100);
        CHECK(Settings::GuestCpuClock() == Settings::CpuClock::Normal);
        CHECK_FALSE(Settings::SyncCoreSpeedEnabled());
        CHECK(Settings::HostFramePacingMode() == Settings::FramePacingMode::Target_Auto);

        Settings::ToggleTurboMode();
        Settings::ToggleSlowMode();
        Settings::ToggleStandardMode();
        Settings::SetSpeedLimitEnabled(false);
        CHECK(config.current_speed_mode.GetValue() == Settings::SpeedMode::Standard);
        CHECK_FALSE(config.use_speed_limit.GetValue());

        config.nextendo_enabled = false;
        CHECK(Common::Nextendo::OnlinePlayActive());
        CHECK(Settings::OnlineSpeedLocked());

        config.current_speed_mode = Settings::SpeedMode::Turbo;
        CHECK(Settings::SpeedLimit() == 100);
        config.current_speed_mode = Settings::SpeedMode::Standard;
    }

    CHECK_FALSE(Common::Nextendo::OnlinePlayActive());
    CHECK_FALSE(Settings::OnlineSpeedLocked());
    CHECK_FALSE(Settings::SpeedLimitEnabled());
    CHECK(Settings::SpeedLimit() == 175);
    CHECK(Settings::GuestCpuClock() == Settings::CpuClock::Overclock);
    CHECK(Settings::SyncCoreSpeedEnabled());
    CHECK(Settings::HostFramePacingMode() == Settings::FramePacingMode::Target_30);
    {
        const Common::Nextendo::GameOnlinePlay offline;
        config.nextendo_enabled = true;
        CHECK_FALSE(Common::Nextendo::OnlinePlayActive());
        CHECK_FALSE(Settings::OnlineSpeedLocked());
        CHECK(Settings::SpeedLimit() == 175);
    }
    CHECK(Common::Nextendo::OnlinePlayActive());
}
