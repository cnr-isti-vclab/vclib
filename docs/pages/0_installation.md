# Installation

The library can be used both as a C++ library and as a Python library.

> **WARNING - License Disclaimer:** While VCLib is licensed under the MPL2 license, please note that when using the `External` module or the `IO` module of `Core`, you are implicitly accepting the licenses of the underlying external third-party libraries, which may differ from MPL2. The third-party code that is part of the VCLib sources is listed, with its licenses, at the end of this page.

## C++

VCLib requires a compiler that supports C++23 and **CMake >= 3.24**.

### Supported Compilers

VCLib uses modern C++23 features. The minimum supported compilers are:
- **GCC 14** or later
- **Clang 18** or later
- **Apple Clang** (Xcode 16.3 or later)
- **MSVC 19.37** (Visual Studio 2022 version 17.7) or later

### 1. Pre-built Packages & Installers (Recommended)

The easiest way to install VCLib globally is by using our pre-built packages. All these packages provide the complete library (Core, External, and Render modules) and automatically handle system dependencies (except on Windows, where third-party libraries other than Qt 6.7+ for the Render module are bundled).

#### Windows (.exe / .msi)
Download the `.exe` or `.msi` installer from the [GitHub Releases](https://github.com/cnr-isti-vclab/vclib/releases) page. The installer will automatically add VCLib to your system `PATH`. All third-party dependencies are bundled, except **Qt 6.7 or later**, which is required on your system if your application links `vclib::render` (`vclib::core` and `vclib::external` work without Qt).

#### macOS (Homebrew)
You can easily install VCLib via our Homebrew tap. Homebrew will automatically manage and install all the necessary system dependencies.
```bash
brew tap alemuntoni/vclib
brew trust alemuntoni/vclib
brew install vclib
```

#### Linux (.deb / .rpm)
We provide pre-built `.deb` and `.rpm` packages in the [GitHub Releases](https://github.com/cnr-isti-vclab/vclib/releases) page.
- **Ubuntu/Debian**: The `.deb` packages are built on **Ubuntu 26.04** (they will not work on older versions).
  ```bash
  sudo apt-get install ./vclib-*.deb
  ```
- **Fedora/RHEL**: The `.rpm` packages are built on **Fedora 41** (they will not work on older versions).
  ```bash
  sudo dnf install ./vclib-*.rpm
  ```

Once installed, you can simply use `find_package(vclib REQUIRED)` in your CMake project without specifying any additional paths.

---

### 2. CMake Integration (Build from Source or Archives)

If you prefer not to install VCLib globally, or if you need a specific configuration (e.g. only the Core module), you can integrate VCLib directly into your CMake project.

By default, building from source enables only the **Core** module. You can enable the other modules by setting the `VCLIB_BUILD_MODULE_<module>` CMake variable to `ON` *before* finding or adding VCLib. 

#### Using Pre-compiled Archives
You can download a pre-compiled archive (`.zip` or `.tar.gz`) from the [GitHub Releases](https://github.com/cnr-isti-vclab/vclib/releases) page. We provide packages for two configurations:
- **`core`**: Contains only the Core module (`vclib::core`), with bundled Eigen, MapBox Earcut, STB, poolSTL, `nlohmann_json`, and `fastgltf`. Qt is optional (if Qt 6.7+ is not installed on your system, `vclib::core` works without Qt support).
- **`all`**: Contains the Core (`vclib::core`), External (`vclib::external`), and Render (`vclib::render`) modules. The Render module in this package is compiled using `bgfx` as the backend (with bundled `bgfx`, `glfw`, and `imgui`) and **Qt 6.7** support.

*Note: Only link the module targets your project needs (`vclib::core`, `vclib::external`, `vclib::render`, or `vclib::vclib` for all modules in the archive). On Linux/macOS, you only need to install the system dependencies of the modules you use (for instance, using `vclib::core` or `vclib::external` from the `all` archive does not require Qt or X11/OpenGL/Wayland). If your project links `vclib::render` from the `all` archive, **Qt 6.7 or later** is required on all platforms (Windows, macOS, and Linux); see the "System Dependencies" section below.*

Once downloaded and extracted, use `find_package`:

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

# Find the VCLib package
find_package(vclib REQUIRED)

add_executable(my_project main.cpp)
target_link_libraries(my_project PRIVATE vclib::vclib)
```

*Note: Unless you extract the package in a standard system path, you need to tell CMake where to find it by passing `-DCMAKE_PREFIX_PATH=/path/to/extracted/vclib` (or `-Dvclib_DIR=/path/to/extracted/vclib/lib/cmake/vclib`) during configuration.*

#### Using FetchContent (Build from Source)
If you prefer to download and build the library at configuration time, you can use `FetchContent`:

```cmake
cmake_minimum_required(VERSION 3.24)
project(my_project LANGUAGES CXX)

include(FetchContent)

# enable any of the vclib modules you require here:
set(VCLIB_BUILD_MODULE_EXTERNAL OFF)
set(VCLIB_BUILD_MODULE_RENDER OFF)

FetchContent_Declare(
    vclib
    GIT_REPOSITORY https://github.com/cnr-isti-vclab/vclib.git
    GIT_TAG        origin/main) # or a specific tag

FetchContent_MakeAvailable(vclib)

add_executable(my_project main.cpp)
target_link_libraries(my_project PRIVATE vclib::vclib)
```

#### Using add_subdirectory (Build from Source)
Alternatively, clone the repository directly into your project directory (or add it as a git submodule) and include it:

```bash
cd /path/to/your/project
git clone --recursive https://github.com/cnr-isti-vclab/vclib
```

```cmake
# enable any of the vclib modules you require here:
set(VCLIB_BUILD_MODULE_EXTERNAL OFF)
set(VCLIB_BUILD_MODULE_RENDER OFF)

add_subdirectory(vclib)

add_executable(my_target main.cpp)
target_link_libraries(my_target PRIVATE vclib::vclib)
```

---

### 3. Header-only Usage (Core Module)

If you only need the **Core** module, you can also use VCLib as a header-only library without involving CMake targets.

You just need to add the VCLib `include` directory and the bundled Eigen, MapBox Earcut, and poolSTL directories (or `include/vclib/3rdparty/` when using an installed `core` archive) to your project's include path:

```cmake
target_include_directories(my_target PRIVATE 
    path/to/vclib/3rdparty/eigen-5.0.1/ # or your favorite Eigen version
    path/to/vclib/3rdparty/earcut.hpp-2.2.3/include/
    path/to/vclib/3rdparty/poolSTL-0.3.5/include/
    path/to/vclib/vclib/core/include/
)
```

---

### 4. System Dependencies 

*This section applies only if you are building VCLib from source or using the pre-compiled archives (`.zip`/`.tar.gz`). If you used the global installers (Homebrew, `.deb`, `.rpm`, `.exe`), these dependencies are already handled for you.*

VCLib bundles some core dependencies (like Eigen, MapBox Earcut, STB). For other dependencies, the requirements vary depending on your Operating System and the modules you want to use. You can also disable the automatic download of dependencies by setting `VCLIB_ALLOW_<dependency>` to `OFF`.

**Windows Users**: When building from source, CMake automatically downloads and builds all required third-party dependencies (including CGAL, Embree, bgfx, and GLFW). Pre-built `all` archives also bundle them; **only Qt 6.7 or later** needs to be installed separately if you link `vclib::render` from a pre-built archive/installer (or if you want Qt support when building from source).

**Linux and macOS Users**: VCLib relies on the system package manager (e.g., `apt` on Ubuntu/Debian, `brew` on macOS) to provide some libraries. Below is the exhaustive list of system dependencies:

#### Core Module
- **Linux Only (Recommended)**: `libtbb-dev` (Ubuntu/Debian)
  *VCLib uses C++17 Parallel STL for performance. Since `libstdc++` requires TBB for parallel STL, installing it is highly recommended on Linux. On macOS and Windows, parallel STL is supported without TBB. If TBB is not found, VCLib will fallback to a thread-pool implementation ([poolSTL](https://github.com/alugowski/poolSTL)).*

#### Render Module
- **Qt** is optional when building VCLib from source (set `VCLIB_ALLOW_SYSTEM_QT=OFF` to build without Qt support). The pre-built `all` release archives and installers are compiled with **Qt 6.7**, so applications linking `vclib::render` from those packages require **Qt 6.7 or later** on Windows, macOS, and Linux (`vclib::core` and `vclib::external` still work without Qt).
- **bgfx** is included in the installation by default when VCLib downloads the precompiled package or builds it from source (as in the release `all` archives). If VCLib uses a system installation of bgfx or you set `VCLIB_ALLOW_INSTALL_BGFX=OFF`, make bgfx available to the consuming project through `CMAKE_PREFIX_PATH` or set `bgfx_DIR` to the directory containing `bgfxConfig.cmake`.
- **Linux Only (Mandatory)**: `freeglut3-dev libgl1-mesa-dev libxi-dev libxinerama-dev libxcursor-dev libxrandr-dev libwayland-dev wayland-protocols libxkbcommon-dev` (Ubuntu/Debian; `mesa-vulkan-drivers` is also recommended for Vulkan support)
  *Required for windowing and BGFX rendering on Linux (both when building from source and when linking `vclib::render` from the pre-compiled Linux `all` archive, whose bundled `bgfx` and `glfw` are compiled with X11 and Wayland support). On macOS and Windows, the necessary windowing frameworks are already provided natively by the OS.*

#### External Module
If you enable the External module, you must install the following dependencies on both Linux and macOS:
- **For CGAL and libigl (Mandatory)**:
  - Ubuntu/Debian: `libgmp-dev libmpfr-dev`
  - macOS: `gmp mpfr`
- **For Embree (Mandatory)**:
  - Ubuntu/Debian: `libembree-dev`
  - macOS: `embree`

## Python

WORK IN PROGRESS

## Third-party Code

The sources of VCLib include the following third-party code, under its own licenses. The notices are in the files or in the folders of each one.

| Module | Code | License |
| --- | --- | --- |
| Core | [Eigen](https://eigen.tuxfamily.org) | MPL2 |
| Core | [earcut.hpp](https://github.com/mapbox/earcut.hpp) | ISC |
| Core | [poolSTL](https://github.com/alugowski/poolSTL) | BSD 2-Clause, MIT or Boost 1.0 |
| Core | [MikkTSpace](https://github.com/mmikk/MikkTSpace), by Morten S. Mikkelsen, modified to be header-only | zlib |
| Render | Text and ImGui rendering of [bgfx](https://github.com/bkaradzic/bgfx), modified | BSD 2-Clause |
| Render | [UTF-8 decoder](http://bjoern.hoehrmann.de/utf-8/decoder/dfa/), by Bjoern Hoehrmann | MIT |
| Render | sdf, by Mikko Mononen and Stefan Gustavson | MIT |
| Render | [IconFontCppHeaders](https://github.com/juliettef/IconFontCppHeaders) | MIT |
| Render | [Qt-RangeSlider](https://github.com/ThisIsClark/Qt-RangeSlider), adapted | MIT |
| Render | Roboto and Droid Sans fonts | Apache 2.0 |
| Render | [Visual Studio Code Codicons](https://github.com/microsoft/vscode-codicons) font | CC BY 4.0 |
