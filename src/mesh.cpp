#include "meshinspector/mesh.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace MeshInspector {

unsigned int Mesh::addVertex(double x, double y, double z) {
    m_vertices.push_back({x, y, z});
    return static_cast<unsigned int>(m_vertices.size() - 1);
}

unsigned int Mesh::addVertex(const Point3D& v) {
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

const std::vector<Point3D>& Mesh::getVertices() const {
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

double Mesh::getSurfaceArea() const {
    double area = 0.0f;

    for (const auto& face : m_faces) {
        const Point3D& a = m_vertices[face.v0];
        const Point3D& b = m_vertices[face.v1];
        const Point3D& c = m_vertices[face.v2];

        // Edge vectors
        double abX = b.x - a.x;
        double abY = b.y - a.y;
        double abZ = b.z - a.z;

        double acX = c.x - a.x;
        double acY = c.y - a.y;
        double acZ = c.z - a.z;

        // Cross product
        double crossX = abY * acZ - abZ * acY;
        double crossY = abZ * acX - abX * acZ;
        double crossZ = abX * acY - abY * acX;

        area += 0.5 * std::sqrt(crossX * crossX + crossY * crossY + crossZ * crossZ);
    }

    return area;
}

void Mesh::clear() {
    m_vertices.clear();
    m_faces.clear();
}

} // namespace MeshInspector
