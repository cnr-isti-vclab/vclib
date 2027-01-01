// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_BGFX_CONTEXT_H
#define VCL_BGFX_CONTEXT_H

#include "context/callback.h"
#include "context/font_manager.h"
#include "context/program_manager.h"

#include <vclib/render/window_managers.h>

#include <bgfx/bgfx.h>

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <vector>

#define BGFX_INVALID_VIEW 65535

namespace vcl {

class Uniform;

namespace detail {
class ReadFromGPUBuffer;
} // namespace detail

class Context
{
    // when initialization is done with a window handle
    // this will become the main window handle (withe the *special* framebuffer)
    // otherwise (null window handle) means that the context is headless (no UI)
    void* mWindowHandle  = nullptr;
    void* mDisplayHandle = nullptr;
    /// @brief Flag indicating whether the context is running in headless mode
    bool mIsHeadless = false;

    // ordered set of views (high priority from top, low priority at the
    // bottom)
    std::set<bgfx::ViewId> mViewSet;
    std::mutex             mViewMutex;

    Callback        mCallBack;
    FontManager*    mFontManager    = nullptr;
    ProgramManager* mProgramManager = nullptr;

    bgfx::TextureHandle mEmptyTexture = BGFX_INVALID_HANDLE;
    bgfx::TextureHandle mEmptyCubemap = BGFX_INVALID_HANDLE;

    inline static bgfx::RendererType::Enum sRenderType =
        bgfx::RendererType::Count;

    inline static uint sResetFlags = BGFX_RESET_VSYNC;

    // singleton: the pointer is atomic because it is read without locking the
    // mutex (instance() and isInitialized() are called everywhere, also while
    // shutdown() holds the mutex, from the destructors of the static uniforms)
    inline static std::atomic<Context*> sInstancePtr = nullptr;
    inline static std::mutex            sMutex;

    struct WaitingView
    {
        bgfx::ViewId            viewId            = BGFX_INVALID_VIEW;
        bgfx::FrameBufferHandle fbh               = BGFX_INVALID_HANDLE;
        uint32_t                lastFrame         = 0;
        bool                    hasLastFrame      = false;
    };

    std::vector<std::reference_wrapper<vcl::Uniform>>       mStaticUniforms;
    mutable std::mutex mWaitingResourcesMutex;
    uint32_t                                                mLastFrame    = 0;
    bool                                                    mHasLastFrame = false;
    std::vector<std::unique_ptr<detail::ReadFromGPUBuffer>> mWaitingReadbacks;
    std::vector<WaitingView>                                mWaitingViews;

public:
    // default values, used for optional parameters
    static constexpr uint32_t                  DEFAULT_CLEAR_COLOR = 0x000000ff;
    static constexpr float                     DEFAULT_CLEAR_DEPTH = 1.0f;
    static constexpr uint8_t                   DEFAULT_CLEAR_STENCIL = 0;
    static constexpr bgfx::TextureFormat::Enum DEFAULT_COLOR_FORMAT =
        bgfx::TextureFormat::BGRA8;
    static bgfx::TextureFormat::Enum defaultDepthFormat();

    /**
     * @brief The view reserved for the work that generates GPU resources once
     * (e.g. the compute dispatches that build a DrawableEnvironment).
     *
     * It is the first view of every frame, so what it writes is ready for all
     * the other views of the same frame: the resources can be built anywhere,
     * also before or outside any canvas. requestViewId() never returns it.
     */
    static constexpr bgfx::ViewId RESOURCE_VIEW_ID = 0;

    /**
     * @brief Return the context instance.
     *
     * If the context does not exist yet, it is created: on the given window,
     * or headless if no window handle is given. Every vclib bgfx object calls
     * it before creating GPU resources, so that they can be created before any
     * window. Destroying them never creates the context: they release their
     * resources only if the context is initialized (see isInitialized()).
     *
     * @param[in] windowHandle: The window handle.
     * @param[in] displayHandle: The display handle.
     *
     * @return The context instance.
     */
    static Context& instance(
        void*                       windowHandle  = nullptr,
        void*                       displayHandle = nullptr,
        vcl::NativeWindowHandleType windowType =
            vcl::NativeWindowHandleType::DEFAULT);

