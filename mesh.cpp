#include "render_lab.h"

#include <cmath>

Mesh createCubeMesh(float halfSize) {
    Mesh mesh;

    mesh.vertices.push_back({createVec3(-halfSize, -halfSize, -halfSize),
                             normalizeVector(createVec3(-1.0f, -1.0f, -1.0f))});
    mesh.vertices.push_back({createVec3(halfSize, -halfSize, -halfSize),
                             normalizeVector(createVec3(1.0f, -1.0f, -1.0f))});
    mesh.vertices.push_back({createVec3(halfSize, halfSize, -halfSize),
                             normalizeVector(createVec3(1.0f, 1.0f, -1.0f))});
    mesh.vertices.push_back({createVec3(-halfSize, halfSize, -halfSize),
                             normalizeVector(createVec3(-1.0f, 1.0f, -1.0f))});
    mesh.vertices.push_back({createVec3(-halfSize, -halfSize, halfSize),
                             normalizeVector(createVec3(-1.0f, -1.0f, 1.0f))});
    mesh.vertices.push_back({createVec3(halfSize, -halfSize, halfSize),
                             normalizeVector(createVec3(1.0f, -1.0f, 1.0f))});
    mesh.vertices.push_back({createVec3(halfSize, halfSize, halfSize),
                             normalizeVector(createVec3(1.0f, 1.0f, 1.0f))});
    mesh.vertices.push_back({createVec3(-halfSize, halfSize, halfSize),
                             normalizeVector(createVec3(-1.0f, 1.0f, 1.0f))});

    mesh.triangles.push_back({4, 5, 6, 0});
    mesh.triangles.push_back({4, 6, 7, 0});
    mesh.triangles.push_back({1, 0, 3, 1});
    mesh.triangles.push_back({1, 3, 2, 1});
    mesh.triangles.push_back({1, 2, 6, 2});
    mesh.triangles.push_back({1, 6, 5, 2});
    mesh.triangles.push_back({0, 4, 7, 3});
    mesh.triangles.push_back({0, 7, 3, 3});
    mesh.triangles.push_back({3, 7, 6, 4});
    mesh.triangles.push_back({3, 6, 2, 4});
    mesh.triangles.push_back({0, 1, 5, 5});
    mesh.triangles.push_back({0, 5, 4, 5});

    mesh.edges.push_back({0, 1});
    mesh.edges.push_back({1, 2});
    mesh.edges.push_back({2, 3});
    mesh.edges.push_back({3, 0});
    mesh.edges.push_back({4, 5});
    mesh.edges.push_back({5, 6});
    mesh.edges.push_back({6, 7});
    mesh.edges.push_back({7, 4});
    mesh.edges.push_back({0, 4});
    mesh.edges.push_back({1, 5});
    mesh.edges.push_back({2, 6});
    mesh.edges.push_back({3, 7});

    return mesh;
}

Camera createDefaultCamera() {
    Camera camera = {};
    camera.position = createVec3(0.0f, 0.0f, 5.0f);
    camera.target = createVec3(0.0f, 0.0f, 0.0f);
    camera.up = createVec3(0.0f, 1.0f, 0.0f);
    camera.fieldOfViewDegrees = FIELD_OF_VIEW_DEGREES;
    camera.nearPlane = NEAR_PLANE;
    camera.farPlane = FAR_PLANE;
    return camera;
}

void recomputeSmoothNormals(Mesh &mesh) {
    for (Vertex &vertex : mesh.vertices) {
        vertex.normal = createVec3(0.0f, 0.0f, 0.0f);
    }

    for (const Triangle &triangle : mesh.triangles) {
        const Vec3 &first = mesh.vertices[triangle.first].position;
        const Vec3 &second = mesh.vertices[triangle.second].position;
        const Vec3 &third = mesh.vertices[triangle.third].position;


        Vec3 faceNormal = crossProduct(subtractVectors(second, first),
                                       subtractVectors(third, first));
        mesh.vertices[triangle.first].normal =
            addVectors(mesh.vertices[triangle.first].normal, faceNormal);
        mesh.vertices[triangle.second].normal =
            addVectors(mesh.vertices[triangle.second].normal, faceNormal);
        mesh.vertices[triangle.third].normal =
            addVectors(mesh.vertices[triangle.third].normal, faceNormal);
    }

    for (Vertex &vertex : mesh.vertices) {
        vertex.normal = normalizeVector(vertex.normal);
    }
}

Mesh createHardNormalCubeMesh(float halfSize) {
    Mesh mesh;
    float h = halfSize;
    Vec3 p000 = createVec3(-h, -h, -h);
    Vec3 p100 = createVec3(h, -h, -h);
    Vec3 p110 = createVec3(h, h, -h);
    Vec3 p010 = createVec3(-h, h, -h);
    Vec3 p001 = createVec3(-h, -h, h);
    Vec3 p101 = createVec3(h, -h, h);
    Vec3 p111 = createVec3(h, h, h);
    Vec3 p011 = createVec3(-h, h, h);

    auto addFace = [&mesh](const Vec3 &a, const Vec3 &b, const Vec3 &c,
                           const Vec3 &d, int faceIndex) {
        Vec3 normal = normalizeVector(crossProduct(subtractVectors(b, a),
                                                   subtractVectors(c, a)));
        int baseIndex = static_cast<int>(mesh.vertices.size());
        mesh.vertices.push_back({a, normal});
        mesh.vertices.push_back({b, normal});
        mesh.vertices.push_back({c, normal});
        mesh.vertices.push_back({d, normal});
        mesh.triangles.push_back({baseIndex, baseIndex + 1, baseIndex + 2, faceIndex});
        mesh.triangles.push_back({baseIndex, baseIndex + 2, baseIndex + 3, faceIndex});
    };

    addFace(p001, p101, p111, p011, 0);
    addFace(p100, p000, p010, p110, 1);
    addFace(p100, p110, p111, p101, 2);
    addFace(p000, p001, p011, p010, 3);
    addFace(p010, p011, p111, p110, 4);
    addFace(p000, p100, p101, p001, 5);
    return mesh;
}

Mesh createTorusMesh(float majorRadius, float minorRadius,
                     int uSegments, int vSegments) {
    Mesh mesh;
    for (int uIndex = 0; uIndex < uSegments; ++uIndex) {
        float u = 2.0f * PI * static_cast<float>(uIndex) / static_cast<float>(uSegments);
        for (int vIndex = 0; vIndex < vSegments; ++vIndex) {
            float v = 2.0f * PI * static_cast<float>(vIndex) / static_cast<float>(vSegments);
            float ringRadius = majorRadius + minorRadius * std::cos(v);
            Vec3 position = createVec3(ringRadius * std::cos(u),
                                       ringRadius * std::sin(u),
                                       minorRadius * std::sin(v));

            mesh.vertices.push_back({position, createVec3(0.0f, 0.0f, 0.0f)});
        }
    }

    for (int uIndex = 0; uIndex < uSegments; ++uIndex) {
        int nextU = (uIndex + 1) % uSegments;
        for (int vIndex = 0; vIndex < vSegments; ++vIndex) {
            int nextV = (vIndex + 1) % vSegments;
            int a = uIndex * vSegments + vIndex;
            int b = nextU * vSegments + vIndex;
            int c = uIndex * vSegments + nextV;
            int d = nextU * vSegments + nextV;
            mesh.triangles.push_back({a, b, c, 0});
            mesh.triangles.push_back({b, d, c, 0});
        }
    }

    recomputeSmoothNormals(mesh);
    return mesh;
}
