# VCLib Standalone Examples & Testing

This directory contains the infrastructure for testing VCLib as an external dependency, as well as a ready-to-use template project for new users.

## 1. Automated Integration Tests

The root `CMakeLists.txt` in this directory is a unified project designed to test how VCLib is consumed by external projects. Instead of duplicating the example source code, it compiles the original examples of the `../core/`, `../external/` and `../render/` directories. Only the core ones are enabled by default: use `VCLIB_STANDALONE_BUILD_EXTERNAL` and `VCLIB_STANDALONE_BUILD_RENDER` for the others.

### Configuration Modes

You can configure this project to test two different integration methods:

#### `find_package`
Tests the consumption of VCLib through an installed version on the system.
```bash
mkdir build && cd build
cmake .. -DVCLIB_STANDALONE_USE_FETCHCONTENT=OFF -DCMAKE_PREFIX_PATH=/path/to/your/vclib/install
cmake --build .
ctest --output-on-failure
```

#### `FetchContent` (Default)
Tests the consumption of VCLib as a part of the project, with the sources of this repository.
```bash
mkdir build && cd build
cmake ..
cmake --build .
ctest --output-on-failure
```

## 2. Template Projects

If you are looking for a quick, ready-to-use boilerplate to start a new project with VCLib, check out these directories:

- `core-template-project`
- `external-template-project`
- `render-template-project-mesh-viewer`
- `render-template-project-custom-shader`

Each one contains a minimal self-contained `CMakeLists.txt` and a `main.cpp`, and fetches VCLib via `FetchContent`. You can copy the folder anywhere on your computer and start coding immediately!

## CI Testing

These tests can be started manually on GitHub Actions, on:
- **Ubuntu** (x86_64 and ARM)
- **macOS** (Apple Silicon)
- **Windows** (x86_64)

There is one workflow for each way of getting VCLib: [Archive](../../.github/workflows/StandaloneExamples_Archive.yml), [FetchContent](../../.github/workflows/StandaloneExamples_FetchContent.yml) and [Installer](../../.github/workflows/StandaloneExamples_Installer.yml).

## License

These examples are provided under the same license as VCLib (MPL 2.0).
