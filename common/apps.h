// SPDX-FileCopyrightText: 2026 chengzhi23 <thanhtranngoc2211@gmail.com>
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace installer {

// An app the person may choose to have installed, downloaded from the
// internet while the system is installed. What the system installs
// without being asked is not here.
struct App
{
    // What Options::apps names.
    std::string_view id;
    // The packages that make it up, separated by spaces.
    std::string_view packages;
    // How much downloading it takes, about, in bytes.
    uint64_t downloadSize;
    // A file of the data directory's apps/ directory.
    std::string_view icon;
    // Runs in a terminal, which the page marks.
    bool terminal;
    // The APT repository the packages come from when the system does not
    // have it: its file in apps/ and the key it is signed with, also
    // there. Empty when the system's own archive has them.
    std::string_view source;
    std::string_view key;
    // A file of apps/ put in /usr/local/bin under the app's id.
    std::string_view launcher;
    // The id of an app the page chooses with this one: the agent Quick
    // Search reopens its chats with. Empty when there is none.
    std::string_view needs;
};

// In the order the page lists them.
std::span<const App> apps();
const App* findApp(std::string_view id);

// Every id is of an app, and none is named twice.
bool areValidApps(const std::vector<std::string>& ids);
// The packages of the apps, once each.
std::vector<std::string> packagesOf(const std::vector<std::string>& ids);

} // namespace installer
