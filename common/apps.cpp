// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#include "apps.h"

#include "base/strings.h"

#include <algorithm>
#include <array>

namespace strings = cutefish::base::strings;

namespace installer {

static constexpr std::array<App, 7> kApps {{
        {"claude-desktop", "claude-desktop", 195'000'000, "claude.png", false, "claude-desktop.list",
         "anthropic.asc", "claude-desktop", "claude-code"},
        {"claude-code", "claude-code", 149'000'000, "claude.png", true, "claude-code.list", "anthropic.asc", {}},
        {"chatgpt", "chatgpt", 539'000'000, "chatgpt.png", false, "chatgpt.sources", "chatgpt-archive-keyring.gpg",
         "chatgpt", "codex"},
        {"codex", "codex", 126'000'000, "codex.png", true, {}, {}, {}},
        {"opencode-desktop", "opencode-desktop", 158'000'000, "opencode.png", false, {}, {}, {}, "opencode"},
        {"opencode", "opencode", 128'000'000, "opencode.png", true, {}, {}, {}},
        {"onlyoffice", "onlyoffice-desktopeditors fonts-crosextra-caladea", 279'000'000, "onlyoffice.png", false,
         "onlyoffice.list", "onlyoffice.asc", {}},
}};

std::span<const App> apps()
{
    return kApps;
}

const App* findApp(std::string_view id)
{
    const auto found = std::find_if(kApps.begin(), kApps.end(), [id](const App& app) { return app.id == id; });
    return found == kApps.end() ? nullptr : &*found;
}

bool areValidApps(const std::vector<std::string>& ids)
{
    for (auto id = ids.begin(); id != ids.end(); ++id) {
        if (!findApp(*id) || std::find(ids.begin(), id, *id) != id)
            return false;
    }
    return true;
}

std::vector<std::string> packagesOf(const std::vector<std::string>& ids)
{
    std::vector<std::string> packages;
    for (const App& app : kApps) {
        if (std::find(ids.begin(), ids.end(), app.id) == ids.end())
            continue;
        for (const std::string& package : strings::split(std::string(app.packages), ' '))
            packages.push_back(package);
    }
    return packages;
}

} // namespace installer
