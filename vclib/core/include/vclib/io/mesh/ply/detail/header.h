// VCLib - Visual Computing Library
// Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_PLY_DETAIL_HEADER_H
#define VCL_IO_MESH_PLY_DETAIL_HEADER_H

#include "ply.h"

#include <vclib/io/file_info.h>
#include <vclib/io/mesh/settings.h>
#include <vclib/io/read.h>

#include <vclib/space/complex.h>
#include <vclib/version.h>

#include <charconv>
#include <clocale>
#include <string>
#include <vector>

namespace vcl::detail {

/**
 * @brief The PlyHeader class allows to manage the header of a ply file.
 *
 * Following the content of an header, a ply file can be loaded or saved.
 */
class PlyHeader
{
    bool mValid        = false;
    bool mVcgGenerated = false;

    ply::Format mFormat = ply::UNKNOWN;

    std::vector<PlyElement>  mElements;
    std::vector<std::string> mTextureFiles;

    // for each element, its position in the mElements vector
    uint mVertElemPos     = UINT_NULL;
    uint mFaceElemPos     = UINT_NULL;
    uint mEdgeElemPos     = UINT_NULL;
    uint mTriStripElemPos = UINT_NULL;
    uint mMaterialElemPos = UINT_NULL;

public:
    using iterator = std::vector<PlyElement>::const_iterator;

    PlyHeader() = default;

    PlyHeader(ply::Format format, const MeshInfo& info) :
            mValid(true), mFormat(format)
    {
        setInfo(info, format);
    }

    PlyHeader(std::istream& file, const std::string& filename = "")
    {
        clear();

        std::string line;
        std::getline(file, line);
        removeCarriageReturn(line);
        if (line.compare(0, 3, "ply") == 0) {
            bool        error        = false;
            bool        firstElement = true;
            std::string headerLine;
            PlyElement  element;
            do {
                Tokenizer spaceTokenizer =
                    readAndTokenizeNextNonEmptyLine(file);
                if (!error) {
                    Tokenizer::iterator token = spaceTokenizer.begin();
                    headerLine                = *token;
                    if (headerLine == "format") {
                        token++;
                        if (*token == "ascii")
                            mFormat = ply::ASCII;
                        else if (
                            *token == "binary_little_endian" ||
                            *token == "binary")
                            mFormat = ply::BINARY_LITTLE_ENDIAN;
                        else if (*token == "binary_big_endian")
                            mFormat = ply::BINARY_BIG_ENDIAN;
                    }
                    // reading a comment, may be a texture file...
                    else if (headerLine == "comment") {
                        token++;
                        if (token != spaceTokenizer.end()) {
                            if (*token == "VCGLIB") {
                                ++token;
                                if (token != spaceTokenizer.end() &&
                                    *token == "generated") {
                                    mVcgGenerated = true;
                                }
                            }
                            else if (containsCaseInsensitive(
                                         *token, "texture")) {
                                ++token;
                                if (token != spaceTokenizer.end()) {
                                    std::string textName =
                                        spaceTokenizer.joinFrom(token);
                                    auto it =
                                        findCaseInsensitive(textName, "<this>");
                                    if (it != textName.end()) {
                                        uint        pos = it - textName.begin();
                                        std::string fn =
                                            FileInfo::fileNameWithoutExtension(
                                                filename);
                                        textName =
                                            textName.substr(0, pos) + fn +
                                            textName.substr(
                                                pos + 6, textName.size());
                                    }
                                    mTextureFiles.push_back(textName);
                                }
                            }
                        }
                    }
                    // I am reading a new element
                    else if (headerLine == "element") {
                        // if it is not the first element to read, it means that
                        // the previous one needs to be saved
                        if (!firstElement) {
                            // index of each element type in elements vector
                            if (element.type == ply::VERTEX)
                                mVertElemPos = mElements.size();
                            if (element.type == ply::FACE)
                                mFaceElemPos = mElements.size();
                            if (element.type == ply::EDGE)
                                mEdgeElemPos = mElements.size();
                            if (element.type == ply::TRISTRIP)
                                mTriStripElemPos = mElements.size();
                            if (element.type == ply::MATERIAL)
                                mMaterialElemPos = mElements.size();
                            mElements.push_back(element);
                            element = PlyElement();
                        }
                        element      = readElement(spaceTokenizer);
                        firstElement = false;
                    }
                    else if (headerLine == "property") {
                        PlyProperty p = readProperty(spaceTokenizer);
                        element.properties.push_back(p);
                    }
                    // save the last element
                    else if (headerLine == "end_header") {
                        if (element.type == ply::VERTEX)
                            mVertElemPos = mElements.size();
                        if (element.type == ply::FACE)
                            mFaceElemPos = mElements.size();
                        if (element.type == ply::EDGE)
                            mEdgeElemPos = mElements.size();
                        if (element.type == ply::TRISTRIP)
                            mTriStripElemPos = mElements.size();
                        if (element.type == ply::MATERIAL)
                            mMaterialElemPos = mElements.size();
                        mElements.push_back(element);
                    }
                }
            } while (!error && headerLine != "end_header");
            mValid = !error && hasVertices();
        }
    }

