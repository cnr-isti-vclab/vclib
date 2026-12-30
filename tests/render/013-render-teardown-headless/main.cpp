// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#include "get_drawable_mesh.h"

#include <vclib/bgfx/buffers.h>
#include <vclib/bgfx/context.h>
#include <vclib/bgfx/primitives/lines.h>
#include <vclib/bgfx/primitives/points.h>
#include <vclib/bgfx/read_from_gpu_buffer.h>
#include <vclib/bgfx/drawers/text_drawer.h>
#include <vclib/render/application.h>
#include <vclib/render/canvas.h>
#include <vclib/render/drawable/drawable_mesh.h>
#include <vclib/render/drawers/plain_drawer.h>
#include <vclib/render/drawers/viewer_drawer.h>
#include <vclib/render/headless_manager.h>
#include <vclib/render/headless_mesh_viewer.h>
#include <vclib/render/mesh_viewer.h>
#include <vclib/render/render_app.h>

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

// Creating a RawBuffer before bgfx has ever been initialized must initialize
// the context before calling bgfx::makeRef, and destroying it after shutdown
// must neither crash nor recreate the context.
TEST_CASE("RawBuffer cold-start creation initializes context")
{
    REQUIRE_FALSE(vcl::Context::isInitialized());

    static constexpr std::array<float, 4> data = {1.0f, 2.0f, 3.0f, 4.0f};
    std::optional<vcl::RawBuffer>         rawBuf;
    {
        vcl::HeadlessApplication app;
        REQUIRE_FALSE(vcl::Context::isInitialized());

        rawBuf.emplace();
        rawBuf->create(data.data(), data.size(), vcl::PrimitiveType::FLOAT);
        REQUIRE(vcl::Context::isInitialized());
        REQUIRE(rawBuf->isValid());
    }
    REQUIRE_FALSE(vcl::Context::isInitialized());

    rawBuf.reset();
    REQUIRE_FALSE(vcl::Context::isInitialized());
}

// ComputeBuffer tracks compute read/write capabilities across creation and
// move-conversion, ReadFromGPUBuffer and primitives reject non-readable
// buffers, and zero-byte RawBuffer uploads invoke releaseFn without leaking.
TEST_CASE("ComputeBuffer access tracking and validation")
{
    static constexpr std::array<uint32_t, 4> data = {1u, 2u, 3u, 4u};
    static constexpr std::array<float, 3>    pos  = {0.0f, 0.0f, 0.0f};

    vcl::HeadlessApplication app;

    vcl::RawBuffer readBuf;
    readBuf.create(
        data.data(), data.size(), vcl::PrimitiveType::UINT, bgfx::Access::Read);
    REQUIRE(readBuf.canComputeRead());
    REQUIRE_FALSE(readBuf.canComputeWrite());
    REQUIRE(readBuf.supportsComputeAccess(bgfx::Access::Read));
    REQUIRE_FALSE(readBuf.supportsComputeAccess(bgfx::Access::Write));

    vcl::RawBuffer writeBuf;
    writeBuf.create(
        data.data(),
        data.size(),
        vcl::PrimitiveType::UINT,
        bgfx::Access::Write);
    REQUIRE_FALSE(writeBuf.canComputeRead());
    REQUIRE(writeBuf.canComputeWrite());

    vcl::DynamicIndexBuffer dynIdxBuf;
    dynIdxBuf.create(4); // default BGFX_BUFFER_NONE: not compute-readable
    REQUIRE(dynIdxBuf.isValid());
    REQUIRE_FALSE(dynIdxBuf.canComputeRead());

    vcl::detail::ReadFromGPUBuffer readback(16);
    REQUIRE(readback.submit(dynIdxBuf, 4, 32, nullptr) == 0);
    REQUIRE(readback.submit(writeBuf, 4, 32, nullptr) == 0);

    // Primitives reject valid but non-readable buffers before submitting draw
    vcl::Points badPoints(1, dynIdxBuf);
    REQUIRE_FALSE(badPoints.hasPositions());
    REQUIRE_THROWS_AS(badPoints.draw(0), std::runtime_error);
    REQUIRE_THROWS_AS(badPoints.drawId(0, 1), std::runtime_error);

    // Referenced buffer recreated without BGFX_BUFFER_COMPUTE_READ is detected
    vcl::RawBuffer refPos;
    refPos.create(pos.data(), pos.size(), vcl::PrimitiveType::FLOAT);
    vcl::Points refPoints(1, refPos);
    REQUIRE(refPoints.hasPositions());
    refPos.create(
        pos.data(), pos.size(), vcl::PrimitiveType::FLOAT, bgfx::Access::Write);
    REQUIRE_FALSE(refPoints.hasPositions());
    refPoints.setVertices(1, refPos);
    REQUIRE_THROWS_AS(refPoints.draw(0), std::runtime_error);

    // Zero-byte upload (e.g. PrimitiveType::NONE) invokes releaseFn and stays
    // invalid without calling bgfx::makeRef
    bool released = false;
    auto relFn    = [](void* ptr, void*) { *static_cast<bool*>(ptr) = true; };
    vcl::RawBuffer emptyBuf;
    emptyBuf.create(
        &released, 4, vcl::PrimitiveType::NONE, bgfx::Access::Read, relFn);
    REQUIRE(released);
    REQUIRE_FALSE(emptyBuf.isValid());

    // Misaligned or oversized (> UINT32_MAX bytes) uploads invoke releaseFn
    // and throw std::invalid_argument instead of truncating in Release
    released = false;
    REQUIRE_THROWS_AS(
        emptyBuf.create(
            &released,
            3,
            vcl::PrimitiveType::UCHAR,
            bgfx::Access::Read,
            relFn),
        std::invalid_argument);
    REQUIRE(released);
    REQUIRE_FALSE(emptyBuf.isValid());

    released = false;
    REQUIRE_THROWS_AS(
        emptyBuf.create(
            &released,
            0x40000001u,
            vcl::PrimitiveType::UINT,
            bgfx::Access::Read,
            relFn),
        std::invalid_argument);
    REQUIRE(released);
    REQUIRE_FALSE(emptyBuf.isValid());

    // Move-conversion preserves compute capability and clears moved-from state
    vcl::VertexBuffer vb;
    vb.create(
        data.data(),
        1,
        bgfx::Attrib::Position,
        4,
        vcl::PrimitiveType::FLOAT);
    REQUIRE(vb.canComputeRead());
    vcl::RawBuffer movedFromVb(std::move(vb));
    REQUIRE_FALSE(vb.isValid());
    REQUIRE_FALSE(vb.canComputeRead());
    REQUIRE(movedFromVb.isValid());
    REQUIRE(movedFromVb.canComputeRead());
}

