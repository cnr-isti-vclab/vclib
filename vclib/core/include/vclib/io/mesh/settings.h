// VCLib - Visual Computing Library
// Copyright (C) 2021-2027 Visual Computing Lab, ISTI - CNR.
//
// This Source Code Form is subject to the terms of the Mozilla Public License,
// v. 2.0. If a copy of the MPL was not distributed with this file, You can
// obtain one at https://mozilla.org/MPL/2.0/.

#ifndef VCL_IO_MESH_SETTINGS_H
#define VCL_IO_MESH_SETTINGS_H

#include <vclib/space/complex.h>

namespace vcl {

/**
 * @brief The LoadSettings structure contains the settings that can be used to
 * load a mesh from a stream/file.
 */
struct LoadSettings
{
    /**
     * @brief Controls which texture images are decoded and stored in the mesh's
     * Materials component when loading a mesh from a file/stream.
     */
    enum class TextureLoadingMode {
        /**
         * @brief Do not load or decode any texture images (neither external nor
         * embedded). Only texture descriptors (paths and sampler metadata) are
         * populated.
         */
        NONE,
        /**
         * @brief Load only texture images embedded inside the mesh file (e.g.
         * glTF/GLB buffer views and data URIs), which have no standalone file
         * path on disk. External texture images are left unloaded so renderers
         * can upload them directly to the GPU without keeping CPU copies in the
         * mesh, or callers can load them later with loadTextureImages().
         */
        EMBEDDED_ONLY,
        /**
         * @brief Load both embedded texture images and external texture files
         * into the mesh's Materials component.
         */
        ALL
    };

    /**
     * @brief If true, some eventual optional components of the mesh that were
     * not enabled and that can be loaded from the stream/file, will be enabled
     * before loading the stream/file.
     *
     * It applies to all the loading functions.
     */
    bool enableOptionalComponents = true;

    /**
     * @brief Controls which texture images are loaded into the mesh's Materials
     * component when loading from a file format that supports textures.
     *
     * Defaults to TextureLoadingMode::EMBEDDED_ONLY.
     */
    TextureLoadingMode loadTextureImages = TextureLoadingMode::EMBEDDED_ONLY;

    /**
     * @brief Returns true if images embedded inside the mesh file should be
     * decoded and stored in the mesh's Materials component.
     */
    bool loadEmbeddedTextureImages() const
    {
        return loadTextureImages != TextureLoadingMode::NONE;
    }

    /**
     * @brief Returns true if external texture image files referenced by path
     * should be loaded into the mesh's Materials component.
     */
    bool loadExternalTextureImages() const
    {
        return loadTextureImages == TextureLoadingMode::ALL;
    }
};

/**
 * @brief The SaveSettings structure contains the settings that can be used to
 * save a mesh to a stream/file.
 */
struct SaveSettings
{
    /**
     * @brief If true, the mesh will be saved in binary format. Otherwise, it
     * will be saved in ASCII format.
     *
     * It applies to all the saving functions that save to a file format that
     * supports both binary and ASCII format.
     */
    bool binary = true;

    /**
     * @brief If true, and if the Mesh has the Materials component, the saving
     * function will save the texture images in the folder of the mesh (or embed
     * them for binary formats such as GLB). The relative paths stored in the
     * Materials component are kept, if they do not leave that folder; the other
     * images (absolute paths, embedded images) get a new path inside it.
     * Otherwise, only external texture paths will be saved (meaning that the
     * file will contain the paths to the textures, but the texture images will
     * not be saved).
     *
     * This is useful when the texture images are in a format not supported by
     * the saving function, or when the texture images are already saved.
     *
     * It applies to all the saving functions that save to a file format that
     * supports textures.
     *
     * @note To avoid saving also the texture paths in the file, you should use
     * the info class and set the MATERIALS component to false.
     */
    bool saveTextureImages = false;

    /**
     * @brief Applied only to STL binary files. Magics mode is a specific file
     * format used by the Magics software, which includes more information than
     * the standard STL format, like face colors. The magicsMode works only when
     * binary flag is set to `true`.
     */
    bool magicsMode = false;

    /**
     * @brief Applied only to Ply files. If true, the property "material_index"
     * is saved as "texnumber" to be compatible with Meshlab. Moreover, the path
     * of the baseColor texture will be saved also as a comment in the header of
     * the Ply file (following the Meshlab convention). This flag only controls
     * these additional legacy Meshlab-compatible outputs; materials are saved
     * according to the mesh components and MeshInfo settings regardless of this
     * flag.
     */
    bool meshlabCompatibility = true;

    /**
     * @brief Data structure that tells the saving functions which components of
     * the mesh should be saved. Only the components that can be saved in the
     * file format will be saved.
     * If the info is uninitialized, all the components that can be saved will
     * be saved.
     */
    MeshInfo info;
};

} // namespace vcl

#endif // VCL_IO_MESH_SETTINGS_H
