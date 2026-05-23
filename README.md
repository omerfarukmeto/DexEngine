# DX12 Game Engine

A small DirectX 12 game engine starter for Windows.

## Current Milestone

- Win32 application entry point and message loop
- Resizable native window
- Direct3D 12 device, command queue, swap chain, render targets, command list, and fence
- Animated clear color so the renderer has an immediate visible heartbeat

## Build

Open `DX12GameEngine.sln` in Visual Studio 2022 and build the `x64` target.

If you want to use Visual Studio's **Open Folder** flow instead, open this repository folder and Visual Studio will use `CMakeLists.txt`.

If Visual Studio asks to install missing components, install the items from `.vsconfig`. The important workload is **Desktop development with C++**.

### VS Code

Open the repository folder in VS Code:

```text
C:\Users\ofaru\Documents\DX12 Game Engine
```

Then use:

- `Ctrl+Shift+B` to build Debug
- `F5` to build and debug
- Terminal > Run Task > `Run Debug` to build and run

The `.vscode` tasks use the Visual Studio 2022 MSBuild toolchain directly.

From PowerShell, if MSBuild is available:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" .\DX12GameEngine.sln /p:Configuration=Debug /p:Platform=x64
```

The executable is written to:

```text
bin\x64\Debug\DX12GameEngine.exe
```

## Next Milestones

1. Add shader compilation and a triangle pipeline.
2. Introduce frame resources instead of waiting for the GPU every frame.
3. Add input, camera, timing, and entity/component foundations.
4. Add asset loading, mesh upload helpers, and texture descriptors.
