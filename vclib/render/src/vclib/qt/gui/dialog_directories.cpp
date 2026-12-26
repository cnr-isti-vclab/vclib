// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/qt/gui/dialog_directories.h>

#include <vclib/render/settings/dialog_directories.h>

namespace vcl::qt {

QString dialogDirectory(
    const std::string& dialogId,
    const std::string& settingsFilePath)
{
    return QString::fromStdString(
        vcl::dialogDirectory(dialogId, settingsFilePath));
}

void setDialogDirectory(
    const std::string& dialogId,
    const QString&     dir,
    const std::string& settingsFilePath)
{
    if (dir.isEmpty())
        return;

    vcl::setDialogDirectory(dialogId, dir.toStdString(), settingsFilePath);
}

} // namespace vcl::qt
