// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/render/settings/dialog_directories.h>

#include <vclib/render/settings/render_settings_io.h>

#include <cstdlib>
#include <filesystem>

namespace vcl {

namespace {

std::string defaultHomeDirectory()
{
#if defined(_WIN32)
    if (const char* userProfile = std::getenv("USERPROFILE");
        userProfile && *userProfile) {
        return userProfile;
    }
#else
    if (const char* home = std::getenv("HOME"); home && *home) {
        return home;
    }
#endif
    std::error_code ec;
    const auto      cwd = std::filesystem::current_path(ec);
    return ec ? std::string() : cwd.string();
}

} // namespace

std::string dialogDirectory(
    const std::string& dialogId,
    const std::string& settingsFilePath)
{
    const nlohmann::json j = loadRenderSettingsJson(settingsFilePath);
    if (j.contains("DialogDirectories") && j["DialogDirectories"].is_object() &&
        j["DialogDirectories"].contains(dialogId) &&
        j["DialogDirectories"][dialogId].is_string()) {
        std::string dir = j["DialogDirectories"][dialogId].get<std::string>();
        if (!dir.empty()) {
            return dir;
        }
    }

    return defaultHomeDirectory();
}

void setDialogDirectory(
    const std::string& dialogId,
    const std::string& dir,
    const std::string& settingsFilePath)
{
    if (dir.empty())
        return;

    nlohmann::json j = loadRenderSettingsJson(settingsFilePath);
    if (!j.contains("DialogDirectories") ||
        !j["DialogDirectories"].is_object()) {
        j["DialogDirectories"] = nlohmann::json::object();
    }

    j["DialogDirectories"][dialogId] = dir;
    saveRenderSettingsJson(j, settingsFilePath);
}

} // namespace vcl
