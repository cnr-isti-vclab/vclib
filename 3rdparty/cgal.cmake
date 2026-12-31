# VCLib - Visual Computing Library
# Copyright (C) 2021-2026 Visual Computing Lab, ISTI - CNR.
#
# This Source Code Form is subject to the terms of the Mozilla Public License,
# v. 2.0. If a copy of the MPL was not distributed with this file, You can
# obtain one at https://mozilla.org/MPL/2.0/.

set(CGAL_VER 6.1.1)

vclib_find_system_3rdparty(NAME CGAL PACKAGE CGAL TARGET CGAL::CGAL)

if(VCLIB_USED_SYSTEM_CGAL)
    message(STATUS "- CGAL - using system-provided library")

    vclib_register_3rdparty_target(
        NAME vclib-3rd-cgal
        MODULE EXTERNAL
        SYSTEM
        LINK_LIBRARIES CGAL::CGAL
        COMPILE_DEFINITIONS VCLIB_WITH_CGAL
    )
elseif(VCLIB_ALLOW_DOWNLOAD_CGAL)
    message(STATUS "- CGAL - using downloaded source")

    find_package(Threads REQUIRED QUIET)

    FetchContent_Declare(
        cgal
        URL
            https://github.com/CGAL/cgal/releases/download/v${CGAL_VER}/CGAL-${CGAL_VER}.zip
        SOURCE_SUBDIR "include" # trick to avoid add_subdir of cgal directory
        SYSTEM
    )
    FetchContent_MakeAvailable(cgal)

    set(_CGAL_EXTRA_INCLUDES "")
    set(_CGAL_EXTRA_LIBS Threads::Threads)

    if(WIN32)
        # populate in ${cgal_SOURCE_DIR} the auxiliary libraries for GMP and MPFR, which are required by CGAL
        FetchContent_Declare(
            gmp-mpfr
            URL
                https://github.com/CGAL/cgal/releases/download/v${CGAL_VER}/CGAL-${CGAL_VER}-win64-auxiliary-libraries-gmp-mpfr.zip
            SOURCE_DIR "${CMAKE_CURRENT_BINARY_DIR}/gmpmpfr_temp"
        )
        FetchContent_MakeAvailable(gmp-mpfr)

        file(
            COPY "${CMAKE_CURRENT_BINARY_DIR}/gmpmpfr_temp/"
            DESTINATION "${cgal_SOURCE_DIR}/auxiliary"
        )

        add_library(mpfr SHARED IMPORTED GLOBAL)
        add_library(gmp SHARED IMPORTED GLOBAL)
        add_library(gmpxx SHARED IMPORTED GLOBAL)

        set_property(
            TARGET mpfr
            PROPERTY
                IMPORTED_IMPLIB "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/mpfr.lib"
        )
        set_property(
            TARGET mpfr
            PROPERTY
                IMPORTED_LOCATION
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/mpfr-6.dll"
        )
        target_include_directories(
            mpfr
            INTERFACE "${cgal_SOURCE_DIR}/auxiliary/gmp/include"
        )

        set_property(
            TARGET gmp
            PROPERTY
                IMPORTED_IMPLIB "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/gmp.lib"
        )
        set_property(
            TARGET gmp
            PROPERTY
                IMPORTED_LOCATION
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/gmp-10.dll"
        )
        target_include_directories(
            gmp
            INTERFACE "${cgal_SOURCE_DIR}/auxiliary/gmp/include"
        )

        set_property(
            TARGET gmpxx
            PROPERTY
                IMPORTED_IMPLIB "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/gmpxx.lib"
        )
        set_property(
            TARGET gmpxx
            PROPERTY
                IMPORTED_LOCATION
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/gmpxx-4.dll"
        )
        target_include_directories(
            gmpxx
            INTERFACE "${cgal_SOURCE_DIR}/auxiliary/gmp/include"
        )

        list(PREPEND _CGAL_EXTRA_LIBS gmp gmpxx mpfr)
    else()
        # On Linux and macOS, we rely on the system-provided GMP and MPFR libraries.
        # We use the FindGMP and FindMPFR modules provided by CGAL.
        list(APPEND CMAKE_MODULE_PATH "${cgal_SOURCE_DIR}/cmake/modules")
        find_package(GMP REQUIRED)
        find_package(MPFR REQUIRED)

        set(_CGAL_EXTRA_INCLUDES
            $<BUILD_INTERFACE:${GMP_INCLUDE_DIR}>
            $<BUILD_INTERFACE:${MPFR_INCLUDE_DIR}>
        )
        list(PREPEND _CGAL_EXTRA_LIBS "${GMP_LIBRARIES}" "${MPFR_LIBRARIES}")
    endif()

    vclib_register_3rdparty_target(
        NAME vclib-3rd-cgal
        MODULE EXTERNAL
        SYSTEM_INCLUDES
        INCLUDE_DIRECTORIES
            $<BUILD_INTERFACE:${cgal_SOURCE_DIR}/include>
            $<INSTALL_INTERFACE:${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}>
            ${_CGAL_EXTRA_INCLUDES}
        LINK_LIBRARIES ${_CGAL_EXTRA_LIBS}
        COMPILE_DEFINITIONS VCLIB_WITH_CGAL
    )

    if(VCLIB_ALLOW_INSTALL_CGAL)
        install(
            DIRECTORY "${cgal_SOURCE_DIR}/include/CGAL"
            DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
        )
        if(WIN32)
            install(
                DIRECTORY "${cgal_SOURCE_DIR}/auxiliary/gmp/include/"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_INCLUDEDIR}
            )
            install(
                FILES
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/gmp.lib"
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/gmpxx.lib"
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/lib/mpfr.lib"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_LIBDIR}
            )
            install(
                FILES
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/gmp-10.dll"
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/gmpxx-4.dll"
                    "${cgal_SOURCE_DIR}/auxiliary/gmp/bin/mpfr-6.dll"
                DESTINATION ${VCLIB_3RDPARTY_INSTALL_BINDIR}
                COMPONENT Runtime
            )
        endif()
    endif()
else()
    vclib_3rdparty_not_found("CGAL")
endif()
