// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_GCODE_LOAD_H
#define VCL_IO_GCODE_LOAD_H

#include "detail/arc.h"
#include "detail/comments.h"
#include "detail/zip.h"
#include "settings.h"

#include <vclib/io/exceptions.h>
#include <vclib/io/file_format.h>
#include <vclib/io/file_info.h>
#include <vclib/io/read.h>

#include <vclib/space/core/toolpath.h>

#include <cmath>
#include <istream>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace vcl {

namespace detail {

struct GCodeMoveParams
{
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    double e = 0.0;
    double f = 0.0;
    double i = 0.0;
    double j = 0.0;
    double r = 0.0;
    double p = 0.0;

    bool hasX = false;
    bool hasY = false;
    bool hasZ = false;
    bool hasE = false;
    bool hasF = false;
    bool hasI = false;
    bool hasJ = false;
    bool hasR = false;
    bool hasP = false;
};

inline GCodeMoveParams parseGCodeMoveParams(
    std::string_view rest,
    bool             allowBareAxisFlags = false)
{
    GCodeMoveParams p;
    while (!rest.empty()) {
        std::string_view tok = nextToken(rest);
        if (tok.empty())
            break;

        const char             axis   = toUpper(tok.front());
        const std::string_view numStr = tok.substr(1);

        double val    = 0.0;
        bool   parsed = false;
        if (numStr.empty()) {
            parsed = allowBareAxisFlags;
        }
        else {
            parsed = parseNumber(numStr, val);
        }

        if (!parsed)
            continue;

        switch (axis) {
        case 'X':
            p.x    = val;
            p.hasX = true;
            break;
        case 'Y':
            p.y    = val;
            p.hasY = true;
            break;
        case 'Z':
            p.z    = val;
            p.hasZ = true;
            break;
        case 'E':
            p.e    = val;
            p.hasE = true;
            break;
        case 'F':
            p.f    = val;
            p.hasF = true;
            break;
        case 'I':
            p.i    = val;
            p.hasI = true;
            break;
        case 'J':
            p.j    = val;
            p.hasJ = true;
            break;
        case 'R':
            p.r    = val;
            p.hasR = true;
            break;
        case 'P':
            p.p    = val;
            p.hasP = true;
            break;
        default: break;
        }
    }
    return p;
}

template<typename Scalar>
struct GCodeParserState
{
    Point3<Scalar> pos                     = Point3<Scalar>(0, 0, 0);
    double         e                       = 0.0;
    float          feedrate                = 0.0f;
    float          lineWidth               = 0.42f;
    float          layerHeight             = 0.20f;
    bool           absoluteXYZ             = true; // G90 default
    bool           absoluteE               = true; // M82 default (M83 sets false)
    bool           hasExtruded             = false;
    Scalar         lastExtrusionZ          = 0;
    uint32_t       currentLayer            = 0;
    bool           layerOpen               = false;
    bool           pendingLayerChange      = false;
    bool           hasPendingLayerZ        = false;
    Scalar         pendingLayerZ           = 0;
    bool           sawExecutableBlockStart = false;
    bool           inStartBlock            = false;
    bool           inEndBlock              = false;
    typename Toolpath<Scalar>::FeatureType feature =
        Toolpath<Scalar>::FeatureType::UNKNOWN;
    uint8_t filamentId = 0;
    bool    isWipe     = false;