    static void init(
        void*                       windowHandle  = nullptr,
        void*                       displayHandle = nullptr,
        vcl::NativeWindowHandleType windowType =
            vcl::NativeWindowHandleType::DEFAULT);

    static bool isInitialized();

    /**
     * @brief Destroys the context and shuts down bgfx, releasing all the GPU
     * resources. The Application classes call it in their destructor.
     *
     * vclib objects that still own bgfx resources may be destroyed afterwards,
     * as long as no new context has been created in the meantime: they only
     * invalidate their handles. Destroy them before creating a new context:
     * bgfx reuses handle (and view id) values, so destroying them later would
     * release resources of the new context.
     */
    // TODO: if needed, objects that outlive a context could be detected with a
    // context generation number: incremented at each context creation, stored
    // by each object when it creates its handles, and compared when it
    // destroys them (if it differs, the handles are only invalidated).
    static void shutdown();

    static bgfx::RendererType::Enum renderType();

    static void setRenderType(bgfx::RendererType::Enum renderType);

    static void setResetFlags(uint flags);

    static void setDebugVerbosity(bool verbose);

    bool isHeadless() const;

    const bgfx::Caps& capabilites() const;

    bool supportsCompute() const;

    /**
     * @brief Checks whether the context is initialized with the provided
     *  window handle.
     *
     * @param[in] windowHandle: The window handle to check.
     */
    bool isDefaultWindow(void* windowHandle) const;

    bool isValidViewId(bgfx::ViewId viewId) const;

    /**
     * @brief Returns a view that is not used by anyone else, with the default
     * settings of bgfx: nothing is left of the settings (clear, framebuffer,
     * transform, mode...) of who used it before.
     *
     * Give it back with releaseViewId().
     *
     * @param[in] highPriority: if true, the view is the first available one, so
     * it is executed before the others; if false, it is the last one.
     * @return the id of the view, or an invalid one if all the views are used.
     */
    bgfx::ViewId requestViewId(bool highPriority = true);

    /**
     * @brief Gives back a view returned by requestViewId(), that can then be
     * returned again.
     *
     * @param[in] viewId: the id of the view.
     */
    void releaseViewId(bgfx::ViewId viewId);

    /**
     * @brief Create a framebuffer with with 2 attachments (color and depth)
     *
     * @param[in] width: The width of the framebuffer.
     * @param[in] height: The height of the framebuffer.
     * @param[in] colorFormat: The format of the color attachment.
     * @param[in] depthFormat: The format of the depth attachment.
     *
     * @return The handle of the created framebuffer.
     */
    bgfx::FrameBufferHandle createOffscreenFramebuffer(
        uint16_t                  width,
        uint16_t                  height,
        bgfx::TextureFormat::Enum colorFormat = DEFAULT_COLOR_FORMAT,
        bgfx::TextureFormat::Enum depthFormat = defaultDepthFormat());

    void resetDefaultFramebuffer(
        uint16_t                  width,
        uint16_t                  height,
        bgfx::TextureFormat::Enum colorFormat = DEFAULT_COLOR_FORMAT);

    bgfx::FrameBufferHandle createFramebufferAndInitView(
        void*                     winId,
        bgfx::ViewId              view,
        uint16_t                  width,
        uint16_t                  height,
        bool                      clear        = false,
        uint32_t                  clearColor   = DEFAULT_CLEAR_COLOR,
        float                     clearDepth   = DEFAULT_CLEAR_DEPTH,
        uint8_t                   clearStencil = DEFAULT_CLEAR_STENCIL,
        bgfx::TextureFormat::Enum colorFormat  = DEFAULT_COLOR_FORMAT,
        bgfx::TextureFormat::Enum depthFormat  = defaultDepthFormat());

