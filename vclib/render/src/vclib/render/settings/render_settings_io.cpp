// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/render/settings/render_settings_io.h>

#include <vclib/base.h>
#include <vclib/render/settings.h>

#include <filesystem>
#include <fstream>

namespace vcl {

namespace {

std::string resolveSettingsPath(const std::string& settingsFilePath)
{
    if (!settingsFilePath.empty()) {
        return settingsFilePath;
    }
    return defaultRenderSettingsFilePath();
}

} // namespace

std::string defaultRenderSettingsFilePath()
{
    const std::filesystem::path configDir = vcl::appConfigDirectory("vclib");
    return (configDir / vcl::RENDER_SETTINGS_FILE_NAME).string();
}

nlohmann::json loadRenderSettingsJson(const std::string& settingsFilePath)
{
    const std::string filePath = resolveSettingsPath(settingsFilePath);

    std::ifstream in(filePath);
    if (in.is_open()) {
        nlohmann::json j;
        try {
            in >> j;
            if (j.is_object()) {
                return j;
            }
        }
        catch (...) {
            // Ignore parse errors and fall back to an empty object.
        }
    }

    return nlohmann::json::object();
}

bool saveRenderSettingsJson(
    const nlohmann::json& j,
    const std::string&    settingsFilePath)
{
    const std::string filePath = resolveSettingsPath(settingsFilePath);

    const std::filesystem::path parentDir =
        std::filesystem::path(filePath).parent_path();
    if (!parentDir.empty()) {
        std::error_code ec;
        std::filesystem::create_directories(parentDir, ec);
    }

    std::ofstream out(filePath);
    if (!out.is_open()) {
        return false;
    }

    out << j.dump(4);
    out.flush();
    return out.good();
}

MeshRenderSettings loadDefaultMeshRenderSettings(const nlohmann::json& j)
{
    MeshRenderSettings settings;
    settings.setAllCapabilities(true);
    settings.setDefaultSettingsFromCapability();

    if (j.is_object() && j.contains("MeshRenderSettings")) {
        try {
            MeshRenderSettings parsed =
                j.at("MeshRenderSettings").get<MeshRenderSettings>();
            settings.updateIfCapable(parsed);
        }
        catch (...) {
            // Keep capability defaults if the JSON entry is malformed.
        }
    }

    return settings;
}

} // namespace vcl
