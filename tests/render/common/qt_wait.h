// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_TESTS_RENDER_COMMON_QT_WAIT_H
#define VCL_TESTS_RENDER_COMMON_QT_WAIT_H

#include <QCoreApplication>
#include <QElapsedTimer>
#include <QThread>

// Repaints a Qt window until the condition holds (or a timeout expires).
// Returns whether the condition holds.
template<typename Window, typename Condition>
bool waitFor(Window& window, Condition condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 3000) {
        window.update();
        QCoreApplication::processEvents();
        QThread::msleep(5);
    }
    return condition();
}

#endif // VCL_TESTS_RENDER_COMMON_QT_WAIT_H
