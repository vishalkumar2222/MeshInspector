#pragma once

#include <array>
#include <string>
#include <vector>

namespace MeshInspector {

// Represents a 3D point
struct Vertex {
    float x;
    float y;
    float z;

    bool operator==(const Vertex& other) const {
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
    Vertex min;
    Vertex max;
};

// Mesh class for storing and inspecting 3D triangle meshes
class Mesh {
public:
    Mesh() = default;

    // Add a vertex and return its index
    unsigned int addVertex(float x, float y, float z);
    unsigned int addVertex(const Vertex& v);

    // Add a triangular face by vertex indices
    bool addFace(unsigned int v0, unsigned int v1, unsigned int v2);

    // Accessors
    const std::vector<Vertex>& getVertices() const;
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
    float getSurfaceArea() const;

    // Clear all data
    void clear();

private:
    std::vector<Vertex> m_vertices;
    std::vector<Face>   m_faces;
};

} // namespace MeshInspector