    void clear()
    {
        mFormat       = ply::UNKNOWN;
        mVcgGenerated = false;
        mElements.clear();
        mTextureFiles.clear();
        mValid = false;

        mVertElemPos     = UINT_NULL;
        mFaceElemPos     = UINT_NULL;
        mEdgeElemPos     = UINT_NULL;
        mTriStripElemPos = UINT_NULL;
    }

    bool isValid() const { return mValid; }

    bool isVcgGenerated() const { return mVcgGenerated; }

    ply::Format format() const { return mFormat; }

    MeshInfo getInfo() const
    {
        MeshInfo mod;
        // x, y, z, nx, ny, nz, red, green, blue, alpha, vertex_indices

        if (mVertElemPos != UINT_NULL) {
            mod.setVertices();
            for (const PlyProperty& p : mElements[mVertElemPos].properties) {
                switch (p.name) {
                case ply::x:
                case ply::y:
                case ply::z: mod.setVertexPosition(); break;
                case ply::bit_flags: mod.setVertexBitFlags(); break;
                case ply::nx:
                case ply::ny:
                case ply::nz: mod.setVertexNormal(); break;
                case ply::red:
                case ply::green:
                case ply::blue:
                case ply::alpha: mod.setVertexColor(); break;
                case ply::quality: mod.setVertexQuality(); break;
                case ply::texture_u: mod.setVertexTexCoord(); break;
                case ply::material_index: mod.setVertexMaterialIndex(); break;
                case ply::f_dc_0:
                case ply::f_dc_1:
                case ply::f_dc_2:
                    if (mod.vertexGaussianSplatSHDegree() == UINT_NULL)
                        mod.setVertexGaussianSplatSHDegree(0);
                    mod.setVertexGaussianSplat();
                    break;
                case ply::f_rest_0:
                case ply::f_rest_1:
                case ply::f_rest_2:
                case ply::f_rest_3:
                case ply::f_rest_4:
                case ply::f_rest_5:
                case ply::f_rest_6:
                case ply::f_rest_7:
                case ply::f_rest_8:
                    if (mod.vertexGaussianSplatSHDegree() == UINT_NULL ||
                        mod.vertexGaussianSplatSHDegree() < 1)
                        mod.setVertexGaussianSplatSHDegree(1);
                    mod.setVertexGaussianSplat();
                    break;
                case ply::f_rest_9:
                case ply::f_rest_10:
                case ply::f_rest_11:
                case ply::f_rest_12:
                case ply::f_rest_13:
                case ply::f_rest_14:
                case ply::f_rest_15:
                case ply::f_rest_16:
                case ply::f_rest_17:
                case ply::f_rest_18:
                case ply::f_rest_19:
                case ply::f_rest_20:
                case ply::f_rest_21:
                case ply::f_rest_22:
                case ply::f_rest_23:
                    if (mod.vertexGaussianSplatSHDegree() == UINT_NULL ||
                        mod.vertexGaussianSplatSHDegree() < 2)
                        mod.setVertexGaussianSplatSHDegree(2);
                    mod.setVertexGaussianSplat();
                    break;
                case ply::f_rest_24:
                case ply::f_rest_25:
                case ply::f_rest_26:
                case ply::f_rest_27:
                case ply::f_rest_28:
                case ply::f_rest_29:
                case ply::f_rest_30:
                case ply::f_rest_31:
                case ply::f_rest_32:
                case ply::f_rest_33:
                case ply::f_rest_34:
                case ply::f_rest_35:
                case ply::f_rest_36:
                case ply::f_rest_37:
                case ply::f_rest_38:
                case ply::f_rest_39:
                case ply::f_rest_40:
                case ply::f_rest_41:
                case ply::f_rest_42:
                case ply::f_rest_43:
                case ply::f_rest_44:
                    mod.setVertexGaussianSplatSHDegree(3);
                    mod.setVertexGaussianSplat();
                    break;
                case ply::opacity:
                case ply::scale_0:
                case ply::scale_1:
                case ply::scale_2:
                case ply::rot_0:
                case ply::rot_1:
                case ply::rot_2:
                case ply::rot_3: mod.setVertexGaussianSplat(); break;
                case ply::unknown:
                    if (p.type <= ply::PropertyType::DOUBLE) {
                        mod.addVertexCustomComponent(
                            p.unknownPropertyName, (MeshInfo::DataType) p.type);
                    }
                default: break;
                }
            }
        }
        if (mFaceElemPos != UINT_NULL) {
            mod.setFaces();
            for (const PlyProperty& p : mElements[mFaceElemPos].properties) {
                switch (p.name) {
                case ply::vertex_indices: mod.setFaceVertexReferences(); break;
                case ply::bit_flags: mod.setFaceBitFlags(); break;
                case ply::nx:
                case ply::ny:
                case ply::nz: mod.setFaceNormal(); break;
                case ply::red:
                case ply::green:
                case ply::blue:
                case ply::alpha: mod.setFaceColor(); break;
                case ply::quality: mod.setFaceQuality(); break;
                case ply::material_index: mod.setFaceMaterialIndex(); break;
                case ply::texcoord: mod.setFaceWedgeTexCoords(); break;
                case ply::unknown:
                    if (p.type <= ply::PropertyType::DOUBLE) {
                        mod.addFaceCustomComponent(
                            p.unknownPropertyName, (MeshInfo::DataType) p.type);
                    }
                default: break;
                }
            }
        }
        if (mTriStripElemPos != UINT_NULL) {
            mod.setFaces();
            for (const PlyProperty& p :
                 mElements[mTriStripElemPos].properties) {
                switch (p.name) {
                case ply::vertex_indices: mod.setFaceVertexReferences(); break;
                case ply::nx:
                case ply::ny:
                case ply::nz: mod.setFaceNormal(); break;
                case ply::red:
                case ply::green:
                case ply::blue:
                case ply::alpha: mod.setFaceColor(); break;
                case ply::quality: mod.setFaceQuality(); break;
                case ply::texcoord: mod.setFaceWedgeTexCoords(); break;
                default: break;
                }
            }
        }
        if (mEdgeElemPos != UINT_NULL) {
            mod.setEdges();
            for (const PlyProperty& p : mElements[mEdgeElemPos].properties) {
                switch (p.name) {
                case ply::vertex_indices: mod.setEdgeVertexReferences(); break;
                case ply::bit_flags: mod.setEdgeBitFlags(); break;
                case ply::nx:
                case ply::ny:
                case ply::nz: mod.setEdgeNormal(); break;
                case ply::red:
                case ply::green:
                case ply::blue:
                case ply::alpha: mod.setEdgeColor(); break;
                case ply::quality: mod.setEdgeQuality(); break;
                default: break;
                }
            }
        }
        if (mMaterialElemPos != UINT_NULL || mTextureFiles.size() > 0) {
            mod.setMaterials();
        }
        return mod;
    }

