// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_SETTINGS_DIALOG_DIRECTORIES_H
#define VCL_RENDER_SETTINGS_DIALOG_DIRECTORIES_H

#include <string>

namespace vcl {

/**
 * @brief Returns the last used directory for the specified dialog ID.
 *
 * Reads the `"DialogDirectories"` section from the render settings JSON file
 * (shared between Qt and ImGui viewers). If no directory was previously saved,
 * falls back to the user's home directory (or current working directory).
 *
 * @param[in] dialogId: Identifier for the dialog (e.g., "LoadPanorama",
 * "SaveScreenshot", "LoadCamera", "SaveCamera").
 * @param[in] settingsFilePath: Path to the settings JSON file. If empty, the
 * default vclib configuration path is used.
 * @return The resolved directory path.
 */
std::string dialogDirectory(
    const std::string& dialogId,
    const std::string& settingsFilePath = "");

/**
 * @brief Persists the last used directory for the specified dialog ID into the
 * render settings JSON file.
 *
 * @param[in] dialogId: Identifier for the dialog.
 * @param[in] dir: Directory path to save (ignored if empty).
 * @param[in] settingsFilePath: Path to the settings JSON file. If empty, the
 * default vclib configuration path is used.
 */
void setDialogDirectory(
    const std::string& dialogId,
    const std::string& dir,
    const std::string& settingsFilePath = "");

} // namespace vcl

#endif // VCL_RENDER_SETTINGS_DIALOG_DIRECTORIES_H