    explicit GCodeParserState(const GCodeLoadSettings& settings) :
            lineWidth(settings.defaultLineWidth),
            layerHeight(settings.defaultLayerHeight)
    {
    }
};

template<ToolpathConcept ToolpathType>
void emitGCodeLinearMove(
    ToolpathType&                                     tp,
    GCodeParserState<typename ToolpathType::ScalarType>& state,
    const Point3<typename ToolpathType::ScalarType>&  nextPos,
    double                                            deltaE,
    const GCodeLoadSettings&                          settings)
{
    using Scalar      = typename ToolpathType::ScalarType;
    using FeatureType = typename ToolpathType::FeatureType;
    using SegmentType = typename ToolpathType::Segment;

    constexpr double POS_EPS_SQ = 1e-12;
    constexpr double E_EPS      = 1e-7;
    constexpr Scalar Z_EPS      = static_cast<Scalar>(1e-4);

    const double sqDist =
        static_cast<double>((nextPos - state.pos).squaredNorm());
    if (sqDist <= POS_EPS_SQ)
        return;

    if (!settings.includeStartEndBlocks &&
        (state.inStartBlock || state.inEndBlock)) {
        return;
    }

    const bool isExtrusion = deltaE > E_EPS;
    if (isExtrusion) {
        const Scalar layerZ =
            state.hasPendingLayerZ ? state.pendingLayerZ : nextPos.z();
        if (!state.layerOpen || state.pendingLayerChange) {
            state.currentLayer =
                tp.beginLayer(layerZ, static_cast<Scalar>(state.layerHeight));
            state.layerOpen          = true;
            state.pendingLayerChange = false;
            state.hasPendingLayerZ   = false;
        }
        else if (
            state.hasExtruded &&
            std::abs(nextPos.z() - state.lastExtrusionZ) > Z_EPS) {
            state.currentLayer = tp.beginLayer(
                nextPos.z(), static_cast<Scalar>(state.layerHeight));
        }

        state.hasExtruded    = true;
        state.lastExtrusionZ = nextPos.z();

        SegmentType seg;
        seg.p0         = state.pos;
        seg.p1         = nextPos;
        seg.width      = state.lineWidth;
        seg.height     = state.layerHeight;
        seg.feedrate   = state.feedrate;
        seg.layerIndex = state.currentLayer;
        seg.feature    = state.feature;
        seg.filamentId = state.filamentId;
        seg.isWipe     = state.isWipe;
        tp.pushSegment(seg);
    }
    else if (settings.includeTravel) {
        const Scalar layerZ =
            state.hasPendingLayerZ ? state.pendingLayerZ : nextPos.z();
        if (!state.layerOpen || state.pendingLayerChange) {
            state.currentLayer =
                tp.beginLayer(layerZ, static_cast<Scalar>(state.layerHeight));
            state.layerOpen          = true;
            state.pendingLayerChange = false;
            state.hasPendingLayerZ   = false;
            state.lastExtrusionZ     = layerZ;
        }

        SegmentType seg;
        seg.p0         = state.pos;
        seg.p1         = nextPos;
        seg.width      = 0.0f;
        seg.height     = 0.0f;
        seg.feedrate   = state.feedrate;
        seg.layerIndex = state.currentLayer;
        seg.feature    = FeatureType::TRAVEL;
        seg.filamentId = state.filamentId;
        seg.isWipe     = state.isWipe;
        tp.pushSegment(seg);
    }
}

template<ToolpathConcept ToolpathType>
void processGCodeLine(
    ToolpathType&                                     tp,
    GCodeParserState<typename ToolpathType::ScalarType>& state,
    std::string_view                                  rawLine,
    const GCodeLoadSettings&                          settings)
{
    using Scalar = typename ToolpathType::ScalarType;

    // Split code and comment at ';'
    std::string_view code    = rawLine;
    std::string_view comment = {};
    if (const std::size_t semi = rawLine.find(';');
        semi != std::string_view::npos) {
        code    = rawLine.substr(0, semi);
        comment = rawLine.substr(semi + 1);
    }

    if (!comment.empty()) {
        processGCodeComment(tp, state, comment);
    }

    // Strip optional trailing checksum '*<digits>'
    if (const std::size_t star = code.find('*');
        star != std::string_view::npos) {
        code = code.substr(0, star);
    }

    code = trim(code);
    if (code.empty())
        return;

    // Parse first token, skipping optional line-number prefix 'N<digits>'
    std::string_view cmdTok = nextToken(code);
    if (!cmdTok.empty() && toUpper(cmdTok.front()) == 'N') {
        cmdTok = nextToken(code);
    }
    if (cmdTok.size() < 2)
        return;

    const char       cmdLetter  = toUpper(cmdTok.front());
    std::string_view codePart   = cmdTok.substr(1);
    bool             hasSubCode = false;
    if (const std::size_t dot = codePart.find('.');
        dot != std::string_view::npos) {
        hasSubCode = true;
        codePart   = codePart.substr(0, dot);
    }

    int cmdCode = -1;
    if (!parseNumber(codePart, cmdCode))
        return;

    if (cmdLetter == 'G') {
        switch (cmdCode) {
        case 0:
        case 1:
        case 2:
        case 3: {
            const GCodeMoveParams p = parseGCodeMoveParams(code);
            if (p.hasF && p.f > 0.0) {
                state.feedrate = static_cast<float>(p.f);
            }

            Point3<Scalar> nextPos = state.pos;
            if (state.absoluteXYZ) {
                if (p.hasX)
                    nextPos.x() = static_cast<Scalar>(p.x);
                if (p.hasY)
                    nextPos.y() = static_cast<Scalar>(p.y);
                if (p.hasZ)
                    nextPos.z() = static_cast<Scalar>(p.z);
            }
            else {
                if (p.hasX)
                    nextPos.x() += static_cast<Scalar>(p.x);
                if (p.hasY)
                    nextPos.y() += static_cast<Scalar>(p.y);
                if (p.hasZ)
                    nextPos.z() += static_cast<Scalar>(p.z);
            }

            double deltaE = 0.0;
            double nextE  = state.e;
            if (p.hasE) {
                if (state.absoluteE) {
                    deltaE = p.e - state.e;
                    nextE  = p.e;
                }
                else {
                    deltaE = p.e;
                    nextE  = state.e + p.e;
                }
            }

            if (cmdCode == 0 || cmdCode == 1) {
                emitGCodeLinearMove(tp, state, nextPos, deltaE, settings);
            }
            else {
                const bool suppressed =
                    (!settings.includeStartEndBlocks &&
                     (state.inStartBlock || state.inEndBlock)) ||
                    (deltaE <= 1e-7 && !settings.includeTravel);

                if (!suppressed) {
                    const Point3<Scalar> startPos = state.pos;
                    tessellateGCodeArc(
                        startPos,
                        nextPos,
                        p,
                        cmdCode == 2,
                        deltaE,
                        settings,
                        [&](const Point3<Scalar>& stepPos, double stepDeltaE) {
                            emitGCodeLinearMove(
                                tp, state, stepPos, stepDeltaE, settings);
                            state.pos = stepPos;
                        });
                }
            }

            state.pos = nextPos;
            state.e   = nextE;
            break;
        }
        case 28: {
            const GCodeMoveParams p = parseGCodeMoveParams(code, true);
            const bool            anyAxis = p.hasX || p.hasY || p.hasZ;
            if (!anyAxis || p.hasX)
                state.pos.x() = 0;
            if (!anyAxis || p.hasY)
                state.pos.y() = 0;
            if (!anyAxis || p.hasZ)
                state.pos.z() = 0;
            break;
        }
        case 90: state.absoluteXYZ = true; break;
        case 91: state.absoluteXYZ = false; break;
        case 92: {
            const GCodeMoveParams p = parseGCodeMoveParams(code);
            const bool anyAxis      = p.hasX || p.hasY || p.hasZ || p.hasE;
            if (!anyAxis) {
                state.pos = Point3<Scalar>(0, 0, 0);
                state.e   = 0.0;
            }
            else {
                if (p.hasX)
                    state.pos.x() = static_cast<Scalar>(p.x);
                if (p.hasY)
                    state.pos.y() = static_cast<Scalar>(p.y);
                if (p.hasZ)
                    state.pos.z() = static_cast<Scalar>(p.z);
                if (p.hasE)
                    state.e = p.e;
            }
            break;
        }
        default: break;
        }
    }
    else if (cmdLetter == 'M') {
        switch (cmdCode) {
        case 82: state.absoluteE = true; break;
        case 83: state.absoluteE = false; break;
        case 620: {
            // Bambu Lab AMS filament selection: M620 S<slot>[A|B]
            // Ignore subcodes (M620.1, M620.10, ...) and unload sentinel S255.
            if (!hasSubCode) {
                while (!code.empty()) {
                    const std::string_view tok = nextToken(code);
                    if (tok.size() >= 2 && toUpper(tok.front()) == 'S') {
                        std::string_view numPart = tok.substr(1);
                        while (!numPart.empty() &&
                               ((numPart.back() >= 'A' &&
                                 numPart.back() <= 'Z') ||
                                (numPart.back() >= 'a' &&
                                 numPart.back() <= 'z'))) {
                            numPart.remove_suffix(1);
                        }
                        int slot = -1;
                        if (parseNumber(numPart, slot) && slot >= 0 &&
                            slot < 255) {
                            state.filamentId = static_cast<uint8_t>(slot);
                        }
                        break;
                    }
                }
            }
            break;
        }
        default: break;
        }
    }
    else if (cmdLetter == 'T' && !hasSubCode) {
        if (cmdCode >= 0 && cmdCode < 255) {
            state.filamentId = static_cast<uint8_t>(cmdCode);
        }
    }
}

} // namespace detail