    bool hasVertices() const { return mVertElemPos != UINT_NULL; }

    bool hasFaces() const { return mFaceElemPos != UINT_NULL; }

    bool hasEdges() const { return mEdgeElemPos != UINT_NULL; }

    bool hasTriStrips() const { return mTriStripElemPos != UINT_NULL; }

    bool hasMaterials() const { return mMaterialElemPos != UINT_NULL; }

    uint vertexCount() const
    {
        assert(hasVertices());
        return mElements[mVertElemPos].elementCount;
    }

    uint gaussianSplatSHCoeffsCount() const
    {
        MeshInfo info = getInfo();
        if (!info.hasVertexGaussianSplat() ||
            info.vertexGaussianSplatSHDegree() == UINT_NULL)
            return 0;
        return (info.vertexGaussianSplatSHDegree() + 1) *
               (info.vertexGaussianSplatSHDegree() + 1) * 3;
    }

    uint faceCount() const
    {
        assert(hasFaces());
        return mElements[mFaceElemPos].elementCount;
    }

    uint edgeCount() const
    {
        assert(hasEdges());
        return mElements[mEdgeElemPos].elementCount;
    }

    uint triStripCount() const
    {
        assert(hasTriStrips());
        return mElements[mTriStripElemPos].elementCount;
    }

    uint materialCount() const
    {
        assert(hasMaterials());
        return mElements[mMaterialElemPos].elementCount;
    }

    uint textureFileNameCount() const { return mTextureFiles.size(); }

    const std::list<PlyProperty>& vertexProperties() const
    {
        assert(hasVertices());
        return mElements[mVertElemPos].properties;
    }

    const std::list<PlyProperty>& faceProperties() const
    {
        assert(hasFaces());
        return mElements[mFaceElemPos].properties;
    }

    const std::list<PlyProperty>& edgeProperties() const
    {
        assert(hasEdges());
        return mElements[mEdgeElemPos].properties;
    }

    const std::list<PlyProperty>& triStripsProperties() const
    {
        assert(hasTriStrips());
        return mElements[mTriStripElemPos].properties;
    }