// Render objects can be created before any viewer, and destroyed before or
// after the application that shuts down the context.
TEST_CASE("Render objects outlive the application")
{
    std::optional<vcl::DrawableMesh<vcl::TriMesh>> mesh;
    std::optional<vcl::HeadlessMeshViewer>         viewer;
    {
        vcl::HeadlessApplication app;

        // no viewer yet: the context is created when the GPU data is uploaded
        mesh.emplace(getDrawableMesh<vcl::TriMesh>("bimba.obj"));
        REQUIRE(vcl::Context::isInitialized());

        viewer.emplace("Render teardown", 320, 240);
        vcl::pushDefaultEditors(*viewer);
        viewer->pushDrawableObject(*mesh);
        viewer->fitScene();
        REQUIRE_FALSE(viewer->screenshot().isNull());
    }
    REQUIRE_FALSE(vcl::Context::isInitialized());

    // destroying them must neither crash nor create a new context
    viewer.reset();
    mesh.reset();
    REQUIRE_FALSE(vcl::Context::isInitialized());

    // a new application renders again from scratch
    vcl::HeadlessApplication app;
    vcl::HeadlessMeshViewer  other("Render teardown", 320, 240);
    other.pushDrawableObject(getDrawableMesh<vcl::TriMesh>("bimba.obj"));
    other.fitScene();
    REQUIRE_FALSE(other.screenshot().isNull());
}

// written by the probe, read after its destruction
struct Lifecycle
{
    unsigned               inits  = 0;
    unsigned               closes = 0;
    vcl::Point2<vcl::uint> sizeAtClose;
};

Lifecycle lifecycle;

template<typename App>
class LifecycleProbe : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override { ++lifecycle.inits; }

    void onClose() override
    {
        ++lifecycle.closes;
        // the RenderApp is alive when its drawers are closed
        lifecycle.sizeAtClose = App::DRW::canvasSize(derived());
    }
};

using ProbeViewer = vcl::RenderApp<
    vcl::HeadlessManager,
    vcl::Canvas,
    vcl::ViewerDrawer,
    vcl::TextDrawer,
    LifecycleProbe>;