/**
 * @brief Returns the FileFormat descriptor for plain G-code files.
 */
constexpr FileFormat gcodeFileFormat()
{
    return FileFormat(
        std::vector<std::string> {"gcode", "gco", "g"}, "G-Code Toolpath");
}

/**
 * @brief Returns the FileFormat descriptor for 3MF packages containing embedded
 * G-code (e.g. `.gcode.3mf`).
 */
constexpr FileFormat gcode3mfFileFormat()
{
    return FileFormat(
        std::vector<std::string> {"3mf"}, "3D Manufacturing Format");
}

/**
 * @brief Returns the set of file formats supported for loading G-code
 * toolpaths.
 */
inline std::set<FileFormat> loadGCodeFormats()
{
    std::set<FileFormat> ff;
    ff.insert(gcodeFileFormat());
#ifdef VCLIB_WITH_MINIZ
    ff.insert(gcode3mfFileFormat());
#endif
    return ff;
}

namespace detail {

template<ToolpathConcept ToolpathType, LoggerConcept LogType>
void loadGCodeFromView(
    ToolpathType&            tp,
    std::string_view         content,
    const GCodeLoadSettings& settings,
    LogType&                 log)
{
    using Scalar = typename ToolpathType::ScalarType;

    tp.clear();
    GCodeParserState<Scalar> state(settings);

    log.startProgress("Loading G-code", 100);
    std::size_t pos = 0;
    while (pos < content.size()) {
        const std::size_t      nl = content.find('\n', pos);
        const std::string_view line =
            (nl == std::string_view::npos) ?
                content.substr(pos) :
                content.substr(pos, nl - pos);
        processGCodeLine(tp, state, line, settings);
        if (nl == std::string_view::npos)
            break;
        pos = nl + 1;
    }
    tp.endLayer();
    log.endProgress();
}

} // namespace detail

