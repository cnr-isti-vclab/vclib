// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_SETTINGS_RENDER_SETTINGS_IO_H
#define VCL_RENDER_SETTINGS_RENDER_SETTINGS_IO_H

#include <vclib/render/drawable/abstract_drawable_mesh.h>
#include <vclib/render/drawable/drawable_object.h>
#include <vclib/render/drawable/mesh/mesh_render_settings.h>

#include <nlohmann/json.hpp>

#include <memory>
#include <string>
#include <type_traits>

namespace vcl {

/**
 * @brief Returns the default path to the shared render settings JSON file
 * (`<appConfigDirectory("vclib")>/render_settings.json`).
 */
std::string defaultRenderSettingsFilePath();

/**
 * @brief Loads the render settings JSON document from disk.
 *
 * If @p settingsFilePath is empty, defaultRenderSettingsFilePath() is used.
 * Returns an empty JSON object if the file does not exist, cannot be parsed,
 * or does not contain a top-level JSON object.
 *
 * @param[in] settingsFilePath: Path to the settings JSON file (optional).
 * @return The parsed JSON object, or an empty JSON object on failure.
 */
nlohmann::json loadRenderSettingsJson(const std::string& settingsFilePath = "");

/**
 * @brief Saves a render settings JSON document to disk (pretty-printed with
 * 4-space indentation), creating parent directories if needed.
 *
 * If @p settingsFilePath is empty, defaultRenderSettingsFilePath() is used.
 *
 * @param[in] j: JSON document to write.
 * @param[in] settingsFilePath: Path to the settings JSON file (optional).
 * @return `true` if the file was successfully written, `false` otherwise.
 */
bool saveRenderSettingsJson(
    const nlohmann::json& j,
    const std::string&    settingsFilePath = "");

/**
 * @brief Builds a default MeshRenderSettings object initialized with all
 * capabilities enabled and overlaid with the `"MeshRenderSettings"` section of
 * @p j (if present and valid).
 *
 * @param[in] j: Root render settings JSON object.
 * @return The resolved default MeshRenderSettings.
 */
MeshRenderSettings loadDefaultMeshRenderSettings(const nlohmann::json& j);

/**
 * @brief Applies default MeshRenderSettings to a drawable object if it is an
 * AbstractDrawableMesh (either directly or wrapped in a `std::shared_ptr`).
 *
 * Only settings supported by the mesh's own capabilities are updated
 * (`MeshRenderSettings::updateIfCapable`).
 *
 * @tparam ObjType: Drawable object type or `std::shared_ptr` to one.
 * @param[in,out] obj: Drawable object to update.
 * @param[in] defaults: Default mesh render settings to apply.
 */
template<typename ObjType>
void applyDefaultMeshRenderSettings(
    ObjType&                  obj,
    const MeshRenderSettings& defaults)
{
    using ValType = std::remove_cvref_t<ObjType>;
    if constexpr (std::is_convertible_v<
                      ValType,
                      std::shared_ptr<DrawableObject>>) {
        auto mesh = std::dynamic_pointer_cast<AbstractDrawableMesh>(obj);
        if (mesh) {
            MeshRenderSettings rs = mesh->renderSettings();
            rs.updateIfCapable(defaults);
            mesh->setRenderSettings(rs);
        }
    }
    else if constexpr (std::is_base_of_v<AbstractDrawableMesh, ValType>) {
        MeshRenderSettings rs = obj.renderSettings();
        rs.updateIfCapable(defaults);
        obj.setRenderSettings(rs);
    }
}

} // namespace vcl

#endif // VCL_RENDER_SETTINGS_RENDER_SETTINGS_IO_H
