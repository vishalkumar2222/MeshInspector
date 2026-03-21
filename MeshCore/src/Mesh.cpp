

#include "Mesh.h"

    namespace meshcore {
        Mesh::Mesh(const std::vector<Vertex> &vertices, const std::vector<Cell> &cells, const Bounds &bounds)
            :vertices_(vertices), cells_(cells), bounds_(bounds) {
        }

        Mesh::Mesh() {
        }

        void Mesh::SetVertices(const std::vector<Vertex> &vertices) {
            vertices_ = vertices;
        }

        void Mesh::SetCells(const std::vector<Cell> &cells) {
            cells_ = cells;
        }

        void Mesh::SetBounds(const Bounds &bounds) {
            bounds_ = bounds;
        }

        void Mesh::Clear() {
            vertices_.clear();
            cells_.clear();
            bounds_ = Bounds();
        }

        bool Mesh::Empty() const {
            return vertices_.empty() || cells_.empty();
        }
    } // meshcore