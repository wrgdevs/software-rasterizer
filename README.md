# Software Rasterizer

A from-scratch software 3D rasterizer written in C++ with SDL2 and ImGui.
This project implements a custom rendering pipeline that transforms 3D models into shaded 2D images using CPU-side rasterization, barycentric interpolation, z-buffering, texture sampling, normal mapping, and specular lighting.

## Demo

### Textured Rendering

![Textured Rendering](screenshots/textured.png)

### Normal Mapping

![Normal Mapping](screenshots/normal_map.png)

### Specular Mapping

![Specular Mapping](screenshots/specular.png)

### Wireframe / Debug View

![Wireframe View](screenshots/wireframe.png)

## Features

* Built a full software rasterization pipeline from model loading to final pixel output
* Implemented triangle rasterization using barycentric coordinates
* Added z-buffering for correct depth testing
* Implemented diffuse texture mapping with TGA texture support
* Added normal mapping for detailed lighting without increasing mesh complexity
* Added specular mapping for material highlights
* Implemented Phong-style lighting with ambient, diffuse, and specular components
* Added backface culling for improved rendering performance
* Integrated ImGui controls for real-time rendering parameter adjustment
* Added debug visualization modes for inspecting render output
* Built OBJ model loading support
* Used SDL2 for window creation, input, and final framebuffer display

## Technical Highlights

### Software Rasterization

The renderer manually projects 3D geometry onto the screen and fills triangles on the CPU. Each pixel is tested against a z-buffer before being shaded and written to the framebuffer.

### Barycentric Interpolation

Triangle coverage and per-pixel attributes are computed using barycentric coordinates, allowing smooth interpolation of depth, texture coordinates, normals, and lighting data across each triangle.

### Texture, Normal, and Specular Mapping

The rasterizer supports multiple texture maps:

* Diffuse maps for surface color
* Normal maps for detailed lighting
* Specular maps for highlight intensity

This allows the renderer to produce more detailed results without requiring high-poly geometry.

### Lighting

The shading model combines ambient, diffuse, and specular lighting to produce real-time material response. ImGui controls allow lighting parameters to be adjusted while the renderer is running.

### Debug Views

The renderer includes visual debugging modes for inspecting intermediate rendering data such as:

* Wireframe overlay
* Normal map visualization
* Specular map visualization
* Depth buffer visualization

## Tech Stack

* C++
* SDL2
* ImGui
* TGAImage
* OBJ model loading

## Project Structure

```text
software-rasterizer/
├── screenshots/
│   ├── textured.png
│   ├── normal_map.png
│   ├── specular.png
│   └── wireframe.png
│
├── Model/
│   ├── head.obj
│   ├── head.tga
│   ├── head_nm.tga
│   └── head_spec.tga
│
├── UI/
│   └── ImGui source files
│
├── Renderer.cpp
├── Renderer.h
├── ShaderProgram.cpp
├── ShaderProgram.h
├── Model.cpp
├── Model.h
├── ReadObj.cpp
├── ReadObj.h
├── Matrix.cpp
├── Matrix.h
├── TGAImage.cpp
├── TGAImage.h
├── Structs.cpp
├── Structs.h
├── Wireframe.cpp
├── Wireframe.h
├── World.cpp
├── World.h
└── Rasterizer.cpp
```

## Build

Requirements:

* SDL2 development libraries
* C++17 or newer

Since this repository is source-only, create a new Visual Studio C++ project and add the source files from this repository.

Recommended configuration:

```text
Configuration: Release
Platform: x64
C++ Standard: C++17 or newer
```

Make sure SDL2 include and library directories are configured in your project settings.

## Controls

Controls may vary depending on the current build configuration, but the renderer supports real-time interaction through the SDL2 window and ImGui interface.

Use the ImGui panel to adjust rendering options such as:

* Shading mode
* Lighting intensity
* Specular strength
* Exposure
* Wireframe overlay
* Backface culling
* Debug visualization modes

## Future Improvements

* Perspective-correct interpolation for texture coordinates and normals
* Near-plane clipping
* Tangent-space normal mapping with computed TBN basis
* Multi-light support
* Shadow mapping
* MSAA or supersampling anti-aliasing
* Cross-platform CMake build system

## License

This project is licensed under the MIT License.