    const std::list<PlyProperty>& materialProperties() const
    {
        assert(hasMaterials());
        return mElements[mMaterialElemPos].properties;
    }

    const std::vector<std::string>& textureFileNames() const
    {
        return mTextureFiles;
    }

    bool errorWhileLoading() const { return !mValid; }

    void setVertexCount(unsigned long int nV)
    {
        assert(hasVertices());
        mElements[mVertElemPos].elementCount = nV;
    }

    void setFaceCount(unsigned long int nF)
    {
        assert(hasFaces());
        mElements[mFaceElemPos].elementCount = nF;
    }

    void setEdgeCount(unsigned long int nE)
    {
        assert(hasEdges());
        mElements[mEdgeElemPos].elementCount = nE;
    }

    void setMaterialCount(unsigned long int nM)
    {
        assert(hasMaterials());
        mElements[mMaterialElemPos].elementCount = nM;
    }

    void pushTextureFileName(const std::string& tn)
    {
        mTextureFiles.push_back(tn);
    }

    void setInfo(
        const MeshInfo& info,
        ply::Format     format = ply::BINARY_LITTLE_ENDIAN)
    {
        clear();
        mFormat = format;
        mValid  = true;
        if (info.hasVertices()) {
            mVertElemPos = mElements.size();
            PlyElement vElem;
            vElem.type = ply::VERTEX;
            if (info.hasVertexPosition()) {
                PlyProperty px, py, pz;
                px.name = ply::x;
                px.type = info.vertexPositionType();
                py.name = ply::y;
                py.type = info.vertexPositionType();
                pz.name = ply::z;
                pz.type = info.vertexPositionType();
                vElem.properties.push_back(px);
                vElem.properties.push_back(py);
                vElem.properties.push_back(pz);
            }
            if (info.hasVertexBitFlags()) {
                PlyProperty bf;
                bf.name = ply::bit_flags;
                bf.type = info.vertexBitFlagsType();
                vElem.properties.push_back(bf);
            }
            if (info.hasVertexNormal()) {
                PlyProperty vnx, vny, vnz;
                vnx.name = ply::nx;
                vnx.type = info.vertexNormalType();
                vny.name = ply::ny;
                vny.type = info.vertexNormalType();
                vnz.name = ply::nz;
                vnz.type = info.vertexNormalType();
                vElem.properties.push_back(vnx);
                vElem.properties.push_back(vny);
                vElem.properties.push_back(vnz);
            }
            if (info.hasVertexColor()) {
                PlyProperty vcr, vcg, vcb, vca;
                vcr.name = ply::red;
                vcr.type = info.vertexColorType();
                vcg.name = ply::green;
                vcg.type = info.vertexColorType();
                vcb.name = ply::blue;
                vcb.type = info.vertexColorType();
                vca.name = ply::alpha;
                vca.type = info.vertexColorType();
                vElem.properties.push_back(vcr);
                vElem.properties.push_back(vcg);
                vElem.properties.push_back(vcb);
                vElem.properties.push_back(vca);
            }
            if (info.hasVertexQuality()) {
                PlyProperty vs;
                vs.name = ply::quality;
                vs.type = info.vertexQualityType();
                vElem.properties.push_back(vs);
            }
            if (info.hasVertexTexCoord()) {
                PlyProperty tcu, tcv;
                tcu.name = ply::texture_u;
                tcu.type = info.vertexTexCoordType();
                tcv.name = ply::texture_v;
                tcv.type = info.vertexTexCoordType();
                vElem.properties.push_back(tcu);
                vElem.properties.push_back(tcv);
            }
            if (info.hasVertexMaterialIndex()) {
                PlyProperty tcn;
                tcn.name = ply::material_index;
                tcn.type = info.vertexMaterialIndexType();
                vElem.properties.push_back(tcn);
            }
            if (info.hasVertexGaussianSplat()) {
                if (info.vertexGaussianSplatSHDegree() != UINT_NULL) {
                    uint degree = info.vertexGaussianSplatSHDegree() > 3 ?
                                      3 :
                                      info.vertexGaussianSplatSHDegree();
                    uint shCoeffCount = (degree + 1) * (degree + 1) * 3;

                    for (uint propName = ply::f_dc_0;
                         propName < ply::f_dc_0 + shCoeffCount;
                         ++propName) {
                        PlyProperty coeff;
                        coeff.name = static_cast<ply::PropertyName>(propName);
                        coeff.type = info.vertexGaussianSplatType();
                        vElem.properties.push_back(coeff);
                    }
                }
                for (uint propName = ply::opacity; propName <= ply::rot_3;
                     ++propName) {
                    PlyProperty prop;
                    prop.name = static_cast<ply::PropertyName>(propName);
                    prop.type = info.vertexGaussianSplatType();
                    vElem.properties.push_back(prop);
                }
            }
            if (info.hasVertexCustomComponents()) {
                for (const auto& cc : info.vertexCustomComponents()) {
                    if (cc.type <= PrimitiveType::DOUBLE) {
                        PlyProperty pp;
                        pp.name                = ply::unknown;
                        pp.unknownPropertyName = cc.name;
                        pp.type                = cc.type;
                        vElem.properties.push_back(pp);
                    }
                }
            }
            mElements.push_back(vElem);
        }
        if (info.hasFaces()) {
            mFaceElemPos = mElements.size();
            PlyElement fElem;
            fElem.type = ply::FACE;
            if (info.hasFaceVertexReferences()) {
                PlyProperty vids;
                vids.list         = true;
                vids.name         = ply::vertex_indices;
                vids.type         = PrimitiveType::UINT;
                vids.listSizeType = PrimitiveType::UCHAR;
                fElem.properties.push_back(vids);
            }
            if (info.hasFaceBitFlags()) {
                PlyProperty bf;
                bf.name = ply::bit_flags;
                bf.type = info.faceBitFlagsType();
                fElem.properties.push_back(bf);
            }
            if (info.hasFaceNormal()) {
                PlyProperty fnx, fny, fnz;
                fnx.name = ply::nx;
                fnx.type = info.faceNormalType();
                fny.name = ply::ny;
                fny.type = info.faceNormalType();
                fnz.name = ply::nz;
                fnz.type = info.faceNormalType();
                fElem.properties.push_back(fnx);
                fElem.properties.push_back(fny);
                fElem.properties.push_back(fnz);
            }
            if (info.hasFaceColor()) {
                PlyProperty fcr, fcg, fcb, fca;
                fcr.name = ply::red;
                fcr.type = info.faceColorType();
                fcg.name = ply::green;
                fcg.type = info.faceColorType();
                fcb.name = ply::blue;
                fcb.type = info.faceColorType();
                fca.name = ply::alpha;
                fca.type = info.faceColorType();
                fElem.properties.push_back(fcr);
                fElem.properties.push_back(fcg);
                fElem.properties.push_back(fcb);
                fElem.properties.push_back(fca);
            }
            if (info.hasFaceQuality()) {
                PlyProperty fs;
                fs.name = ply::quality;
                fs.type = info.faceQualityType();
                fElem.properties.push_back(fs);
            }
            if (info.hasFaceWedgeTexCoords()) {
                PlyProperty tc;
                tc.list         = true;
                tc.listSizeType = PrimitiveType::UCHAR;
                tc.name         = ply::texcoord;
                tc.type         = info.faceWedgeTexCoordsType();
                fElem.properties.push_back(tc);
            }
            if (info.hasFaceMaterialIndex()) {
                PlyProperty tn;
                tn.name = ply::material_index;
                tn.type = info.faceMaterialIndexType();
                fElem.properties.push_back(tn);
            }
            if (info.hasFaceCustomComponents()) {
                for (const auto& cc : info.faceCustomComponents()) {
                    if (cc.type <= PrimitiveType::DOUBLE) {
                        PlyProperty pp;
                        pp.name                = ply::unknown;
                        pp.unknownPropertyName = cc.name;
                        pp.type                = cc.type;
                        fElem.properties.push_back(pp);
                    }
                }
            }
            mElements.push_back(fElem);
        }
        if (info.hasEdges()) {
            mEdgeElemPos = mElements.size();
            PlyElement eElem;
            eElem.type = ply::EDGE;
            if (info.hasEdgeVertexReferences()) {
                PlyProperty v1;
                v1.name = ply::vertex1;
                v1.type = PrimitiveType::UINT;
                eElem.properties.push_back(v1);
                PlyProperty v2;
                v2.name = ply::vertex2;
                v2.type = PrimitiveType::UINT;
                eElem.properties.push_back(v2);
            }
            if (info.hasEdgeBitFlags()) {
                PlyProperty bf;
                bf.name = ply::bit_flags;
                bf.type = info.edgeBitFlagsType();
                eElem.properties.push_back(bf);
            }
            mElements.push_back(eElem);
        }
        if (info.hasMaterials()) {
            mMaterialElemPos = mElements.size();
            PlyElement matElem;
            matElem.type = ply::MATERIAL;
            // base color
            PlyProperty bcr, bcg, bcb, bca;
            bcr.name = ply::red;
            bcr.type = PrimitiveType::UCHAR;
            bcg.name = ply::green;
            bcg.type = PrimitiveType::UCHAR;
            bcb.name = ply::blue;
            bcb.type = PrimitiveType::UCHAR;
            bca.name = ply::alpha;
            bca.type = PrimitiveType::UCHAR;
            matElem.properties.push_back(bcr);
            matElem.properties.push_back(bcg);
            matElem.properties.push_back(bcb);
            matElem.properties.push_back(bca);
            // metallic, roughness
            PlyProperty pm, pr;
            pm.name = ply::metallic;
            pm.type = PrimitiveType::FLOAT;
            pr.name = ply::roughness;
            pr.type = PrimitiveType::FLOAT;
            matElem.properties.push_back(pm);
            matElem.properties.push_back(pr);
            // emissive color
            PlyProperty ecr, ecg, ecb;
            ecr.name = ply::emissive_red;
            ecr.type = PrimitiveType::UCHAR;
            ecg.name = ply::emissive_green;
            ecg.type = PrimitiveType::UCHAR;
            ecb.name = ply::emissive_blue;
            ecb.type = PrimitiveType::UCHAR;
            matElem.properties.push_back(ecr);
            matElem.properties.push_back(ecg);
            matElem.properties.push_back(ecb);
            // alpha mode, alpha cutoff
            PlyProperty pam, pac;
            pam.name = ply::alpha_mode;
            pam.type = PrimitiveType::UINT;
            pac.name = ply::alpha_cutoff;
            pac.type = PrimitiveType::FLOAT;
            matElem.properties.push_back(pam);
            matElem.properties.push_back(pac);
            // normal scale, occlusion strength
            PlyProperty pns, pos;
            pns.name = ply::normal_scale;
            pns.type = PrimitiveType::FLOAT;
            pos.name = ply::occlusion_strength;
            pos.type = PrimitiveType::FLOAT;
            matElem.properties.push_back(pns);
            matElem.properties.push_back(pos);
            // double sided
            PlyProperty pds;
            pds.name = ply::double_sided;
            pds.type = PrimitiveType::UINT;
            matElem.properties.push_back(pds);
            // textures
            PlyProperty pt;
            pt.name = ply::base_color_texture;
            pt.list = true;
            pt.listSizeType =
                PrimitiveType::UCHAR; // keep list-size as UCHAR because MeshLab
                                      // expects an 8-bit length for char/string
                                      // lists in PLY; using a wider type (e.g.
                                      // UINT) causes MeshLab to misinterpret
                                      // these texture filename properties
            pt.type = PrimitiveType::CHAR;
            matElem.properties.push_back(pt);
            pt.name = ply::metallic_roughness_texture;
            matElem.properties.push_back(pt);
            pt.name = ply::normal_texture;
            matElem.properties.push_back(pt);
            pt.name = ply::occlusion_texture;
            matElem.properties.push_back(pt);
            pt.name = ply::emissive_texture;
            matElem.properties.push_back(pt);
            // material name
            pt.name = ply::name;
            matElem.properties.push_back(pt);

            mElements.push_back(matElem);
        }
    }

