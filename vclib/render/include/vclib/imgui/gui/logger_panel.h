// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IMGUI_GUI_LOGGER_PANEL_H
#define VCL_IMGUI_GUI_LOGGER_PANEL_H

#include "../icons_codicons.h"

#include <vclib/base.h>

#include <imgui/imgui.h>

#include <atomic>
#include <deque>
#include <functional>
#include <mutex>
#include <string>
#include <string_view>

namespace vcl::imgui {

/**
 * @brief Dockable ImGui logger panel implementing vcl::Logger.
 *
 * This is the ImGui counterpart of vcl::qt::TextEditLogger: it collects
 * log messages across threads in a bounded buffer, displays them with
 * level-dependent colors and auto-scroll, and shows a progress bar updated via
 * setPercentage().
 */
class LoggerPanel : public vcl::Logger
{
    struct Entry
    {
        std::string text;
        LogLevel    level = LogLevel::MESSAGE_LOG;
    };

    static constexpr size_t DEFAULT_MAX_ENTRIES = 2000;

    mutable std::mutex        mMutex;
    mutable std::deque<Entry> mEntries;
    mutable bool              mScrollToBottom = false;

    size_t            mMaxEntries   = DEFAULT_MAX_ENTRIES;
    std::atomic<uint> mProgressPerc = 0;
    std::atomic<bool> mDebugEnabled {false};
    bool              mAutoScroll   = true;

    std::function<void()> mOnUpdated;

public:
    using Logger::startTimer;

    LoggerPanel()
    {
        disablePrintPercentage();
        disablePrintMessageDuringProgress();
        // Keep the base print level fixed at DEBUG_LOG so enableDebugLogging()
        // never mutates AbstractLogger::mPrintLevel concurrently with worker
        // threads; DEBUG_LOG filtering is handled atomically via mDebugEnabled.
        setPrintLevel(LogLevel::DEBUG_LOG);
    }

    ~LoggerPanel() override = default;

    LoggerPanel(const LoggerPanel&)            = delete;
    LoggerPanel& operator=(const LoggerPanel&) = delete;

    /**
     * @brief Enables or disables `DEBUG_LOG` messages in the panel.
     */
    void enableDebugLogging(bool enable)
    {
        mDebugEnabled.store(enable, std::memory_order_relaxed);
    }

    /// Returns true if debug-level log entries are currently enabled.
    bool isDebugLoggingEnabled() const
    {
        return mDebugEnabled.load(std::memory_order_relaxed);
    }

    /**
     * @brief Sets the maximum number of log entries retained in the ring
     * buffer, evicting oldest entries immediately if exceeded.
     *
     * @param[in] maxEntries: Maximum number of retained lines (0 disables
     * storage).
     */
    void setMaxEntries(size_t maxEntries)
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mMaxEntries = maxEntries;
        while (mEntries.size() > mMaxEntries) {
            mEntries.pop_front();
        }
    }

