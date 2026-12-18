// ALPS Project: https://alps.comp-phys.org/
// SPDX-License-Identifier: MIT

// The spinmc fitting scheduler deletes the files of past steps when asked to
// (DELETE_INFILES, DELETE_RUNFILES, DELETE_OUTFILES) and warns once when it
// cannot delete the files of a step.

#include <filesystem>
#include <iostream>
#include <sstream>
#include <string>

#include "gtest/gtest.h"

#include "alps/testing/program.hpp"
#include "alps/testing/temporary_directory.hpp"

#include "factory.h"
#include "fitting_scheduler.h"

namespace {
namespace fs = std::filesystem;
using alps::testing::write_file;

class Fitting : public alps::scheduler::FittingScheduler<alps::scheduler::SingleScheduler> {
public:
    Fitting(const SpinFactory& factory, const fs::path& fit_file)
        : FittingScheduler(alps::scheduler::NoJobfileOptions(), factory, fit_file.string().c_str()) {}

    // Writes the job and task files of the next step, as run() does.
    void start_step() { theFitter->make_new_jobfile(); }

    // Runs delete_files() and returns what it wrote to std::cerr.
    std::string delete_files_output() {
        std::ostringstream captured;
        std::streambuf* old = std::cerr.rdbuf(captured.rdbuf());
        delete_files();
        std::cerr.rdbuf(old);
        return captured.str();
    }
};

TEST(FittingScheduler, WarnsOnceWhenStepFilesCannotBeDeleted) {
    alps::testing::TemporaryDirectory dir;
    const fs::path fit = dir.path() / "fit";
    write_file(dir.path() / "target", "1.0 0.5 0.1\n");
    write_file(dir.path() / "fit.in", "{ J = 1 }\n");
    write_file(fit, "FIT_OBSERVABLE = \"Susceptibility\"\n"
                    "VARIABLE_PARAMETERS = \"J\"\n"
                    "TARGET_FILE_NAME = \"" + (dir.path() / "target").string() + "\"\n"
                    "PARAMETER_FILE = \"" + (dir.path() / "fit.in").string() + "\"\n"
                    "DELETE_INFILES = \"yes\"\n"
                    "DELETE_RUNFILES = \"yes\"\n"
                    "DELETE_OUTFILES = \"yes\"\n");

    const SpinFactory factory;
    Fitting fitting(factory, fit);
    fitting.start_step();
    const fs::path in_file = dir.path() / "fit.in.step0.in.xml";
    ASSERT_TRUE(fs::exists(in_file));

    // The first step removes its input files; there is no earlier step whose
    // run and output files could be missing.
    EXPECT_EQ(fitting.delete_files_output(), "");
    EXPECT_FALSE(fs::exists(in_file));

    const std::string warning = fitting.delete_files_output();
    EXPECT_NE(warning.find(in_file.string()), std::string::npos) << warning;
    EXPECT_EQ(fitting.delete_files_output(), "");
}
} // namespace