    std::string toString(const SaveSettings& settings) const
    {
        std::string s;

        s += "ply\nformat ";

        switch (mFormat) {
        case ply::ASCII: s += "ascii 1.0\n"; break;
        case ply::BINARY_BIG_ENDIAN: s += "binary_big_endian 1.0\n"; break;
        default: s += "binary_little_endian 1.0\n"; break;
        }

        s += "comment Generated by VCLib " + std::string(VCLIB_VERSION_STRING) +
             "\n";
        if (settings.meshlabCompatibility) {
            for (const std::string& str : mTextureFiles) {
                s += "comment TextureFile " + str + "\n";
            }
        }
        for (const PlyElement& e : mElements) {
            s += "element ";
            switch (e.type) {
            case ply::VERTEX:
                s += "vertex " + std::to_string(e.elementCount) + "\n";
                break;
            case ply::FACE:
                s += "face " + std::to_string(e.elementCount) + "\n";
                break;
            case ply::EDGE:
                s += "edge " + std::to_string(e.elementCount) + "\n";
                break;
            case ply::TRISTRIP:
                s += "tristrips " + std::to_string(e.elementCount) + "\n";
                break;
            case ply::MATERIAL:
                s += "material " + std::to_string(e.elementCount) + "\n";
                break;
            case ply::OTHER:
                s += e.unknownElementType + " " +
                     std::to_string(e.elementCount) + "\n";
                break;
            }
            for (const PlyProperty& p : e.properties) {
                s += "property ";
                if (p.list) {
                    s += "list ";
                    s += typeToString(p.listSizeType) + " ";
                }
                s += typeToString(p.type) + " ";
                if (p.name == ply::unknown)
                    s += p.unknownPropertyName + "\n";
                else
                    s += nameToString(p.name, settings.meshlabCompatibility) +
                         "\n";
            }
        }
        s += "end_header\n";

        return s;
    }

