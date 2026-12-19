#ifndef RENDER_LAB_H
#define RENDER_LAB_H

#include <cstddef>
#include <string>
#include <vector>

constexpr int IMAGE_WIDTH                  = 640;
constexpr int IMAGE_HEIGHT                 = 480;
constexpr int FRAME_COUNT                  = 60;
constexpr float ROTATION_SPEED_DEGREES     = 6.0f;
constexpr float TILT_ANGLE_DEGREES         = 20.0f;
constexpr float FIELD_OF_VIEW_DEGREES      = 60.0f;
constexpr float NEAR_PLANE                 = 0.1f;
constexpr float FAR_PLANE                  = 100.0f;
constexpr float CUBE_HALF_SIZE             = 1.0f;
constexpr float PI                         = 3.14159265358979323846f;
constexpr float DEGREES_TO_RADIANS         = PI / 180.0f;
constexpr float DEPTH_EPSILON              = 0.0001f;
constexpr float NORMAL_EPSILON             = 0.000001f;

constexpr float LIGHT_POSITION_X           = 5.0f;
constexpr float LIGHT_POSITION_Y           = 5.0f;
constexpr float LIGHT_POSITION_Z           = 5.0f;
constexpr float LIGHT_INTENSITY            = 1.0f;
constexpr float MATERIAL_AMBIENT           = 0.18f;
constexpr float MATERIAL_DIFFUSE           = 0.78f;
constexpr float MATERIAL_SPECULAR          = 0.35f;
constexpr float MATERIAL_SHININESS         = 40.0f;

constexpr float TORUS_MAJOR_RADIUS         = 2.0f;
constexpr float TORUS_MINOR_RADIUS         = 0.7f;
constexpr int TORUS_U_SEGMENTS             = 64;
constexpr int TORUS_V_SEGMENTS             = 32;
constexpr float TORUS_CAMERA_DISTANCE      = 7.0f;

struct Vec3 {
    float x;
    float y;
    float z;
};

struct Vec4 {
    float x;
    float y;
    float z;
    float w;
};

struct Mat4 {
    float values[4][4];
};

struct Vertex {
    Vec3 position;
    Vec3 normal;
};

struct Triangle {
    int first;
    int second;
    int third;
    int faceIndex;
};

struct Edge {
    int first;
    int second;
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<Triangle> triangles;
    std::vector<Edge> edges;
};

struct Color {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};

const Color TORUS_BASE_COLOR = {70, 150, 220};

struct PointLight {
    Vec3 position;
    float intensity;
};

struct Material {
    Color baseColor;
    float ambientCoefficient;
    float diffuseCoefficient;
    float specularCoefficient;
    float shininess;
};

struct FrameBuffer {
    int width;
    int height;
    std::vector<Color> colorBuffer;
    std::vector<float> depthBuffer;
};

struct Camera {
    Vec3 position;
    Vec3 target;
    Vec3 up;
    float fieldOfViewDegrees;
    float nearPlane;
    float farPlane;
};

struct ProjectedVertex {
    float screenX;
    float screenY;
    float distance;
    float inverseDistance;
    bool inFrontOfCamera;
    Vec3 worldPosition;
    Vec3 worldNormal;
};

Vec3 createVec3(float x, float y, float z);
Vec4 createVec4(float x, float y, float z, float w);
Vec3 addVectors(const Vec3 &first, const Vec3 &second);
Vec3 subtractVectors(const Vec3 &first, const Vec3 &second);
Vec3 multiplyVector(const Vec3 &vector, float scalar);
float dotProduct(const Vec3 &first, const Vec3 &second);
Vec3 crossProduct(const Vec3 &first, const Vec3 &second);
float vectorLength(const Vec3 &vector);
Vec3 normalizeVector(const Vec3 &vector);

Mat4 createIdentityMatrix();
Mat4 createZeroMatrix();
Mat4 multiplyMatrices(const Mat4 &first, const Mat4 &second);
Vec4 multiplyMatrixVector(const Mat4 &matrix, const Vec4 &vector);
Vec3 transformPoint(const Mat4 &matrix, const Vec3 &point);
Vec3 transformDirection(const Mat4 &matrix, const Vec3 &direction);
Mat4 createTranslationMatrix(float x, float y, float z);
Mat4 createScaleMatrix(float x, float y, float z);
Mat4 createRotationXMatrix(float angleRadians);
Mat4 createRotationYMatrix(float angleRadians);
Mat4 createRotationZMatrix(float angleRadians);
Mat4 createPerspectiveMatrix(float fieldOfViewRadians, float aspectRatio,
                             float nearPlane, float farPlane);
Mat4 createViewMatrix(const Camera &camera);
Mat4 createModelMatrix(float angleRadians);

Mesh createCubeMesh(float halfSize);
Mesh createHardNormalCubeMesh(float halfSize);
Mesh createTorusMesh(float majorRadius, float minorRadius,
                     int uSegments, int vSegments);
void recomputeSmoothNormals(Mesh &mesh);
Camera createDefaultCamera();

FrameBuffer createFrameBuffer(int width, int height);
void clearFrameBuffer(FrameBuffer &frameBuffer, const Color &background);
void setPixel(FrameBuffer &frameBuffer, int x, int y, const Color &color);
bool saveFrameBufferPpm(const FrameBuffer &frameBuffer, const std::string &filename);
void drawLineBresenham(FrameBuffer &frameBuffer, int startX, int startY,
                       int endX, int endY, const Color &color);

ProjectedVertex projectVertex(const Vec4 &clipCoordinates, int width, int height);
Color shadePhong(const Material &material, const PointLight &light,
                 const Vec3 &surfacePosition, const Vec3 &surfaceNormal,
                 const Vec3 &cameraPosition);
void rasterizeTriangle(FrameBuffer &frameBuffer, const ProjectedVertex &first,
                       const ProjectedVertex &second, const ProjectedVertex &third,
                       const Color &color);
void rasterizeShadedTriangle(FrameBuffer &frameBuffer, const ProjectedVertex &first,
                             const ProjectedVertex &second, const ProjectedVertex &third,
                             const Material &material, const PointLight &light,
                             const Camera &camera);
void renderWireframeCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                         float angleRadians);
void renderOpaqueCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                      float angleRadians);
void renderLitCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                   float angleRadians, const PointLight &light);
void renderLitMesh(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                   float angleRadians, const PointLight &light, const Material &material);

bool readInteger(const std::string &prompt, int minimum, int maximum, int &value);
bool runAnimation(int mode);

#endif
