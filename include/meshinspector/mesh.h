#pragma once

#include <array>
#include <string>
#include <vector>

namespace MeshInspector {

// Represents a 3D point
struct Point3D {
    double x;
    double y;
    double z;

    bool operator==(const Point3D& other) const {
        return x == other.x && y == other.y && z == other.z;
    }
};

// Represents a triangular face defined by three vertex indices
struct Face {
    unsigned int v0;
    unsigned int v1;
    unsigned int v2;

    bool operator==(const Face& other) const {
        return v0 == other.v0 && v1 == other.v1 && v2 == other.v2;
    }
};

// Axis-aligned bounding box
struct BoundingBox {
    Point3D min;
    Point3D max;
};

// Mesh class for storing and inspecting 3D triangle meshes
class Mesh {
public:
    Mesh() = default;

    // Add a vertex and return its index
    unsigned int addVertex(double x, double y, double z);
    unsigned int addVertex(const Point3D& v);

    // Add a triangular face by vertex indices
    bool addFace(unsigned int v0, unsigned int v1, unsigned int v2);

    // Accessors
    const std::vector<Point3D>& getVertices() const;
    const std::vector<Face>& getFaces() const;

    std::size_t getVertexCount() const;
    std::size_t getFaceCount() const;

    // Check if the mesh has no vertices and no faces
    bool isEmpty() const;

    // Validate that all face indices reference existing vertices
    bool isValid() const;

    // Compute axis-aligned bounding box (requires at least one vertex)
    BoundingBox getBoundingBox() const;

    // Compute the surface area of the mesh
    double getSurfaceArea() const;

    // Clear all data
    void clear();

private:
    std::vector<Point3D> m_vertices;
    std::vector<Face>   m_faces;
};

} // namespace MeshInspector