    void setFormat(ply::Format f) { mFormat = f; }

    iterator begin() const { return mElements.begin(); }

    iterator end() const { return mElements.end(); }

private:
    static PlyElement readElement(const Tokenizer& lineTokenizer)
    {
        PlyElement          e;
        Tokenizer::iterator token = lineTokenizer.begin();
        std::string         s     = *(++token);
        if (s == "vertex") {
            e.type         = ply::VERTEX;
            e.elementCount = std::stoi(*(++token));
        }
        else if (s == "face") {
            e.type         = ply::FACE;
            e.elementCount = std::stoi(*(++token));
        }
        else if (s == "edge") {
            e.type         = ply::EDGE;
            e.elementCount = std::stoi(*(++token));
        }
        else if (s == "tristrips") {
            e.type         = ply::TRISTRIP;
            e.elementCount = std::stoi(*(++token));
        }
        else if (s == "material") {
            e.type         = ply::MATERIAL;
            e.elementCount = std::stoi(*(++token));
        }
        else {
            e.type               = ply::OTHER;
            e.elementCount       = std::stoi(*(++token));
            e.unknownElementType = s;
        }
        return e;
    }

    static PlyProperty readProperty(const Tokenizer& lineTokenizer)
    {
        PlyProperty         p;
        Tokenizer::iterator token = lineTokenizer.begin();
        std::string         type  = *(++token);
        if (type == "list") {
            p.list               = true;
            std::string typeSize = *(++token);
            std::string typeData = *(++token);
            std::string name     = *(++token);
            p.listSizeType       = stringToType(typeSize);
            p.type               = stringToType(typeData);
            p.name               = stringToName(name);
            if (p.name == ply::unknown)
                p.unknownPropertyName = name;
        }
        else {
            p.list           = false;
            std::string name = *(++token);
            p.type           = stringToType(type);
            p.name           = stringToName(name);
            if (p.name == ply::unknown)
                p.unknownPropertyName = name;
        }

        return p;
    }