    /**
     * @brief Sets a callback invoked whenever new log output or progress
     * updates arrive (e.g. to request a host repaint).
     *
     * @note The callback may be invoked from worker threads; it must be
     * thread-safe (e.g. `qt::WidgetManager::update()` dispatches across
     * threads via a queued invocation).
     */
    void setOnUpdatedCallback(std::function<void()> callback)
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mOnUpdated = std::move(callback);
    }

    /// Removes all stored log entries from the panel.
    void clear()
    {
        std::lock_guard<std::mutex> lock(mMutex);
        mEntries.clear();
        mScrollToBottom = false;
    }

    /**
     * @brief Updates the logger progress percentage and notifies the update
     * callback.
     *
     * @param[in] newPerc: Task progress percentage in `[0, 100]`.
     */
    void setPercentage(uint newPerc) override
    {
        vcl::Logger::setPercentage(newPerc);
        mProgressPerc.store(percentage());
        notifyUpdated();
    }

    /**
     * @brief Draws the logger controls, progress bar, and scrollable log view
     * inside the current ImGui window.
     */
    void draw()
    {
        // Compact top bar: Clear, Auto-scroll, Debug toggle, Progress bar
        if (ImGui::SmallButton(ICON_CI_TRASH " Clear")) {
            clear();
        }
        ImGui::SameLine();
        ImGui::Checkbox("Auto-scroll", &mAutoScroll);
        ImGui::SameLine();
        bool debugEnabled = mDebugEnabled.load(std::memory_order_relaxed);
        if (ImGui::Checkbox("Debug", &debugEnabled)) {
            enableDebugLogging(debugEnabled);
        }

        const float progress =
            static_cast<float>(mProgressPerc.load()) / 100.0f;
        if (progress > 0.0f && progress < 1.0f) {
            ImGui::SameLine();
            ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f));
        }

        ImGui::Separator();

        // Scrollable log output
        const ImGuiWindowFlags childFlags =
            ImGuiWindowFlags_HorizontalScrollbar;
        if (ImGui::BeginChild(
                "##LoggerScrollRegion",
                ImVec2(0.0f, 0.0f),
                ImGuiChildFlags_None,
                childFlags)) {
            std::lock_guard<std::mutex> lock(mMutex);

            for (const auto& entry : mEntries) {
                if (entry.level == LogLevel::DEBUG_LOG && !debugEnabled)
                    continue;

                const bool colored = pushLevelColor(entry.level);
                ImGui::TextUnformatted(
                    entry.text.data(), entry.text.data() + entry.text.size());
                if (colored)
                    ImGui::PopStyleColor();
            }

            if (mAutoScroll &&
                (mScrollToBottom ||
                 ImGui::GetScrollY() >= ImGui::GetScrollMaxY())) {
                ImGui::SetScrollHereY(1.0f);
            }
            mScrollToBottom = false;
        }
        ImGui::EndChild();
    }

protected:
    /**
     * @brief Appends a formatted log line to the bounded entry buffer.
     *
     * Invoked by `vcl::Logger` when a message passes the active log level.
     */
    void write(std::string_view line, LogLevel lvl) const override
    {
        if (lvl == LogLevel::DEBUG_LOG &&
            !mDebugEnabled.load(std::memory_order_relaxed)) {
            return;
        }

        std::function<void()> onUpdated;
        {
            // Keep the mutex scope strictly around buffer mutation so
            // mOnUpdated is never invoked while holding mMutex.
            std::lock_guard<std::mutex> lock(mMutex);
            if (mMaxEntries > 0) {
                while (mEntries.size() >= mMaxEntries) {
                    mEntries.pop_front();
                }
                mEntries.push_back(Entry {std::string(line), lvl});
                mScrollToBottom = true;
            }
            onUpdated = mOnUpdated;
        }

        if (onUpdated)
            onUpdated();
    }

private:
    void notifyUpdated() const
    {
        std::function<void()> onUpdated;
        {
            std::lock_guard<std::mutex> lock(mMutex);
            onUpdated = mOnUpdated;
        }
        if (onUpdated)
            onUpdated();
    }
    static bool pushLevelColor(LogLevel lvl)
    {
        switch (lvl) {
        case LogLevel::ERROR_LOG:
            ImGui::PushStyleColor(
                ImGuiCol_Text, ImVec4(0.95f, 0.38f, 0.38f, 1.0f));
            return true;
        case LogLevel::WARNING_LOG:
            ImGui::PushStyleColor(
                ImGuiCol_Text, ImVec4(0.95f, 0.78f, 0.30f, 1.0f));
            return true;
        case LogLevel::DEBUG_LOG:
            ImGui::PushStyleColor(
                ImGuiCol_Text, ImVec4(0.45f, 0.75f, 1.0f, 1.0f));
            return true;
        default: return false;
        }
    }
};

} // namespace vcl::imgui

#endif // VCL_IMGUI_GUI_LOGGER_PANEL_H