// The drawers are initialized once, when the viewer is created, and closed
// once, when it is destroyed, while the viewer is alive; also after the
// application has shut down the context.
TEST_CASE("Drawers are initialized and closed once")
{
    SECTION("Destroyed before the application")
    {
        vcl::HeadlessApplication app;
        lifecycle = {};
        {
            ProbeViewer viewer("Lifecycle", 320, 240);
            REQUIRE(lifecycle.inits == 1);
            viewer.show(); // renders a frame
            REQUIRE(lifecycle.closes == 0);
        }
        REQUIRE(lifecycle.inits == 1);
        REQUIRE(lifecycle.closes == 1);
        REQUIRE(lifecycle.sizeAtClose == vcl::Point2<vcl::uint>(320, 240));
    }

    SECTION("Destroyed after the application")
    {
        lifecycle = {};
        std::optional<ProbeViewer> viewer;
        {
            vcl::HeadlessApplication app;
            viewer.emplace("Lifecycle", 320, 240);
            viewer->show(); // renders a frame
        }
        viewer.reset();
        REQUIRE_FALSE(vcl::Context::isInitialized());
        REQUIRE(lifecycle.inits == 1);
        REQUIRE(lifecycle.closes == 1);
    }
}

// the initializations, resizes and closes of the probes below, in order
std::vector<std::string> events;

template<typename App>
class CanvasProbe : public vcl::Canvas<App>
{
    using Base = vcl::Canvas<App>;

public:
    using Base::Base;

    void onInit()
    {
        Base::onInit();
        events.push_back("init canvas");
    }

    void onResize(vcl::uint width, vcl::uint height)
    {
        events.push_back("resize canvas");
        Base::onResize(width, height);
    }

    void onClose()
    {
        events.push_back("close canvas");
        Base::onClose();
    }
};

template<typename App>
class DrawerProbe : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override { events.push_back("init drawer"); }

    void onClose() override { events.push_back("close drawer"); }
};

template<typename App>
class ThrowingDrawer : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override { throw std::runtime_error("onInit"); }

    void onClose() override { events.push_back("close throwing drawer"); }
};

using ThrowingViewer = vcl::
    RenderApp<vcl::HeadlessManager, CanvasProbe, DrawerProbe, ThrowingDrawer>;

// When an onInit throws, the drawers initialized before it are closed, in
// reverse order, then the canvas, and the exception propagates.
TEST_CASE("A throwing onInit closes what was initialized")
{
    vcl::HeadlessApplication app;
    events.clear();
    REQUIRE_THROWS_AS(ThrowingViewer("Throwing", 320, 240), std::runtime_error);
    const std::vector<std::string> expected = {
        "init canvas", "init drawer", "close drawer", "close canvas"};
    REQUIRE(events == expected);
}

// a drawer that resizes the window during its initialization
template<typename App>
class ResizingDrawer : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override
    {
        events.push_back("init resizing drawer");
        derived()->resize(640, 480);
    }

    void onClose() override { events.push_back("close resizing drawer"); }
};

template<typename App>
class ThrowingResizeDrawer : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onInit(vcl::uint) override { events.push_back("init drawer"); }

    void onResize(vcl::uint, vcl::uint) override
    {
        throw std::runtime_error("onResize");
    }

    void onClose() override { events.push_back("close drawer"); }
};

using ResizeThrowingViewer = vcl::RenderApp<
    vcl::HeadlessManager,
    CanvasProbe,
    ResizingDrawer,
    ThrowingResizeDrawer>;

// The drawers receive a resize received during the initialization right after
// it, in the constructor: if that throws, all the drawers are closed, in
// reverse order, then the canvas, and the exception propagates.
TEST_CASE("A throwing first resize closes what was initialized")
{
    vcl::HeadlessApplication app;
    events.clear();
    REQUIRE_THROWS_AS(
        ResizeThrowingViewer("Throwing", 320, 240), std::runtime_error);
    const std::vector<std::string> expected = {
        "init canvas",
        "init resizing drawer",
        "resize canvas",
        "init drawer",
        "close drawer",
        "close resizing drawer",
        "close canvas"};
    REQUIRE(events == expected);
}

// A headless window manager that defers the initialization, like the Qt ones
// with OpenGL 2: it initializes when told.
template<typename App>
class DeferredManager : public vcl::HeadlessManager<App>
{
public:
    static constexpr bool DEFER_RENDER_INIT = true;

    using vcl::HeadlessManager<App>::HeadlessManager;

    void initialize() { App::WM::init(app()); }

    void resize(vcl::uint width, vcl::uint height)
    {
        App::WM::resize(app(), width, height);
    }

    void paint() { App::WM::paint(app()); }

    void close() { App::WM::close(app()); }

private:
    App* app() { return static_cast<App*>(this); }
};