    static ply::PropertyName stringToName(const std::string& name)
    {
        ply::PropertyName pn = ply::unknown;
        if (name == "x")
            pn = ply::x;
        if (name == "y")
            pn = ply::y;
        if (name == "z")
            pn = ply::z;
        if (name == "nx")
            pn = ply::nx;
        if (name == "ny")
            pn = ply::ny;
        if (name == "nz")
            pn = ply::nz;
        if (name == "red")
            pn = ply::red;
        if (name == "green")
            pn = ply::green;
        if (name == "blue")
            pn = ply::blue;
        if (name == "alpha")
            pn = ply::alpha;
        if (name == "quality" || name == "scalar")
            pn = ply::quality;
        if (name == "texture_u" || name == "s" || name == "u")
            pn = ply::texture_u;
        if (name == "texture_v" || name == "t" || name == "v")
            pn = ply::texture_v;
        if (name == "material_index" || name == "texnumber")
            pn = ply::material_index;
        if (name == "vertex_indices" || name == "vertex_index")
            pn = ply::vertex_indices;
        if (name == "texcoord" || name == "texcoords")
            pn = ply::texcoord;
        if (name == "vertex1")
            pn = ply::vertex1;
        if (name == "vertex2")
            pn = ply::vertex2;
        if (name == "flags" || name == "bit_flags")
            pn = ply::bit_flags;
        if (name == "name")
            pn = ply::name;
        if (name == "metallic")
            pn = ply::metallic;
        if (name == "roughness")
            pn = ply::roughness;
        if (name == "emissive_red")
            pn = ply::emissive_red;
        if (name == "emissive_green")
            pn = ply::emissive_green;
        if (name == "emissive_blue")
            pn = ply::emissive_blue;
        if (name == "alpha_mode")
            pn = ply::alpha_mode;
        if (name == "alpha_cutoff")
            pn = ply::alpha_cutoff;
        if (name == "normal_scale")
            pn = ply::normal_scale;
        if (name == "occlusion_strength")
            pn = ply::occlusion_strength;
        if (name == "double_sided")
            pn = ply::double_sided;
        if (name == "base_color_texture")
            pn = ply::base_color_texture;
        if (name == "metallic_roughness_texture")
            pn = ply::metallic_roughness_texture;
        if (name == "normal_texture")
            pn = ply::normal_texture;
        if (name == "occlusion_texture")
            pn = ply::occlusion_texture;
        if (name == "emissive_texture")
            pn = ply::emissive_texture;
        // gaussian splat properties
        if (name == "f_dc_0")
            pn = ply::f_dc_0;
        if (name == "f_dc_1")
            pn = ply::f_dc_1;
        if (name == "f_dc_2")
            pn = ply::f_dc_2;
        if (name == "opacity")
            pn = ply::opacity;
        if (name == "scale_0")
            pn = ply::scale_0;
        if (name == "scale_1")
            pn = ply::scale_1;
        if (name == "scale_2")
            pn = ply::scale_2;
        if (name == "rot_0")
            pn = ply::rot_0;
        if (name == "rot_1")
            pn = ply::rot_1;
        if (name == "rot_2")
            pn = ply::rot_2;
        if (name == "rot_3")
            pn = ply::rot_3;
        if (name.starts_with("f_rest_")) {
            int         index = -1;
            const char* begin = name.data() + 7;
            const char* end   = name.data() + name.size();
            auto [ptr, ec]    = std::from_chars(begin, end, index);
            if (ec == std::errc() && ptr == end && index >= 0 && index < 45) {
                pn = static_cast<ply::PropertyName>(ply::f_rest_0 + index);
            }
        }

        return pn;
    }

