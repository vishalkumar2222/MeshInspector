#pragma once
#include  <vector>
#include <cmath>
#include <cstdint>

    namespace meshcore {

        struct Vec3 {
            double x = 0.0;
            double y = 0.0;
            double z = 0.0;
            Vec3() = default;
            Vec3(double x, double y, double z) : x(x), y(y), z(z) {}
        };

        inline Vec3 operator-(const Vec3& lhs, const Vec3& rhs) {
            return {lhs.x - rhs.x, lhs.y - rhs.y, lhs.z - rhs.z};
        }

        inline Vec3 Cross(const Vec3& lhs, const Vec3& rhs) {
            return {
            lhs.y * rhs.z - lhs.z * rhs.y,
            lhs.z * rhs.x - lhs.x * rhs.z,
            lhs.x * rhs.y - lhs.y * rhs.x
            };
        }

        inline double Dot(const Vec3& lhs, const Vec3& rhs) {
            return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
        }

        inline double Length(const Vec3& vec) {
            return std::sqrt(Dot(vec, vec));
        }

        inline double Distance(const Vec3& lhs, const Vec3& rhs) {
            return Length(lhs - rhs);
        }

        using VertexId = uint32_t;
        using CellId = uint32_t;

        enum class CellType: uint8_t {
            Unknown = 0,
            Line = 1,
            Triangle = 2,
            Quad = 3,
            Polygon = 4,
            Tetra = 5,
            Hexa = 6,
            Prism = 7,
            Pyramid = 8
        };

        struct Vertex {
            Vec3 position;
        };

        struct Cell {
            CellType type = CellType::Unknown;
            std::vector<VertexId> indices;
            uint32_t original_id = 0;
        };

        struct Bounds {
            Vec3 min;
            Vec3 max;
            bool valid = false;
        };

        class Mesh {
            public:
            Mesh(const std::vector<Vertex>& vertices, const std::vector<Cell>& cells, const Bounds& bounds);
            Mesh();
            void SetVertices(const std::vector<Vertex>& vertices);
            void SetCells(const std::vector<Cell>& cells);
            void SetBounds(const Bounds& bounds);
            void Clear();
            bool Empty() const;
        private:
            std::vector<Vertex> vertices_;
            std::vector<Cell> cells_;
            Bounds bounds_;
        };
    } // meshcore