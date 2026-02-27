# STEP File Viewer

A lightweight 3D CAD file viewer for STEP (.stp/.step) files using OpenCASCADE and OpenGL rendering.

## Features

- 📂 Load and display STEP files
- 🔄 Interactive 3D navigation (rotate, zoom, pan)
- 🎨 Hardware-accelerated OpenGL rendering
- 📦 Automatic mesh triangulation
- 💡 Real-time lighting and shading

## Screenshots

![STEP Viewer Demo](assets/screenshot.png)

## Prerequisites

- **Windows OS** (Windows 10/11 recommended)
- **Visual Studio 2015 or later** (VC14+ toolchain)
- **OpenCASCADE 7.9.3** (vc14-64 build)
- **OpenGL** (included with Windows)

## OpenCASCADE Version

This project uses **OpenCASCADE Technology (OCCT) 7.9.3** with Visual C++ 14 (64-bit) binaries.

Download OpenCASCADE from: https://dev.opencascade.org/release

## Installation

1. **Clone the repository**

2. **Install OpenCASCADE 7.9.3**
- Download and install to `C:\opencascade-7.9.3-vc14-64\` or update the include/lib paths in the project settings
- Ensure the `bin` folder is in your system PATH or copy required DLLs to the output directory

3. **Open the project**
- Open `ConsoleApplication1.sln` in Visual Studio
- Select `Release` or `Debug` configuration
- Build the solution (`Ctrl+Shift+B`)

4. **Run the application**
- Update the file path in `main()` to point to your STEP file
- Press `F5` to run

## Usage

### Controls

| Action | Control |
|--------|---------|
| **Rotate Model** | Left Mouse Button + Drag |
| **Zoom In/Out** | Right Mouse Button + Drag (vertical) |
| **Zoom In/Out** | Mouse Wheel Scroll |

### Loading Your Own Files

Edit the file path in `ConsoleApplication1.cpp` (line ~384):

## Dependencies

### OpenCASCADE Libraries Used

- **Core Libraries**: TKernel, TKMath, TKBRep, TKTopAlgo, TKMesh
- **Geometry Libraries**: TKG3d, TKG2d
- **Modeling Libraries**: TKBO, TKPrim, TKShHealing, TKFeat, TKFillet
- **Data Exchange**: TKXSBase, TKDESTEP (STEP import/export)

### System Libraries

- OpenGL (`opengl32.lib`)
- GLU (`glu32.lib`)
- GDI (`gdi32.lib`)

## Online STEP File Viewer

If you need a quick online viewer without installation, try:
🌐 **[3D Viewer Online](https://3dviewer.net/#)**

This web-based tool supports STEP, IGES, STL, OBJ, and many other 3D formats directly in your browser.

## Building from Source

### Requirements

- Visual Studio 2015-2022
- Windows SDK 10.0+
- C++14 compiler

### Build Steps

1. Ensure OpenCASCADE include directories are accessible
2. Ensure OpenCASCADE library directories are linked
3. Build configuration: `x64` platform, `Release` or `Debug`
4. Output: `ConsoleApplication1.exe`

## Troubleshooting

### Common Issues

**Problem**: Application crashes on startup  
**Solution**: Ensure OpenCASCADE DLLs are in PATH or copied to the executable directory

**Problem**: "Could not read STEP file" error  
**Solution**: Verify the file path is correct and the file is a valid STEP format

**Problem**: Blank/black window  
**Solution**: Check if your graphics driver supports OpenGL 2.0+

**Problem**: C26495 warning (uninitialized variable)  
**Solution**: Already fixed in NCollection_UBTree.hxx (see commit history)

## Performance Notes

- Large STEP files (>100MB) may take time to load and triangulate
- Mesh quality can be adjusted via `BRepMesh_IncrementalMesh` parameters (line ~106)
- Default deflection: `0.1` units (lower = finer mesh, slower rendering)

## License

This project is open source. See [LICENSE](LICENSE) for details.

OpenCASCADE Technology is licensed under LGPL 2.1 with exceptions. See [OCCT License](https://dev.opencascade.org/doc/overview/html/occt_public_license.html).

## Contributing

Contributions are welcome! Please feel free to submit issues or pull requests.

1. Fork the repository
2. Create your feature branch (`git checkout -b feature/amazing-feature`)
3. Commit your changes (`git commit -m 'Add amazing feature'`)
4. Push to the branch (`git push origin feature/amazing-feature`)
5. Open a Pull Request

## Acknowledgments

- [OpenCASCADE](https://www.opencascade.com/) - 3D modeling kernel
- [3D Viewer Online](https://3dviewer.net/) - Quick online 3D file viewer
- OpenGL - Graphics rendering

## Contact

**Author**: davychxn  
**Repository**: https://github.com/davychxn/STEP-FILE-VIEWER

---

⭐ If you find this project helpful, please consider giving it a star!
