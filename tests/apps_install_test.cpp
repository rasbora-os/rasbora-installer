// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "daemon/installjob.h"

#include <filesystem>
#include <fstream>
#include <gtest/gtest.h>
#include <sys/stat.h>
#include <unistd.h>

namespace fs = std::filesystem;

// Puts the files of the apps chosen in a directory standing for the new system.
class InstallJobAppsTest : public testing::Test
{
protected:
    void SetUp() override
    {
        m_root = fs::temp_directory_path() / ("installer-apps-" + std::to_string(::getpid()));
        fs::remove_all(m_root);
        fs::create_directories(m_root / "apps");
        fs::create_directories(m_root / "target");
        write("apps/anthropic.asc", "anthropic key");
        write("apps/onlyoffice.asc", "onlyoffice key");
        write("apps/claude-desktop.list", "deb claude-desktop");
        write("apps/claude-code.list", "deb claude-code");
        write("apps/onlyoffice.list", "deb onlyoffice");
        write("apps/claude-desktop", "#!/bin/sh\nexec claude\n");
        write("apps/chatgpt.sources", "Types: deb");
        write("apps/chatgpt-archive-keyring.gpg", "openai key");
        write("apps/chatgpt", "#!/bin/sh\nexec chatgpt\n");
    }

    void TearDown() override { fs::remove_all(m_root); }

    void write(const std::string& path, const std::string& text) { std::ofstream(m_root / path) << text; }

    std::string read(const std::string& path) const
    {
        std::ifstream stream(m_root / "target" / path);
        return std::string(std::istreambuf_iterator<char>(stream), {});
    }

    bool exists(const std::string& path) const { return fs::exists(m_root / "target" / path); }

    InstallJob job(std::vector<std::string> apps)
    {
        InstallJob::Paths paths;
        paths.target = (m_root / "target").string();
        paths.apps = (m_root / "apps").string();
        installer::Options options;
        options.apps = std::move(apps);
        return InstallJob(paths, options, installer::PartitionPlan());
    }

    // The fixture is the job's friend; the tests are not.
    static bool repositories(InstallJob& job) { return job.addAppRepositories(); }
    static bool launchers(InstallJob& job) { return job.addAppLaunchers(); }

    fs::path m_root;
};

TEST_F(InstallJobAppsTest, leavesNothingForAppsNotChosen)
{
    InstallJob none = job({});
    EXPECT_TRUE(repositories(none));
    EXPECT_TRUE(launchers(none));
    EXPECT_FALSE(exists("etc/apt/sources.list.d"));
    EXPECT_FALSE(exists("usr/share/keyrings"));
    EXPECT_FALSE(exists("usr/local/bin"));
}

TEST_F(InstallJobAppsTest, addsTheRepositoriesOfTheAppsChosen)
{
    InstallJob chosen = job({"claude-code", "onlyoffice", "codex"});
    ASSERT_TRUE(repositories(chosen));
    EXPECT_EQ(read("etc/apt/sources.list.d/claude-code.list"), "deb claude-code");
    EXPECT_EQ(read("etc/apt/sources.list.d/onlyoffice.list"), "deb onlyoffice");
    EXPECT_EQ(read("usr/share/keyrings/anthropic.asc"), "anthropic key");
    EXPECT_EQ(read("usr/share/keyrings/onlyoffice.asc"), "onlyoffice key");
    // Not chosen: no repository; Codex comes from the system's own archive.
    EXPECT_FALSE(exists("etc/apt/sources.list.d/claude-desktop.list"));
    EXPECT_FALSE(exists("etc/apt/sources.list.d/codex.list"));
}

TEST_F(InstallJobAppsTest, putsTheLauncherOfOnlyTheAppChosen)
{
    InstallJob code = job({"claude-code"});
    ASSERT_TRUE(launchers(code));
    EXPECT_FALSE(exists("usr/local/bin/claude-desktop"));

    InstallJob desktop = job({"claude-desktop"});
    ASSERT_TRUE(launchers(desktop));
    EXPECT_EQ(read("usr/local/bin/claude-desktop"), "#!/bin/sh\nexec claude\n");
    struct stat status {};
    ASSERT_EQ(::stat((m_root / "target/usr/local/bin/claude-desktop").c_str(), &status), 0);
    EXPECT_NE(status.st_mode & S_IXUSR, 0u);
}

TEST_F(InstallJobAppsTest, givesChatGptTheRepositoryAndKeyItsPackageUses)
{
    InstallJob chosen = job({"chatgpt"});
    ASSERT_TRUE(repositories(chosen));
    ASSERT_TRUE(launchers(chosen));
    EXPECT_EQ(read("etc/apt/sources.list.d/chatgpt.sources"), "Types: deb");
    EXPECT_EQ(read("usr/share/keyrings/chatgpt-archive-keyring.gpg"), "openai key");
    EXPECT_EQ(read("usr/local/bin/chatgpt"), "#!/bin/sh\nexec chatgpt\n");
}

TEST_F(InstallJobAppsTest, failsWhenTheInstallerLacksTheRepository)
{
    fs::remove(m_root / "apps/onlyoffice.asc");
    InstallJob chosen = job({"onlyoffice"});
    EXPECT_FALSE(repositories(chosen));
}
