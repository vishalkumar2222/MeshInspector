#include "meshinspector/mesh.h"

#include <gtest/gtest.h>
#include <cmath>
#include <stdexcept>

using namespace MeshInspector;

// ─── Mesh default state ───────────────────────────────────────────────────────

TEST(MeshTest, DefaultMeshIsEmpty) {
    Mesh mesh;
    EXPECT_TRUE(mesh.isEmpty());
    EXPECT_EQ(mesh.getVertexCount(), 0u);
    EXPECT_EQ(mesh.getFaceCount(), 0u);
}

TEST(MeshTest, DefaultMeshIsValid) {
    Mesh mesh;
    EXPECT_TRUE(mesh.isValid());
}

// ─── Vertex management ────────────────────────────────────────────────────────

TEST(MeshTest, AddVertexReturnsCorrectIndex) {
    Mesh mesh;
    EXPECT_EQ(mesh.addVertex(0.0f, 0.0f, 0.0f), 0u);
    EXPECT_EQ(mesh.addVertex(1.0f, 0.0f, 0.0f), 1u);
    EXPECT_EQ(mesh.addVertex(0.0f, 1.0f, 0.0f), 2u);
}

TEST(MeshTest, AddVertexStruct) {
    Mesh mesh;
    Vertex v{1.0f, 2.0f, 3.0f};
    unsigned int idx = mesh.addVertex(v);
    EXPECT_EQ(idx, 0u);
    EXPECT_EQ(mesh.getVertices()[0], v);
}

TEST(MeshTest, VertexCountIncrementsCorrectly) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    EXPECT_EQ(mesh.getVertexCount(), 2u);
}

// ─── Face management ─────────────────────────────────────────────────────────

TEST(MeshTest, AddFaceSucceedsWithValidIndices) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);

    EXPECT_TRUE(mesh.addFace(0, 1, 2));
    EXPECT_EQ(mesh.getFaceCount(), 1u);
}

TEST(MeshTest, AddFaceFailsWithOutOfRangeIndices) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);

    EXPECT_FALSE(mesh.addFace(0, 1, 2));
    EXPECT_EQ(mesh.getFaceCount(), 0u);
}

TEST(MeshTest, FaceDataIsStoredCorrectly) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);
    mesh.addFace(0, 1, 2);

    const Face& f = mesh.getFaces()[0];
    EXPECT_EQ(f.v0, 0u);
    EXPECT_EQ(f.v1, 1u);
    EXPECT_EQ(f.v2, 2u);
}

// ─── isEmpty ─────────────────────────────────────────────────────────────────

TEST(MeshTest, IsEmptyFalseAfterAddingVertex) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    EXPECT_FALSE(mesh.isEmpty());
}

TEST(MeshTest, IsEmptyFalseAfterAddingFace) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);
    mesh.addFace(0, 1, 2);
    EXPECT_FALSE(mesh.isEmpty());
}

// ─── isValid ─────────────────────────────────────────────────────────────────

TEST(MeshTest, MeshWithValidFacesIsValid) {
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);
    mesh.addFace(0, 1, 2);
    EXPECT_TRUE(mesh.isValid());
}

// ─── Bounding box ────────────────────────────────────────────────────────────

TEST(MeshTest, BoundingBoxEmptyMeshThrows) {
    Mesh mesh;
    EXPECT_THROW(mesh.getBoundingBox(), std::runtime_error);
}

TEST(MeshTest, BoundingBoxSingleVertex) {
    Mesh mesh;
    mesh.addVertex(3.0f, 4.0f, 5.0f);
    auto box = mesh.getBoundingBox();
    EXPECT_FLOAT_EQ(box.min.x, 3.0f);
    EXPECT_FLOAT_EQ(box.min.y, 4.0f);
    EXPECT_FLOAT_EQ(box.min.z, 5.0f);
    EXPECT_FLOAT_EQ(box.max.x, 3.0f);
    EXPECT_FLOAT_EQ(box.max.y, 4.0f);
    EXPECT_FLOAT_EQ(box.max.z, 5.0f);
}

TEST(MeshTest, BoundingBoxMultipleVertices) {
    Mesh mesh;
    mesh.addVertex(-1.0f, -2.0f, -3.0f);
    mesh.addVertex( 4.0f,  5.0f,  6.0f);
    mesh.addVertex( 0.0f,  0.0f,  0.0f);

    auto box = mesh.getBoundingBox();
    EXPECT_FLOAT_EQ(box.min.x, -1.0f);
    EXPECT_FLOAT_EQ(box.min.y, -2.0f);
    EXPECT_FLOAT_EQ(box.min.z, -3.0f);
    EXPECT_FLOAT_EQ(box.max.x,  4.0f);
    EXPECT_FLOAT_EQ(box.max.y,  5.0f);
    EXPECT_FLOAT_EQ(box.max.z,  6.0f);
}

// ─── Surface area ────────────────────────────────────────────────────────────

TEST(MeshTest, SurfaceAreaEmptyMeshIsZero) {
    Mesh mesh;
    EXPECT_FLOAT_EQ(mesh.getSurfaceArea(), 0.0f);
}

TEST(MeshTest, SurfaceAreaUnitTriangle) {
    // Right triangle in the XY plane with legs of length 1
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);
    mesh.addFace(0, 1, 2);

    EXPECT_NEAR(mesh.getSurfaceArea(), 0.5f, 1e-5f);
}

TEST(MeshTest, SurfaceAreaTwoTriangles) {
    // Two unit right triangles forming a unit square, total area = 1
    Mesh mesh;
    mesh.addVertex(0.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 0.0f, 0.0f);
    mesh.addVertex(1.0f, 1.0f, 0.0f);
    mesh.addVertex(0.0f, 1.0f, 0.0f);
    mesh.addFace(0, 1, 2);
    mesh.addFace(0, 2, 3);

    EXPECT_NEAR(mesh.getSurfaceArea(), 1.0f, 1e-5f);
}

// ─── Clear ───────────────────────────────────────────────────────────────────

TEST(MeshTest, ClearResetsAllData) {
    Mesh mesh;
    mesh.addVertex(1.0f, 2.0f, 3.0f);
    mesh.addVertex(4.0f, 5.0f, 6.0f);
    mesh.addVertex(7.0f, 8.0f, 9.0f);
    mesh.addFace(0, 1, 2);

    mesh.clear();

    EXPECT_TRUE(mesh.isEmpty());
    EXPECT_EQ(mesh.getVertexCount(), 0u);
    EXPECT_EQ(mesh.getFaceCount(), 0u);
}
