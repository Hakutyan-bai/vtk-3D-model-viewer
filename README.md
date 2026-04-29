# ModelScope3D

Desktop 3D model viewer built with Qt Widgets and VTK. The application supports:

- OBJ loading
- STL loading
- Surface and wireframe display modes
- Gradient background presets
- Model metadata inspection
- Drag and drop import

## Project Layout

- `CMakeLists.txt`: build configuration
- `src/`: application logic
- `ui/`: Qt Designer UI
- `resources/`: stylesheet resource

## Build Requirements

You need a matching Qt and VTK toolchain.

Current local machine status on 2026-04-23:

- `F:\VTK-9.4\VTK-build` was built with `Visual Studio 17 2022`
- `C:\Qt\6.11.0` currently exposes `mingw_64`
- The usable VTK package path for this project is `F:\VTK-9.4\VTK-build\lib\cmake\vtk-9.4`

That means the code is ready, but this machine cannot link the app with the current installed pair because Qt and VTK were built with different C++ toolchains.

## Clean VTK Reconfiguration

A clean VTK configuration has been generated in the workspace:

- Build tree: `F:\VTK-Project\vtk-build-msvc`
- Future install tree: `F:\VTK-Project\vtk-install-msvc`

This new configuration uses:

- `Visual Studio 17 2022`
- `Qt 6.11.0 msvc2022_64`
- internal `VTK::nlohmannjson`
- internal `VTK::libproj`
- internal `VTK::sqlite`
- `STDThread` instead of `TBB`

Reusable scripts:

- `scripts/configure-vtk-msvc.ps1`
- `scripts/build-vtk-msvc.ps1`
- `scripts/build-app-msvc.ps1`
- `scripts/deploy-app-msvc.ps1`
- `scripts/run-modelscope3d.ps1`

## Recommended Build Paths

### Option A: Keep the existing VTK build

Install a matching Qt kit such as:

- `C:\Qt\6.11.0\msvc2022_64`

Then configure with:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" `
  -DVTK_DIR=F:/VTK-Project/vtk-build-msvc/lib/cmake/vtk-9.4 `
  -DQt6_DIR=C:/Qt/6.11.0/msvc2022_64/lib/cmake/Qt6
cmake --build build --config Release
```

Quick run:

```powershell
powershell -ExecutionPolicy Bypass -File F:\VTK-Project\scripts\deploy-app-msvc.ps1
powershell -ExecutionPolicy Bypass -File F:\VTK-Project\scripts\run-modelscope3d.ps1
```

### Option B: Keep the existing Qt MinGW kit

Rebuild VTK with the same MinGW toolchain and Qt kit, then point `VTK_DIR` at that new VTK build.

## Notes

- The viewer uses `QVTKRenderWidget` and `vtkGenericOpenGLRenderWindow`
- `OBJ` and `STL` are normalized through a clean, triangulate, and normal-generation pipeline before rendering
- The UI theme is a custom dark industrial design tuned for desktop inspection workflows
