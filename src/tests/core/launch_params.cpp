// SPDX-FileCopyrightText: Copyright 2026 Eden Emulator Project
// SPDX-License-Identifier: GPL-3.0-or-later

#include <optional>
#include <string>
#include <vector>

#include <catch2/catch_test_macros.hpp>

#include "core/launch_params.h"

namespace {
std::optional<std::string> Information(std::vector<std::string> args) {
    std::vector<char*> argv;
    for (auto& arg : args) {
        argv.push_back(arg.data());
    }
    argv.push_back(nullptr);
    return Core::LaunchInformationText(static_cast<int>(args.size()), argv.data());
}
} // namespace

TEST_CASE("LaunchInformationText answers -h and --help", "[core][launch_params]") {
    for (const char* option : {"-h", "--help"}) {
        const auto text = Information({"lichii", option});
        REQUIRE(text.has_value());
        CHECK(text->starts_with("Usage: lichii [options] <filename>\n"));
        CHECK(text->find("-h, --help            Display this help and exit\n") !=
              std::string::npos);
    }
}

TEST_CASE("LaunchInformationText answers -v and --version", "[core][launch_params]") {
    for (const char* option : {"-v", "--version"}) {
        const auto text = Information({"lichii", option});
        REQUIRE(text.has_value());
        CHECK(text->starts_with("Lichii "));
        CHECK(text->ends_with("\n"));
        CHECK(text->find("Usage:") == std::string::npos);
    }
}

TEST_CASE("LaunchInformationText finds the option among other arguments", "[core][launch_params]") {
    CHECK(Information({"lichii", "game.nsp", "-h"}).has_value());
    CHECK(Information({"lichii", "-f", "-g", "game.nsp", "--version"}).has_value());
    // -u takes a name without a system to look it up in.
    CHECK(Information({"lichii", "-u", "Alice", "-v"}).has_value());
    const auto both = Information({"lichii", "-v", "-h"});
    REQUIRE(both.has_value());
    CHECK(both->starts_with("Lichii "));
    CHECK(both->find("Usage: lichii") != std::string::npos);
}

TEST_CASE("LaunchInformationText leaves other launches to the frontend", "[core][launch_params]") {
    CHECK_FALSE(Information({"lichii"}).has_value());
    CHECK_FALSE(Information({"lichii", "game.nsp"}).has_value());
    CHECK_FALSE(Information({"lichii", "-f", "-g", "game.nsp"}).has_value());
    CHECK_FALSE(Information({"lichii", "-qlaunch"}).has_value());
    CHECK_FALSE(Information({"lichii", "--unknown-option"}).has_value());
    // --program and -x read the next argument, which a last option does not have.
    CHECK_FALSE(Information({"lichii", "--program"}).has_value());
    CHECK_FALSE(Information({"lichii", "-x"}).has_value());
    // Each parse starts over, after one that stopped part way.
    CHECK(Information({"lichii", "--help"}).has_value());
}