template<typename App>
class ResizeProbe : public vcl::PlainDrawer<App>
{
protected:
    using vcl::PlainDrawer<App>::derived;

public:
    vcl::Point2<vcl::uint> drawerSize;
    unsigned               resizes = 0;

    // the sizes of the drawer and of the canvas at the first draw
    vcl::Point2<vcl::uint> drawerSizeAtDraw;
    vcl::Point2<vcl::uint> canvasSizeAtDraw;

    ResizeProbe() = default;

    ResizeProbe(vcl::uint width, vcl::uint height) :
            vcl::PlainDrawer<App>(width, height), drawerSize(width, height)
    {
    }

    void onResize(vcl::uint width, vcl::uint height) override
    {
        drawerSize = {width, height};
        ++resizes;
    }

    void onDraw(vcl::uint) override
    {
        if (canvasSizeAtDraw == vcl::Point2<vcl::uint>()) {
            drawerSizeAtDraw = drawerSize;
            canvasSizeAtDraw = App::DRW::canvasSize(derived());
        }
    }
};

using DeferredViewer = vcl::
    RenderApp<DeferredManager, vcl::Canvas, vcl::ViewerDrawer, ResizeProbe>;

// With a deferred initialization, the drawers receive the last resize before
// it right after it, before the first paint.
TEST_CASE("A resize before the initialization reaches the drawers")
{
    vcl::HeadlessApplication app;
    DeferredViewer           viewer("Deferred", 120, 80);
    viewer.resize(320, 240);
    viewer.resize(640, 480);
    REQUIRE(viewer.resizes == 0);

    viewer.initialize();
    REQUIRE(viewer.resizes == 1);
    viewer.paint();
    REQUIRE(viewer.canvasSizeAtDraw == vcl::Point2<vcl::uint>(640, 480));
    REQUIRE(viewer.drawerSizeAtDraw == vcl::Point2<vcl::uint>(640, 480));

    // without resizes before the initialization, the drawers receive none
    DeferredViewer other("Deferred", 120, 80);
    other.initialize();
    REQUIRE(other.resizes == 0);
}

using DeferredProbeViewer =
    vcl::RenderApp<DeferredManager, CanvasProbe, DrawerProbe>;

// A window closed before the initialization is never initialized: the
// following calls of the window manager are ignored.
TEST_CASE("A window closed before the initialization is never initialized")
{
    vcl::HeadlessApplication app;
    events.clear();
    {
        DeferredProbeViewer viewer("Closed early", 320, 240);
        viewer.close();
        viewer.resize(640, 480);
        viewer.initialize();
    }
    REQUIRE(events.empty());
}

using DeferredThrowingViewer =
    vcl::RenderApp<DeferredManager, CanvasProbe, DrawerProbe, ThrowingDrawer>;

// After an onInit has thrown, the calls of the window manager are ignored: the
// canvas is neither resized after its close nor initialized again.
TEST_CASE("A failed initialization closes the viewer")
{
    vcl::HeadlessApplication app;
    DeferredThrowingViewer   viewer("Throwing", 320, 240);
    events.clear();
    REQUIRE_THROWS_AS(viewer.initialize(), std::runtime_error);
    const std::vector<std::string> expected = {
        "init canvas", "init drawer", "close drawer", "close canvas"};
    REQUIRE(events == expected);

    events.clear();
    viewer.resize(640, 480);
    viewer.initialize();
    REQUIRE(events.empty());
}

template<typename App>
class RuntimeErrorOnClose : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onClose() override
    {
        events.push_back("close runtime error drawer");
        throw std::runtime_error("onClose");
    }
};

template<typename App>
class LogicErrorOnClose : public vcl::PlainDrawer<App>
{
public:
    using vcl::PlainDrawer<App>::PlainDrawer;

    void onClose() override
    {
        events.push_back("close logic error drawer");
        throw std::logic_error("onClose");
    }
};

using ThrowingCloseViewer = vcl::RenderApp<
    DeferredManager,
    CanvasProbe,
    LogicErrorOnClose,
    DrawerProbe,
    RuntimeErrorOnClose>;

// When an onClose throws, the other drawers and the canvas are closed all the
// same, then the first exception propagates.
TEST_CASE("A throwing onClose closes the others")
{
    vcl::HeadlessApplication app;
    events.clear();
    {
        ThrowingCloseViewer viewer("Throwing", 320, 240);
        viewer.initialize();
        events.clear();
        REQUIRE_THROWS_AS(viewer.close(), std::runtime_error);
    }
    const std::vector<std::string> expected = {
        "close runtime error drawer",
        "close drawer",
        "close logic error drawer",
        "close canvas"};
    REQUIRE(events == expected);
}
