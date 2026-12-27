# Mesh Inspector

A Windows application for looking at and cutting through 3D meshes. This repository
holds the downloads; the source code is at
[vishalkumar2222/MeshInspector](https://github.com/vishalkumar2222/MeshInspector).

![A clipped pipe with its element edges on the cut](images/clipped-pipe.png)

## Download

Get the zip from the **Releases** page, extract all of it, and run `MeshInspector.exe`.
Nothing is installed. To remove it, delete the folder.

It needs 64-bit Windows 10 or 11 and a graphics driver with OpenGL 3.2 or newer.

The application is not signed, so Windows may show a warning when you first start it.

## What it does

- Opens STL files (`.stl`) and Nastran files (`.nas`, `.bdf`, `.dat`)
- Clips the mesh with X, Y and Z planes, and fills the cut
- Shows the element edges on the surface and on the cut
- Shows the mesh from the front, right, top or an isometric direction
- Lists vertices, cells, size and, for surface meshes, boundary edges and aspect ratio

Two small meshes to try are in the `samples` folder of the download.

![The sample torus](images/torus.png)

## Known limits

- This is an early version.
- Cuts are filled only if the mesh is closed. One hole or one reversed face turns filling off.
- From Nastran files it reads `GRID`, `CTRIA3`, `CQUAD4`, `CTETRA`, `CHEXA`, `CPENTA` and
  `CPYRAM`. Local coordinate systems and `INCLUDE` files are not supported.

## License

Mesh Inspector is under the MIT License; see `LICENSE.txt` in the download.

It uses Qt and VTK. See [THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt);
the full license texts are in the `licenses` folder of the download.