    bgfx::FrameBufferHandle createOffscreenFramebufferAndInitView(
        bgfx::ViewId              view,
        uint16_t                  width,
        uint16_t                  height,
        bool                      clear        = false,
        uint32_t                  clearColor   = DEFAULT_CLEAR_COLOR,
        float                     clearDepth   = DEFAULT_CLEAR_DEPTH,
        uint8_t                   clearStencil = DEFAULT_CLEAR_STENCIL,
        bgfx::TextureFormat::Enum colorFormat  = DEFAULT_COLOR_FORMAT,
        bgfx::TextureFormat::Enum depthFormat  = defaultDepthFormat());

    FontManager& fontManager();

    ProgramManager& programManager();

    /**
     * @brief Returns a white 2D texture of one pixel, for the stages that a
     * shader declares but a draw does not use.
     */
    bgfx::TextureHandle emptyTexture() const { return mEmptyTexture; }

    /**
     * @brief Returns a white cubemap of one pixel per face, for the stages that
     * a shader declares but a draw does not use.
     */
    bgfx::TextureHandle emptyCubemap() const { return mEmptyCubemap; }

    /**
     * @brief Registers a static uniform, that the context will destroy just
     * before shutting down bgfx. vcl::StaticUniform calls it: see its
     * documentation for the reasons.
     *
     * @param[in] u: The uniform. The context keeps a reference to it, so it
     * must exist until the shutdown.
     */
    void registerStaticUniform(vcl::Uniform& u);

    /**
     * @brief Keeps an in-flight GPU readback, whose canvas has been closed
     * without calling `bgfx::frame()`, until the GPU has finished writing to
     * its CPU buffer; then destroys it.
     */
    void releaseReadbackAfterFrame(
        std::unique_ptr<detail::ReadFromGPUBuffer> readback);

    /**
     * @brief Releases the view id, and destroys the framebuffer if it is valid,
     * once the current frame has been submitted. For a canvas that doesn't
     * submit its frames: its parent does it, after the canvas has been closed.
     */
    void releaseViewAfterFrame(
        bgfx::ViewId            viewId,
        bgfx::FrameBufferHandle fbh = BGFX_INVALID_HANDLE);

    /**
     * @brief Submits the frame of the whole program with `bgfx::frame()`, then
     * releases what releaseReadbackAfterFrame() and releaseViewAfterFrame()
     * have left waiting for it.
     *
     * A canvas on its own surface calls it at each paint. The parent of other
     * canvases calls it once for all of them: with `bgfx::frame()` alone, what
     * they are reading would never arrive.
     *
     * @return The number of the frame.
     */
    uint32_t submitFrame();

    /**
     * @brief Returns the number of the last frame submitted by submitFrame().
     */
    uint32_t lastFrame() const;

    /**
     * @brief Given a template type T, allocate an array of T of given size,
     * and return a pair containing the pointer to the allocated buffer and
     * a release function that can be used to free the buffer.
     *
     * @tparam T: the type of the elements of the buffer
     * @param[in] size: the number of elements to allocate
     * @return a pair containing the pointer to the allocated buffer and
     * a release function that can be used to free the buffer
     */
    template<typename T>
    static std::pair<T*, bgfx::ReleaseFn> getAllocatedBufferAndReleaseFn(
        uint size)
    {
        T* buffer = new T[size];

        return std::make_pair(
            buffer, [](void* ptr, void*) { delete[] static_cast<T*>(ptr); });
    }

private:
    Context(
        void*                       windowHandle,
        void*                       displayHandle,
        vcl::NativeWindowHandleType windowType);

    ~Context();

    void releaseWaitingResources(uint32_t currentFrame);

    static uint resetFlags();

public:
    Context(const Context&)            = delete;
    Context& operator=(const Context&) = delete;
    Context(Context&&)                 = delete;
    Context& operator=(Context&&)      = delete;
};

} // namespace vcl

#endif // VCL_BGFX_CONTEXT_H