    static ply::PropertyType stringToType(const std::string& type)
    {
        ply::PropertyType pt = ply::PropertyType::UCHAR;
        if (type == "char")
            pt = ply::PropertyType::CHAR;
        if (type == "uchar")
            pt = ply::PropertyType::UCHAR;
        if (type == "short")
            pt = ply::PropertyType::SHORT;
        if (type == "ushort")
            pt = ply::PropertyType::USHORT;
        if (type == "int")
            pt = ply::PropertyType::INT;
        if (type == "uint")
            pt = ply::PropertyType::UINT;
        if (type == "float")
            pt = ply::PropertyType::FLOAT;
        if (type == "double")
            pt = ply::PropertyType::DOUBLE;
        return pt;
    }

    static std::string nameToString(
        ply::PropertyName n,
        bool              meshlabCompatibility = false)
    {
        // manage f_rest_ properties in a generic way...
        if (n >= ply::f_rest_0 && n <= ply::f_rest_44)
            return "f_rest_" + std::to_string(n - ply::f_rest_0);
        switch (n) {
        case ply::x: return "x";
        case ply::y: return "y";
        case ply::z: return "z";
        case ply::nx: return "nx";
        case ply::ny: return "ny";
        case ply::nz: return "nz";
        case ply::red: return "red";
        case ply::green: return "green";
        case ply::blue: return "blue";
        case ply::alpha: return "alpha";
        case ply::quality: return "quality";
        case ply::texture_u: return "texture_u";
        case ply::texture_v: return "texture_v";
        case ply::material_index:
            return meshlabCompatibility ? "texnumber" : "material_index";
        case ply::vertex_indices: return "vertex_indices";
        case ply::texcoord: return "texcoord";
        case ply::vertex1: return "vertex1";
        case ply::vertex2: return "vertex2";
        case ply::bit_flags: return "bit_flags";
        case ply::name: return "name";
        case ply::metallic: return "metallic";
        case ply::roughness: return "roughness";
        case ply::emissive_red: return "emissive_red";
        case ply::emissive_green: return "emissive_green";
        case ply::emissive_blue: return "emissive_blue";
        case ply::alpha_mode: return "alpha_mode";
        case ply::alpha_cutoff: return "alpha_cutoff";
        case ply::normal_scale: return "normal_scale";
        case ply::occlusion_strength: return "occlusion_strength";
        case ply::double_sided: return "double_sided";
        case ply::base_color_texture: return "base_color_texture";
        case ply::metallic_roughness_texture:
            return "metallic_roughness_texture";
        case ply::normal_texture: return "normal_texture";
        case ply::occlusion_texture: return "occlusion_texture";
        case ply::emissive_texture: return "emissive_texture";
        case ply::f_dc_0: return "f_dc_0";
        case ply::f_dc_1: return "f_dc_1";
        case ply::f_dc_2: return "f_dc_2";
        case ply::opacity: return "opacity";
        case ply::scale_0: return "scale_0";
        case ply::scale_1: return "scale_1";
        case ply::scale_2: return "scale_2";
        case ply::rot_0: return "rot_0";
        case ply::rot_1: return "rot_1";
        case ply::rot_2: return "rot_2";
        case ply::rot_3: return "rot_3";
        default: return "unknown";
        }
    }

    static std::string typeToString(ply::PropertyType t)
    {
        switch (t) {
        case ply::PropertyType::CHAR: return "char";
        case ply::PropertyType::UCHAR: return "uchar";
        case ply::PropertyType::SHORT: return "short";
        case ply::PropertyType::USHORT: return "ushort";
        case ply::PropertyType::INT: return "int";
        case ply::PropertyType::UINT: return "uint";
        case ply::PropertyType::FLOAT: return "float";
        case ply::PropertyType::DOUBLE: return "double";
        case ply::PropertyType::NONE: return "";
        }
        return "";
    }
};

} // namespace vcl::detail

#endif // VCL_IO_MESH_PLY_DETAIL_HEADER_H
