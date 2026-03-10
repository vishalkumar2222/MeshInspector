#include "meshinspector/mesh.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace MeshInspector {

unsigned int Mesh::addVertex(float x, float y, float z) {
    m_vertices.push_back({x, y, z});
    return static_cast<unsigned int>(m_vertices.size() - 1);
}

unsigned int Mesh::addVertex(const Vertex& v) {
    return addVertex(v.x, v.y, v.z);
}

bool Mesh::addFace(unsigned int v0, unsigned int v1, unsigned int v2) {
    const auto count = static_cast<unsigned int>(m_vertices.size());
    if (v0 >= count || v1 >= count || v2 >= count) {
        return false;
    }
    m_faces.push_back({v0, v1, v2});
    return true;
}

const std::vector<Vertex>& Mesh::getVertices() const {
    return m_vertices;
}

const std::vector<Face>& Mesh::getFaces() const {
    return m_faces;
}

std::size_t Mesh::getVertexCount() const {
    return m_vertices.size();
}

std::size_t Mesh::getFaceCount() const {
    return m_faces.size();
}

bool Mesh::isEmpty() const {
    return m_vertices.empty() && m_faces.empty();
}

bool Mesh::isValid() const {
    const auto count = static_cast<unsigned int>(m_vertices.size());
    for (const auto& face : m_faces) {
        if (face.v0 >= count || face.v1 >= count || face.v2 >= count) {
            return false;
        }
    }
    return true;
}

BoundingBox Mesh::getBoundingBox() const {
    if (m_vertices.empty()) {
        throw std::runtime_error("Cannot compute bounding box of an empty mesh");
    }

    BoundingBox box;
    box.min = m_vertices[0];
    box.max = m_vertices[0];

    for (const auto& v : m_vertices) {
        box.min.x = std::min(box.min.x, v.x);
        box.min.y = std::min(box.min.y, v.y);
        box.min.z = std::min(box.min.z, v.z);

        box.max.x = std::max(box.max.x, v.x);
        box.max.y = std::max(box.max.y, v.y);
        box.max.z = std::max(box.max.z, v.z);
    }

    return box;
}

float Mesh::getSurfaceArea() const {
    float area = 0.0f;

    for (const auto& face : m_faces) {
        const Vertex& a = m_vertices[face.v0];
        const Vertex& b = m_vertices[face.v1];
        const Vertex& c = m_vertices[face.v2];

        // Edge vectors
        float abX = b.x - a.x;
        float abY = b.y - a.y;
        float abZ = b.z - a.z;

        float acX = c.x - a.x;
        float acY = c.y - a.y;
        float acZ = c.z - a.z;

        // Cross product
        float crossX = abY * acZ - abZ * acY;
        float crossY = abZ * acX - abX * acZ;
        float crossZ = abX * acY - abY * acX;

        area += 0.5f * std::sqrt(crossX * crossX + crossY * crossY + crossZ * crossZ);
    }

    return area;
}

void Mesh::clear() {
    m_vertices.clear();
    m_faces.clear();
}

} // namespace MeshInspector
