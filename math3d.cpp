#include "render_lab.h"

#include <cmath>

Vec3 createVec3(float x, float y, float z) {
    Vec3 vector = {x, y, z};
    return vector;
}

Vec4 createVec4(float x, float y, float z, float w) {
    Vec4 vector = {x, y, z, w};
    return vector;
}

Vec3 addVectors(const Vec3 &first, const Vec3 &second) {
    return createVec3(first.x + second.x, first.y + second.y, first.z + second.z);
}

Vec3 subtractVectors(const Vec3 &first, const Vec3 &second) {
    return createVec3(first.x - second.x, first.y - second.y, first.z - second.z);
}

Vec3 multiplyVector(const Vec3 &vector, float scalar) {
    return createVec3(vector.x * scalar, vector.y * scalar, vector.z * scalar);
}

float dotProduct(const Vec3 &first, const Vec3 &second) {
    return first.x * second.x + first.y * second.y + first.z * second.z;
}

Vec3 crossProduct(const Vec3 &first, const Vec3 &second) {
    return createVec3(first.y * second.z - first.z * second.y,
                      first.z * second.x - first.x * second.z,
                      first.x * second.y - first.y * second.x);
}

float vectorLength(const Vec3 &vector) {
    return std::sqrt(dotProduct(vector, vector));
}

Vec3 normalizeVector(const Vec3 &vector) {
    float length = vectorLength(vector);
    if (length <= NORMAL_EPSILON) {
        return createVec3(0.0f, 0.0f, 0.0f);
    }
    return multiplyVector(vector, 1.0f / length);
}

Mat4 createZeroMatrix() {
    Mat4 matrix = {};
    return matrix;
}

Mat4 createIdentityMatrix() {
    Mat4 matrix = createZeroMatrix();
    matrix.values[0][0] = 1.0f;
    matrix.values[1][1] = 1.0f;
    matrix.values[2][2] = 1.0f;
    matrix.values[3][3] = 1.0f;
    return matrix;
}

Mat4 multiplyMatrices(const Mat4 &first, const Mat4 &second) {
    Mat4 result = createZeroMatrix();
    for (int row = 0; row < 4; ++row) {
        for (int column = 0; column < 4; ++column) {
            float sum = 0.0f;
            for (int index = 0; index < 4; ++index) {
                sum += first.values[row][index] * second.values[index][column];
            }
            result.values[row][column] = sum;
        }
    }
    return result;
}

Vec4 multiplyMatrixVector(const Mat4 &matrix, const Vec4 &vector) {
    Vec4 result = {};
    result.x = matrix.values[0][0] * vector.x + matrix.values[0][1] * vector.y +
               matrix.values[0][2] * vector.z + matrix.values[0][3] * vector.w;
    result.y = matrix.values[1][0] * vector.x + matrix.values[1][1] * vector.y +
               matrix.values[1][2] * vector.z + matrix.values[1][3] * vector.w;
    result.z = matrix.values[2][0] * vector.x + matrix.values[2][1] * vector.y +
               matrix.values[2][2] * vector.z + matrix.values[2][3] * vector.w;
    result.w = matrix.values[3][0] * vector.x + matrix.values[3][1] * vector.y +
               matrix.values[3][2] * vector.z + matrix.values[3][3] * vector.w;
    return result;
}

Vec3 transformPoint(const Mat4 &matrix, const Vec3 &point) {
    Vec4 result = multiplyMatrixVector(matrix, createVec4(point.x, point.y, point.z, 1.0f));
    return createVec3(result.x, result.y, result.z);
}

Vec3 transformDirection(const Mat4 &matrix, const Vec3 &direction) {

    Vec4 result = multiplyMatrixVector(matrix, createVec4(direction.x, direction.y, direction.z, 0.0f));
    return createVec3(result.x, result.y, result.z);
}

Mat4 createTranslationMatrix(float x, float y, float z) {
    Mat4 matrix = createIdentityMatrix();
    matrix.values[0][3] = x;
    matrix.values[1][3] = y;
    matrix.values[2][3] = z;
    return matrix;
}

Mat4 createScaleMatrix(float x, float y, float z) {
    Mat4 matrix = createIdentityMatrix();
    matrix.values[0][0] = x;
    matrix.values[1][1] = y;
    matrix.values[2][2] = z;
    return matrix;
}

Mat4 createRotationXMatrix(float angleRadians) {
    Mat4 matrix = createIdentityMatrix();
    float cosine = std::cos(angleRadians);
    float sine = std::sin(angleRadians);
    matrix.values[1][1] = cosine;
    matrix.values[1][2] = -sine;
    matrix.values[2][1] = sine;
    matrix.values[2][2] = cosine;
    return matrix;
}

Mat4 createRotationYMatrix(float angleRadians) {
    Mat4 matrix = createIdentityMatrix();
    float cosine = std::cos(angleRadians);
    float sine = std::sin(angleRadians);
    matrix.values[0][0] = cosine;
    matrix.values[0][2] = sine;
    matrix.values[2][0] = -sine;
    matrix.values[2][2] = cosine;
    return matrix;
}

Mat4 createRotationZMatrix(float angleRadians) {
    Mat4 matrix = createIdentityMatrix();
    float cosine = std::cos(angleRadians);
    float sine = std::sin(angleRadians);
    matrix.values[0][0] = cosine;
    matrix.values[0][1] = -sine;
    matrix.values[1][0] = sine;
    matrix.values[1][1] = cosine;
    return matrix;
}

Mat4 createPerspectiveMatrix(float fieldOfViewRadians, float aspectRatio,
                             float nearPlane, float farPlane) {
    Mat4 matrix = createZeroMatrix();

    float focalLength = 1.0f / std::tan(fieldOfViewRadians * 0.5f);
    matrix.values[0][0] = focalLength / aspectRatio;
    matrix.values[1][1] = focalLength;
    matrix.values[2][2] = (farPlane + nearPlane) / (nearPlane - farPlane);
    matrix.values[2][3] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
    matrix.values[3][2] = -1.0f;
    return matrix;
}

Mat4 createViewMatrix(const Camera &camera) {


    Vec3 forward = normalizeVector(subtractVectors(camera.target, camera.position));
    Vec3 right = normalizeVector(crossProduct(forward, camera.up));
    Vec3 trueUp = crossProduct(right, forward);

    Mat4 matrix = createIdentityMatrix();
    matrix.values[0][0] = right.x;
    matrix.values[0][1] = right.y;
    matrix.values[0][2] = right.z;
    matrix.values[0][3] = -dotProduct(right, camera.position);

    matrix.values[1][0] = trueUp.x;
    matrix.values[1][1] = trueUp.y;
    matrix.values[1][2] = trueUp.z;
    matrix.values[1][3] = -dotProduct(trueUp, camera.position);

    matrix.values[2][0] = -forward.x;
    matrix.values[2][1] = -forward.y;
    matrix.values[2][2] = -forward.z;
    matrix.values[2][3] = dotProduct(forward, camera.position);
    return matrix;
}

Mat4 createModelMatrix(float angleRadians) {
    Mat4 rotation = createRotationYMatrix(angleRadians);
    Mat4 tilt = createRotationXMatrix(TILT_ANGLE_DEGREES * DEGREES_TO_RADIANS);
    return multiplyMatrices(rotation, tilt);
}
