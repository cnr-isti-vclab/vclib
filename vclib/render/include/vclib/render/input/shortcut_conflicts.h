// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_RENDER_INPUT_SHORTCUT_CONFLICTS_H
#define VCL_RENDER_INPUT_SHORTCUT_CONFLICTS_H

#include "abstract_input_action_map.h"

#include <cstddef>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace vcl {

/**
 * @brief Describes the current bindings of a single action within an
 * AbstractInputActionMap for shortcut conflict detection.
 */
struct ShortcutBindingEntry
{
    std::size_t                       mapIndex = 0;
    std::string                       groupName;
    AbstractInputActionMap::InputType inputType =
        AbstractInputActionMap::InputType::UNKNOWN;
    std::string              mapName;
    std::string              actionId;
    std::string              actionName;
    std::vector<std::string> inputs;
};

/**
 * @brief Identifies an action inside a specific action map widget/table.
 */
struct ShortcutConflictKey
{
    std::size_t mapIndex = 0;
    std::string actionId;

    auto operator<=>(const ShortcutConflictKey&) const = default;
};

/**
 * @brief Detects shortcut conflicts across a collection of action bindings.
 *
 * Conflicts are scoped by `(groupName, inputType, inputStr)`. Empty strings and
 * `"None"` are ignored. Whenever two or more bindings share the same key in the
 * same group and input family, every involved `(mapIndex, actionId)` receives a
 * human-readable tooltip listing the conflicting actions.
 *
 * @param[in] entries: All current action bindings to inspect.
 * @return A map from `(mapIndex, actionId)` to the conflict tooltip message.
 */
inline std::map<ShortcutConflictKey, std::string> findShortcutConflicts(
    const std::vector<ShortcutBindingEntry>& entries)
{
    struct BindingRef
    {
        std::size_t mapIndex = 0;
        std::string actionId;
        std::string actionName;
        std::string mapName;
    };

    // (groupName) -> (inputType) -> (inputStr -> vector of bindings)
    std::map<
        std::string,
        std::map<
            AbstractInputActionMap::InputType,
            std::map<std::string, std::vector<BindingRef>>>>
        allBindings;

    for (const auto& entry : entries) {
        for (const std::string& inputStr : entry.inputs) {
            if (!inputStr.empty() && inputStr != "None") {
                allBindings[entry.groupName][entry.inputType][inputStr]
                    .push_back(
                        {entry.mapIndex,
                         entry.actionId,
                         entry.actionName,
                         entry.mapName});
            }
        }
    }

    std::map<ShortcutConflictKey, std::string> conflicts;

    for (const auto& [groupName, groupMap] : allBindings) {
        for (const auto& [type, inputMap] : groupMap) {
            for (const auto& [inputStr, bindings] : inputMap) {
                if (bindings.size() <= 1) {
                    continue;
                }

                std::string tooltip = "Conflict detected with:";
                for (const auto& b : bindings) {
                    tooltip += "\n• " + b.mapName + " -> " + b.actionName;
                }

                std::set<ShortcutConflictKey> affected;
                for (const auto& b : bindings) {
                    affected.insert(
                        ShortcutConflictKey {b.mapIndex, b.actionId});
                }

                for (const auto& key : affected) {
                    auto it = conflicts.find(key);
                    if (it == conflicts.end()) {
                        conflicts.emplace(key, tooltip);
                    }
                    else {
                        it->second += "\n\n" + tooltip;
                    }
                }
            }
        }
    }

    return conflicts;
}

} // namespace vcl

#endif // VCL_RENDER_INPUT_SHORTCUT_CONFLICTS_H