/**
 * @brief Loads a G-code toolpath from an input stream.
 *
 * @tparam ToolpathType: The Toolpath type to populate.
 * @tparam LogType: The logger type.
 *
 * @param[out] tp: The toolpath object to populate (cleared before loading).
 * @param[in] stream: Input stream containing G-code text.
 * @param[in] settings: Settings controlling G-code parsing.
 * @param[in,out] log: Logger used for progress/messages.
 */
template<ToolpathConcept ToolpathType, LoggerConcept LogType = NullLogger>
void loadGCode(
    ToolpathType&            tp,
    std::istream&            stream,
    const GCodeLoadSettings& settings = GCodeLoadSettings(),
    LogType&                 log      = nullLogger)
{
    using Scalar = typename ToolpathType::ScalarType;

    tp.clear();
    detail::GCodeParserState<Scalar> state(settings);

    std::string line;
    log.startProgress("Loading G-code", 100);
    while (std::getline(stream, line)) {
        detail::processGCodeLine(tp, state, line, settings);
    }
    tp.endLayer();
    log.endProgress();
}

/**
 * @brief Loads and returns a G-code toolpath from an input stream.
 */
template<
    ToolpathConcept ToolpathType = Toolpathf,
    LoggerConcept   LogType      = NullLogger>
ToolpathType loadGCode(
    std::istream&            stream,
    const GCodeLoadSettings& settings = GCodeLoadSettings(),
    LogType&                 log      = nullLogger)
{
    ToolpathType tp;
    loadGCode(tp, stream, settings, log);
    return tp;
}

/**
 * @brief Loads a G-code toolpath from a file (`.gcode`, `.gco`, `.g`, or
 * `.3mf`/`.gcode.3mf` when built with miniz).
 *
 * @throws UnknownFileFormatException if the file extension is not supported.
 * @throws CannotOpenFileException if the file cannot be opened.
 * @throws MalformedFileException if a `.3mf` archive is invalid or contains no
 * matching G-code entry.
 */
template<ToolpathConcept ToolpathType, LoggerConcept LogType = NullLogger>
void loadGCode(
    ToolpathType&            tp,
    const std::string&       filename,
    const GCodeLoadSettings& settings = GCodeLoadSettings(),
    LogType&                 log      = nullLogger)
{
    const FileFormat ff = FileInfo::fileFormat(filename);
    if (ff == gcodeFileFormat()) {
        std::ifstream fp = openInputFileStream(filename);
        loadGCode(tp, fp, settings, log);
    }
#ifdef VCLIB_WITH_MINIZ
    else if (ff == gcode3mfFileFormat()) {
        if (!FileInfo::exists(filename)) {
            throw CannotOpenFileException(filename);
        }
        const detail::MinizHeapBuffer buf =
            detail::extractGCodeFrom3mf(filename, settings.plateIndex);
        detail::loadGCodeFromView(tp, buf.view(), settings, log);
    }
#endif
    else {
        throw UnknownFileFormatException(ff.extensions().front());
    }
}

/**
 * @brief Loads and returns a G-code toolpath from a file.
 *
 * @throws UnknownFileFormatException if the file extension is not supported.
 * @throws CannotOpenFileException if the file cannot be opened.
 */
template<
    ToolpathConcept ToolpathType = Toolpathf,
    LoggerConcept   LogType      = NullLogger>
ToolpathType loadGCode(
    const std::string&       filename,
    const GCodeLoadSettings& settings = GCodeLoadSettings(),
    LogType&                 log      = nullLogger)
{
    ToolpathType tp;
    loadGCode(tp, filename, settings, log);
    return tp;
}

} // namespace vcl

#endif // VCL_IO_GCODE_LOAD_H
