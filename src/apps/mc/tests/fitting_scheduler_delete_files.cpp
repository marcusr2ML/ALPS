// ALPS Project: https://alps.comp-phys.org/
// SPDX-License-Identifier: MIT

// The spinmc fitting scheduler warns once when it cannot delete the files of
// a step that has run.

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

#include "gtest/gtest.h"

#include "alps/testing/temporary_directory.hpp"

#include "fitting_scheduler.h"

namespace {
namespace fs = std::filesystem;

// Runs remove_step_files and returns what it wrote to std::cerr.
std::string remove_step_files(const fs::path& file, int step, bool& warned) {
    const std::string cmd = "rm '" + file.string() + "' 2>/dev/null";
    std::ostringstream captured;
    std::streambuf* old = std::cerr.rdbuf(captured.rdbuf());
    alps::scheduler::remove_step_files(cmd.c_str(), step, warned);
    std::cerr.rdbuf(old);
    return captured.str();
}

TEST(FittingScheduler, WarnsOnceWhenStepFilesCannotBeDeleted) {
    alps::testing::TemporaryDirectory dir;
    const fs::path missing = dir.path() / "fit.step1.in.xml";

    bool warned = false;
    const std::string warning = remove_step_files(missing, 1, warned);
    EXPECT_NE(warning.find("delete_files"), std::string::npos) << warning;
    EXPECT_EQ(remove_step_files(missing, 2, warned), "");
}
} // namespace
