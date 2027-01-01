// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include <vclib/bgfx/context.h>

#include <vclib/bgfx/system/native_window_handle.h>

#include <vclib/render/application.h>

#include <vclib/base.h>

#include <vclib/bgfx/read_from_gpu_buffer.h>
#include <vclib/bgfx/uniform.h>

#include <array>
#include <stdexcept>

namespace vcl {

void Context::init(
    void*                       windowHandle,
    void*                       displayHandle,
    vcl::NativeWindowHandleType windowType)
{
    std::lock_guard<std::mutex> lock(sMutex);
    if (sInstancePtr.load() == nullptr) {
        sInstancePtr.store(
            new Context(windowHandle, displayHandle, windowType));
    }
}

bool Context::isInitialized()
{
    return sInstancePtr.load() != nullptr;
}

void Context::shutdown()
{
    std::lock_guard<std::mutex> lock(sMutex);

    Context* ctx = sInstancePtr.load();
    if (ctx != nullptr) {
        // the pointer is reset after the destruction: the destructor still
        // needs isInitialized() to be true (e.g. to destroy static uniforms)
        delete ctx;
        sInstancePtr.store(nullptr);
    }
}

/**
 * @brief Return the backend renderer type used by bgfx.
 *
 * This function can be called before the context is initialized or after.
 * If called before, it returns the default renderer type (or the one set by
 * calling setRenderType). If called after, it returns the renderer type used
 * by bgfx.
 */
bgfx::RendererType::Enum Context::renderType()
{
    assert(
        !isInitialized() ||
        (instance().capabilites().rendererType == sRenderType));
    return sRenderType;
}

/**
 * @brief Set the backend renderer type used by bgfx.
 *
 * This function can be called before the context is initialized, to set the
 * type of renderer used by bgfx.
 *
 * Depending on the platform, some renderer types could not be available. In
 * such cases, the renderer type is set to the default one.
 *
 * @warning This function must be called before the context is initialized.
 * Otherwise, it throws an exception.
 *
 * @param[in] renderType: the renderer type to set.
 */
void Context::setRenderType(bgfx::RendererType::Enum renderType)
{
    if (isInitialized()) {
        throw std::runtime_error(
            "Cannot change render type after the context has been initialized");
    }
    sRenderType = renderType;
}

/**
 * @brief Set the reset flags used by the default frame buffer.
 *
 * If this function is not called before the context is initialized, the reset
 * flags are set by default to `BGFX_RESET_VSYNC`.
 * `BGFX_RESET_FLIP_AFTER_RENDER` is always added to them (see resetFlags()).
 *
 * @see https://bkaradzic.github.io/bgfx/bgfx.html#_CPPv4N4bgfx10ResolutionE
 *
 * @param[in] flags : the reset flags.
 */
void Context::setResetFlags(uint flags)
{
    sResetFlags = flags;
}

/**
 * @brief Returns the reset flags given to bgfx: the ones set with
 * setResetFlags(), plus `BGFX_RESET_FLIP_AFTER_RENDER`.
 *
 * By default bgfx presents a frame when it starts rendering the next one. On
 * macOS there is no render thread (bgfx::renderFrame() is called before
 * bgfx::init()): bgfx renders inside bgfx::frame(), so a frame would be
 * presented only at the next bgfx::frame() call, and a window painted on
 * demand would show its previous paint. With a render thread the flag changes
 * nothing: the thread presents right after rendering anyway, before waiting for
 * the next frame.
 *
 * @return The reset flags given to bgfx.
 */
uint Context::resetFlags()
{
    return sResetFlags | BGFX_RESET_FLIP_AFTER_RENDER;
}

void Context::setDebugVerbosity(bool verbose)
{
    instance().mCallBack.setDebugVerbosity(verbose);
}

bool Context::isHeadless() const
{
    return mIsHeadless;
}

/**
 * @brief Return the capabilities of the backend renderer.
 */
const bgfx::Caps& Context::capabilites() const
{
    return *bgfx::getCaps();
}

bool Context::supportsCompute() const
{
    return (capabilites().supported & BGFX_CAPS_COMPUTE) == BGFX_CAPS_COMPUTE;
}

bgfx::ViewId Context::requestViewId(bool highPriority)
{
    std::lock_guard<std::mutex> lock(mViewMutex);
    bgfx::ViewId                viewId = BGFX_INVALID_HANDLE;
    if (mViewSet.size() > 0) {
        std::set<bgfx::ViewId>::iterator it;
        if (highPriority)
            it = mViewSet.begin();
        else
            it = std::prev(mViewSet.end());
        viewId = *it;
        mViewSet.erase(it);

        // bgfx keeps the settings of the views, also of the released ones
        bgfx::resetView(viewId);
    }
    return viewId;
}

void Context::releaseViewId(bgfx::ViewId viewId)
{
    std::lock_guard<std::mutex> lock(mViewMutex);
    mViewSet.insert(viewId);
}

bool Context::isDefaultWindow(void* windowHandle) const
{
    return mWindowHandle != nullptr && mWindowHandle == windowHandle;
}

bool Context::isValidViewId(bgfx::ViewId viewId) const
{
    return viewId <= capabilites().limits.maxViews;
}

bgfx::TextureFormat::Enum Context::defaultDepthFormat()
{
    // creates the context, if not done yet: the supported formats are known
    // only after bgfx::init
    instance();

    const bgfx::TextureFormat::Enum depthFormats[] = {
        bgfx::TextureFormat::D24S8,
        bgfx::TextureFormat::D32FS8,
        bgfx::TextureFormat::D32F,
        bgfx::TextureFormat::D24,
        bgfx::TextureFormat::D16,
    };
    for (auto format : depthFormats) {
        if (bgfx::isTextureValid(0, false, 1, format, BGFX_TEXTURE_RT)) {
            return format;
        }
    }
    return bgfx::TextureFormat::D24S8;
}

static const uint64_t kMRTRenderBufferflags =
    0 | BGFX_TEXTURE_RT | BGFX_SAMPLER_MIN_POINT | BGFX_SAMPLER_MAG_POINT |
    BGFX_SAMPLER_MIP_POINT | BGFX_SAMPLER_U_CLAMP | BGFX_SAMPLER_V_CLAMP;

bgfx::FrameBufferHandle Context::createOffscreenFramebuffer(
    uint16_t                  width,
    uint16_t                  height,
    bgfx::TextureFormat::Enum colorFormat,
    bgfx::TextureFormat::Enum depthFormat)
{
    bgfx::FrameBufferHandle fbh = BGFX_INVALID_HANDLE;

    // create offscreen framebuffer with explicit textures
    bgfx::TextureHandle fbtextures[2];
    fbtextures[0] = bgfx::createTexture2D(
        uint16_t(width),
        uint16_t(height),
        false,
        1,
        colorFormat,
        kMRTRenderBufferflags);

    fbtextures[1] = bgfx::createTexture2D(
        uint16_t(width),
        uint16_t(height),
        false,
        1,
        depthFormat,
        kMRTRenderBufferflags);

    assert(bgfx::isValid(fbtextures[0]));
    assert(bgfx::isValid(fbtextures[1]));
    // textures are automatically destroyed along the framebuffer
    fbh = bgfx::createFrameBuffer(2, fbtextures, true);
    assert(bgfx::isValid(fbh));

    return fbh;
}

void Context::resetDefaultFramebuffer(
    uint16_t                  width,
    uint16_t                  height,
    bgfx::TextureFormat::Enum colorFormat)
{
    bgfx::SwapChain swapChain;
    swapChain.width       = width;
    swapChain.height      = height;
    swapChain.formatColor = colorFormat;
    bgfx::reset(resetFlags(), &swapChain);
}

bgfx::FrameBufferHandle Context::createFramebufferAndInitView(
    void*                     winId,
    bgfx::ViewId              view,
    uint16_t                  width,
    uint16_t                  height,
    bool                      clear,
    uint32_t                  clearColor,
    float                     clearDepth,
    uint8_t                   clearStencil,
    bgfx::TextureFormat::Enum colorFormat,
    bgfx::TextureFormat::Enum depthFormat)
{
    const bool offscreen = (winId == nullptr);
    const bool defaultWindow =
        (mWindowHandle != nullptr) && (winId == mWindowHandle);

    // TODO: eventually test the behavior with a headless context

    bgfx::FrameBufferHandle fbh = BGFX_INVALID_HANDLE;
    if (defaultWindow) {
        assert(!isHeadless());

        // create onscreen framebuffer
        resetDefaultFramebuffer(width, height, colorFormat);
    }
    else {
        if (offscreen)
            // create offscreen framebuffer
            fbh = createOffscreenFramebuffer(
                width, height, colorFormat, depthFormat);
        else {
            // create framebuffer for the given window
            bgfx::SwapChain swapChain;
            swapChain.nwh                = winId;
            swapChain.width              = width;
            swapChain.height             = height;
            swapChain.formatColor        = colorFormat;
            swapChain.formatDepthStencil = depthFormat;
            fbh                          = bgfx::createFrameBuffer(swapChain);
        }

        assert(bgfx::isValid(fbh));
    }
    // set view on framebuffer even if it must be done every frame
    bgfx::setViewFrameBuffer(view, fbh);

    if (clear) {
        bgfx::setViewClear(
            view,
            BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH | BGFX_CLEAR_STENCIL,
            clearColor,
            clearDepth,
            clearStencil);
    }

    bgfx::setViewRect(view, 0, 0, width, height);
    bgfx::touch(view);

    return fbh;
}

bgfx::FrameBufferHandle Context::createOffscreenFramebufferAndInitView(
    bgfx::ViewId              view,
    uint16_t                  width,
    uint16_t                  height,
    bool                      clear,
    uint32_t                  clearColor,
    float                     clearDepth,
    uint8_t                   clearStencil,
    bgfx::TextureFormat::Enum colorFormat,
    bgfx::TextureFormat::Enum depthFormat)
{
    return createFramebufferAndInitView(
        nullptr,
        view,
        width,
        height,
        clear,
        clearColor,
        clearDepth,
        clearStencil,
        colorFormat,
        depthFormat);
}

FontManager& Context::fontManager()
{
    return *mFontManager;
}

ProgramManager& Context::programManager()
{
    return *mProgramManager;
}

void Context::registerStaticUniform(vcl::Uniform& u)
{
    std::lock_guard<std::mutex> lock(sMutex);
    mStaticUniforms.push_back(std::ref(u));
}

void Context::releaseReadbackAfterFrame(
    std::unique_ptr<detail::ReadFromGPUBuffer> readback)
{
    if (!readback)
        return;

    std::lock_guard<std::mutex> lock(mWaitingResourcesMutex);
    mWaitingReadbacks.push_back(std::move(readback));
}

void Context::releaseViewAfterFrame(
    bgfx::ViewId            viewId,
    bgfx::FrameBufferHandle fbh)
{
    if (!isValidViewId(viewId) && !bgfx::isValid(fbh))
        return;

    std::lock_guard<std::mutex> lock(mWaitingResourcesMutex);
    mWaitingViews.push_back(
        WaitingView {
            viewId,
            fbh,
            mLastFrame,
            mHasLastFrame,
        });
}

uint32_t Context::submitFrame()
{
    const uint32_t frame = bgfx::frame();
    releaseWaitingResources(frame);
    return frame;
}

uint32_t Context::lastFrame() const
{
    std::lock_guard<std::mutex> lock(mWaitingResourcesMutex);
    return mLastFrame;
}

// currentFrame is the last submitted frame
void Context::releaseWaitingResources(uint32_t currentFrame)
{
    std::vector<std::unique_ptr<detail::ReadFromGPUBuffer>> doneReadbacks;
    std::vector<WaitingView>                                doneViews;
    {
        std::lock_guard<std::mutex> lock(mWaitingResourcesMutex);
        mHasLastFrame = true;
        if (currentFrame > mLastFrame)
            mLastFrame = currentFrame;

        if (!mWaitingReadbacks.empty()) {
            std::size_t writeIdx = 0;
            for (std::size_t i = 0; i < mWaitingReadbacks.size(); ++i) {
                auto& r = mWaitingReadbacks[i];
                if (!r || !r->isSubmitted() || r->isAvailable(currentFrame)) {
                    doneReadbacks.push_back(std::move(r));
                }
                else {
                    if (writeIdx != i)
                        mWaitingReadbacks[writeIdx] = std::move(r);
                    ++writeIdx;
                }
            }
            mWaitingReadbacks.resize(writeIdx);
        }

        if (!mWaitingViews.empty()) {
            std::size_t writeIdx = 0;
            for (std::size_t i = 0; i < mWaitingViews.size(); ++i) {
                auto& v = mWaitingViews[i];
                if (!v.hasLastFrame || currentFrame > v.lastFrame) {
                    doneViews.push_back(v);
                }
                else {
                    if (writeIdx != i)
                        mWaitingViews[writeIdx] = v;
                    ++writeIdx;
                }
            }
            mWaitingViews.resize(writeIdx);
        }
    }

    // Completed views and readbacks are cleaned up here, outside
    // mWaitingResourcesMutex.
    for (const auto& v : doneViews) {
        if (isValidViewId(v.viewId)) {
            bgfx::setViewFrameBuffer(v.viewId, BGFX_INVALID_HANDLE);
            releaseViewId(v.viewId);
        }
        if (bgfx::isValid(v.fbh)) {
            bgfx::destroy(v.fbh);
        }
    }
}

Context::Context(
    void*                       windowHandle,
    void*                       displayHandle,
    vcl::NativeWindowHandleType windowType)
{
    if (windowHandle == nullptr) {
        // Headless context: initialized when no window handle is provided
        mIsHeadless = true;
#ifdef __APPLE__
        // bgfx (Metal) needs a surface also without a window: use a
        // CAMetalLayer that is not attached to any window. Unlike a hidden
        // window, it does not need the window server nor the main thread, and
        // it is released in the destructor.
        mWindowHandle = detail::createMetalLayer();
#else
        mWindowHandle  = nullptr;
        mDisplayHandle = displayHandle;
#ifdef __linux__
        if (mDisplayHandle == nullptr) {
            mDisplayHandle = vcl::getDisplayId();
        }
#endif
#endif
    }
    else {
#ifdef __linux__
        assert(displayHandle != nullptr);
#endif
        mWindowHandle  = windowHandle;
        mDisplayHandle = displayHandle;
    }
#ifdef __APPLE__
    bgfx::renderFrame(); // needed for macos
#endif                   // __APPLE__

    bgfx::Init init;
    init.swapChain.nwh = mWindowHandle;
    init.type          = sRenderType;
    init.swapChain.ndt = mDisplayHandle;
    switch (windowType) {
    case vcl::NativeWindowHandleType::WAYLAND:
        init.platformData.type = bgfx::NativeWindowHandleType::Wayland;
        break;
    case vcl::NativeWindowHandleType::DEFAULT:
    default:
        init.platformData.type = bgfx::NativeWindowHandleType::Default;
        break;
    }
    if (mIsHeadless) {
#ifdef __APPLE__
        init.swapChain.width  = 1;
        init.swapChain.height = 1;
#else
        init.swapChain.width  = 0;
        init.swapChain.height = 0;
#endif
    }
    else {
        init.swapChain.width  = 1;
        init.swapChain.height = 1;
    }
    init.reset    = resetFlags();
    init.callback = &mCallBack;
    bgfx::init(init);

    // insert view ids in the stack, except the reserved one
    uint mv = bgfx::getCaps()->limits.maxViews;

    static_assert(RESOURCE_VIEW_ID == 0);
    for (bgfx::ViewId viewId = RESOURCE_VIEW_ID + 1; viewId < mv; viewId++) {
        mViewSet.insert(viewId);
    }

    // font manager must be created after bgfx::init
    mFontManager    = new FontManager();
    mProgramManager = new ProgramManager(bgfx::getCaps()->rendererType);

    // a white pixel, and a white pixel for each face
    std::array<uint32_t, 6> white;
    white.fill(0xFFFFFFFF);
    mEmptyTexture = bgfx::createTexture2D(
        1,
        1,
        false,
        1,
        bgfx::TextureFormat::RGBA8,
        BGFX_TEXTURE_NONE,
        bgfx::copy(white.data(), sizeof(uint32_t)));
    mEmptyCubemap = bgfx::createTextureCube(
        1,
        false,
        1,
        bgfx::TextureFormat::RGBA8,
        BGFX_TEXTURE_NONE,
        bgfx::copy(white.data(), sizeof(white)));

    sRenderType = bgfx::getCaps()->rendererType;
}

Context::~Context()
{
    if (!mWaitingReadbacks.empty()) {
        // Wait for bgfx's render thread to complete the waiting GPU readbacks
        // before freeing their CPU buffers and GPU handles.
        bgfx::frame();
        bgfx::frame();
        mWaitingReadbacks.clear();
    }
    for (const auto& v : mWaitingViews) {
        if (isValidViewId(v.viewId)) {
            bgfx::setViewFrameBuffer(v.viewId, BGFX_INVALID_HANDLE);
            releaseViewId(v.viewId);
        }
        if (bgfx::isValid(v.fbh)) {
            bgfx::destroy(v.fbh);
        }
    }
    mWaitingViews.clear();
    delete mFontManager;
    delete mProgramManager;
    bgfx::destroy(mEmptyTexture);
    bgfx::destroy(mEmptyCubemap);
    for (auto& uRef : mStaticUniforms) {
        uRef.get().destroy();
    }
    mStaticUniforms.clear();
    bgfx::shutdown();
#ifdef __APPLE__
    if (mIsHeadless) {
        // bgfx released its own reference to the layer in shutdown()
        detail::releaseMetalLayer(mWindowHandle);
        mWindowHandle = nullptr;
    }
#endif // __APPLE__
}

Context& Context::instance(
    void*                       windowHandle,
    void*                       displayHandle,
    vcl::NativeWindowHandleType windowType)
{
    Context* ctx = sInstancePtr.load();
    if (ctx == nullptr) {
        Context::init(windowHandle, displayHandle, windowType);
        ctx = sInstancePtr.load();
    }
    return *ctx;
}

} // namespace vcl
