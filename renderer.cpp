#include "render_lab.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace {
const Color BACKGROUND_COLOR = {18, 22, 30};
const Color WIREFRAME_COLOR = {235, 240, 255};
const Color FACE_COLORS[6] = {
    {220, 70, 70},
    {70, 200, 90},
    {70, 130, 230},
    {235, 195, 60},
    {190, 90, 220},
    {70, 200, 210}
};

float edgeFunction(const ProjectedVertex &first, const ProjectedVertex &second,
                   float sampleX, float sampleY) {


    return (second.screenX - first.screenX) * (sampleY - first.screenY) -
           (second.screenY - first.screenY) * (sampleX - first.screenX);
}
}

ProjectedVertex projectVertex(const Vec4 &clipCoordinates, int width, int height) {
    ProjectedVertex projected = {};


    if (clipCoordinates.w <= DEPTH_EPSILON) {
        return projected;
    }

    float inverseW = 1.0f / clipCoordinates.w;
    float normalizedDeviceX = clipCoordinates.x * inverseW;
    float normalizedDeviceY = clipCoordinates.y * inverseW;
    projected.screenX = (normalizedDeviceX + 1.0f) * 0.5f * static_cast<float>(width);
    projected.screenY = (1.0f - (normalizedDeviceY + 1.0f) * 0.5f) * static_cast<float>(height);
    projected.distance = clipCoordinates.w;
    projected.inverseDistance = inverseW;
    projected.inFrontOfCamera = true;
    return projected;
}

void rasterizeTriangle(FrameBuffer &frameBuffer, const ProjectedVertex &first,
                       const ProjectedVertex &second, const ProjectedVertex &third,
                       const Color &color) {
    if (!first.inFrontOfCamera || !second.inFrontOfCamera || !third.inFrontOfCamera) {
        return;
    }

    ProjectedVertex a = first;
    ProjectedVertex b = second;
    ProjectedVertex c = third;
    float area = (b.screenX - a.screenX) * (c.screenY - a.screenY) -
                 (b.screenY - a.screenY) * (c.screenX - a.screenX);
    if (std::fabs(area) < DEPTH_EPSILON) {
        return;
    }


    if (area < 0.0f) {
        ProjectedVertex swapVertex = b;
        b = c;
        c = swapVertex;
        area = -area;
    }

    float minimumX = std::min(a.screenX, std::min(b.screenX, c.screenX));
    float maximumX = std::max(a.screenX, std::max(b.screenX, c.screenX));
    float minimumY = std::min(a.screenY, std::min(b.screenY, c.screenY));
    float maximumY = std::max(a.screenY, std::max(b.screenY, c.screenY));

    int startX = static_cast<int>(std::floor(minimumX));
    int endX = static_cast<int>(std::ceil(maximumX));
    int startY = static_cast<int>(std::floor(minimumY));
    int endY = static_cast<int>(std::ceil(maximumY));

    if (startX < 0) {
        startX = 0;
    }
    if (startY < 0) {
        startY = 0;
    }
    if (endX >= frameBuffer.width) {
        endX = frameBuffer.width - 1;
    }
    if (endY >= frameBuffer.height) {
        endY = frameBuffer.height - 1;
    }
    if (startX > endX || startY > endY) {
        return;
    }

    for (int y = startY; y <= endY; ++y) {
        for (int x = startX; x <= endX; ++x) {
            float sampleX = static_cast<float>(x) + 0.5f;
            float sampleY = static_cast<float>(y) + 0.5f;
            float weightA = edgeFunction(b, c, sampleX, sampleY);
            float weightB = edgeFunction(c, a, sampleX, sampleY);
            float weightC = edgeFunction(a, b, sampleX, sampleY);
            if (weightA < 0.0f || weightB < 0.0f || weightC < 0.0f) {
                continue;
            }

            weightA /= area;
            weightB /= area;
            weightC /= area;


            float interpolatedInverseDistance =
                weightA * a.inverseDistance + weightB * b.inverseDistance +
                weightC * c.inverseDistance;
            if (interpolatedInverseDistance <= 0.0f) {
                continue;
            }
            float fragmentDistance = 1.0f / interpolatedInverseDistance;
            std::size_t index = static_cast<std::size_t>(y) * frameBuffer.width + x;

            if (fragmentDistance < frameBuffer.depthBuffer[index]) {
                frameBuffer.depthBuffer[index] = fragmentDistance;
                frameBuffer.colorBuffer[index] = color;
            }
        }
    }
}

void renderWireframeCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                         float angleRadians) {
    clearFrameBuffer(frameBuffer, BACKGROUND_COLOR);
    Mat4 model = createModelMatrix(angleRadians);
    Mat4 view = createViewMatrix(camera);
    float aspectRatio = static_cast<float>(frameBuffer.width) /
                        static_cast<float>(frameBuffer.height);
    Mat4 projection = createPerspectiveMatrix(camera.fieldOfViewDegrees * DEGREES_TO_RADIANS,
                                             aspectRatio, camera.nearPlane, camera.farPlane);
    Mat4 modelViewProjection = multiplyMatrices(multiplyMatrices(projection, view), model);

    std::vector<ProjectedVertex> projectedVertices(mesh.vertices.size());
    for (std::size_t index = 0; index < mesh.vertices.size(); ++index) {
        const Vec3 &position = mesh.vertices[index].position;
        Vec4 clipCoordinates = multiplyMatrixVector(
            modelViewProjection, createVec4(position.x, position.y, position.z, 1.0f));
        projectedVertices[index] = projectVertex(clipCoordinates, frameBuffer.width,
                                                 frameBuffer.height);
    }

    for (const Edge &edge : mesh.edges) {
        const ProjectedVertex &start = projectedVertices[edge.first];
        const ProjectedVertex &end = projectedVertices[edge.second];
        if (!start.inFrontOfCamera || !end.inFrontOfCamera) {
            continue;
        }
        int startX = static_cast<int>(std::lround(start.screenX));
        int startY = static_cast<int>(std::lround(start.screenY));
        int endX = static_cast<int>(std::lround(end.screenX));
        int endY = static_cast<int>(std::lround(end.screenY));
        drawLineBresenham(frameBuffer, startX, startY, endX, endY, WIREFRAME_COLOR);
    }
}

void renderOpaqueCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                      float angleRadians) {
    clearFrameBuffer(frameBuffer, BACKGROUND_COLOR);
    Mat4 model = createModelMatrix(angleRadians);
    Mat4 view = createViewMatrix(camera);
    float aspectRatio = static_cast<float>(frameBuffer.width) /
                        static_cast<float>(frameBuffer.height);
    Mat4 projection = createPerspectiveMatrix(camera.fieldOfViewDegrees * DEGREES_TO_RADIANS,
                                             aspectRatio, camera.nearPlane, camera.farPlane);
    Mat4 viewProjection = multiplyMatrices(projection, view);

    for (const Triangle &triangle : mesh.triangles) {
        Vec3 worldFirst = transformPoint(model, mesh.vertices[triangle.first].position);
        Vec3 worldSecond = transformPoint(model, mesh.vertices[triangle.second].position);
        Vec3 worldThird = transformPoint(model, mesh.vertices[triangle.third].position);

        Vec3 faceNormal = normalizeVector(crossProduct(subtractVectors(worldSecond, worldFirst),
                                                       subtractVectors(worldThird, worldFirst)));
        Vec3 faceCenter = multiplyVector(
            addVectors(addVectors(worldFirst, worldSecond), worldThird), 1.0f / 3.0f);
        Vec3 toCamera = subtractVectors(camera.position, faceCenter);

        if (dotProduct(faceNormal, toCamera) <= 0.0f) {
            continue;
        }

        Vec4 clipFirst = multiplyMatrixVector(
            viewProjection, createVec4(worldFirst.x, worldFirst.y, worldFirst.z, 1.0f));
        Vec4 clipSecond = multiplyMatrixVector(
            viewProjection, createVec4(worldSecond.x, worldSecond.y, worldSecond.z, 1.0f));
        Vec4 clipThird = multiplyMatrixVector(
            viewProjection, createVec4(worldThird.x, worldThird.y, worldThird.z, 1.0f));
        ProjectedVertex projectedFirst =
            projectVertex(clipFirst, frameBuffer.width, frameBuffer.height);
        ProjectedVertex projectedSecond =
            projectVertex(clipSecond, frameBuffer.width, frameBuffer.height);
        ProjectedVertex projectedThird =
            projectVertex(clipThird, frameBuffer.width, frameBuffer.height);
        if (!projectedFirst.inFrontOfCamera || !projectedSecond.inFrontOfCamera ||
            !projectedThird.inFrontOfCamera) {
            continue;
        }

        rasterizeTriangle(frameBuffer, projectedFirst, projectedSecond, projectedThird,
                          FACE_COLORS[triangle.faceIndex]);
    }
}

Color shadePhong(const Material &material, const PointLight &light,
                 const Vec3 &surfacePosition, const Vec3 &surfaceNormal,
                 const Vec3 &cameraPosition) {
    Vec3 lightDirection = normalizeVector(subtractVectors(light.position, surfacePosition));
    float surfaceToLight = dotProduct(surfaceNormal, lightDirection);
    float diffuseStrength = surfaceToLight;
    if (diffuseStrength < 0.0f) {
        diffuseStrength = 0.0f;
    }

    Vec3 viewDirection = normalizeVector(subtractVectors(cameraPosition, surfacePosition));
    float reflectionDot = 0.0f;
    if (diffuseStrength > 0.0f) {

        Vec3 reflection = subtractVectors(
            multiplyVector(surfaceNormal, 2.0f * dotProduct(surfaceNormal, lightDirection)),
            lightDirection);
        reflectionDot = dotProduct(reflection, viewDirection);
        if (reflectionDot < 0.0f) {
            reflectionDot = 0.0f;
        }
    }

    float specularStrength = 0.0f;
    if (reflectionDot > 0.0f) {
        specularStrength = std::pow(reflectionDot, material.shininess);
    }

    float ambient = material.ambientCoefficient;
    float diffuse = material.diffuseCoefficient * diffuseStrength * light.intensity;
    float specular = material.specularCoefficient * specularStrength * light.intensity;
    float baseRed = static_cast<float>(material.baseColor.red);
    float baseGreen = static_cast<float>(material.baseColor.green);
    float baseBlue = static_cast<float>(material.baseColor.blue);

    float redValue = baseRed * (ambient + diffuse) + 255.0f * specular;
    float greenValue = baseGreen * (ambient + diffuse) + 255.0f * specular;
    float blueValue = baseBlue * (ambient + diffuse) + 255.0f * specular;

    redValue = std::clamp(redValue, 0.0f, 255.0f);
    greenValue = std::clamp(greenValue, 0.0f, 255.0f);
    blueValue = std::clamp(blueValue, 0.0f, 255.0f);

    Color result = {
        static_cast<unsigned char>(redValue),
        static_cast<unsigned char>(greenValue),
        static_cast<unsigned char>(blueValue)
    };
    return result;
}

void rasterizeShadedTriangle(FrameBuffer &frameBuffer, const ProjectedVertex &first,
                             const ProjectedVertex &second, const ProjectedVertex &third,
                             const Material &material, const PointLight &light,
                             const Camera &camera) {
    if (!first.inFrontOfCamera || !second.inFrontOfCamera || !third.inFrontOfCamera) {
        return;
    }

    ProjectedVertex a = first;
    ProjectedVertex b = second;
    ProjectedVertex c = third;
    float area = (b.screenX - a.screenX) * (c.screenY - a.screenY) -
                 (b.screenY - a.screenY) * (c.screenX - a.screenX);
    if (std::fabs(area) < DEPTH_EPSILON) {
        return;
    }
    if (area < 0.0f) {
        ProjectedVertex swapVertex = b;
        b = c;
        c = swapVertex;
        area = -area;
    }

    int startX = static_cast<int>(std::floor(
        std::min(a.screenX, std::min(b.screenX, c.screenX))));
    int endX = static_cast<int>(std::ceil(
        std::max(a.screenX, std::max(b.screenX, c.screenX))));
    int startY = static_cast<int>(std::floor(
        std::min(a.screenY, std::min(b.screenY, c.screenY))));
    int endY = static_cast<int>(std::ceil(
        std::max(a.screenY, std::max(b.screenY, c.screenY))));

    if (startX < 0) {
        startX = 0;
    }
    if (startY < 0) {
        startY = 0;
    }
    if (endX >= frameBuffer.width) {
        endX = frameBuffer.width - 1;
    }
    if (endY >= frameBuffer.height) {
        endY = frameBuffer.height - 1;
    }
    if (startX > endX || startY > endY) {
        return;
    }

    for (int y = startY; y <= endY; ++y) {
        for (int x = startX; x <= endX; ++x) {
            float sampleX = static_cast<float>(x) + 0.5f;
            float sampleY = static_cast<float>(y) + 0.5f;
            float weightA = edgeFunction(b, c, sampleX, sampleY);
            float weightB = edgeFunction(c, a, sampleX, sampleY);
            float weightC = edgeFunction(a, b, sampleX, sampleY);
            if (weightA < 0.0f || weightB < 0.0f || weightC < 0.0f) {
                continue;
            }

            weightA /= area;
            weightB /= area;
            weightC /= area;
            float interpolatedInverseDistance =
                weightA * a.inverseDistance + weightB * b.inverseDistance +
                weightC * c.inverseDistance;
            if (interpolatedInverseDistance <= 0.0f) {
                continue;
            }
            float fragmentDistance = 1.0f / interpolatedInverseDistance;
            std::size_t index = static_cast<std::size_t>(y) * frameBuffer.width + x;
            if (!(fragmentDistance < frameBuffer.depthBuffer[index])) {
                continue;
            }



            float weightAInverse = weightA * a.inverseDistance;
            float weightBInverse = weightB * b.inverseDistance;
            float weightCInverse = weightC * c.inverseDistance;
            Vec3 weightedPosition = addVectors(
                multiplyVector(a.worldPosition, weightAInverse),
                addVectors(multiplyVector(b.worldPosition, weightBInverse),
                           multiplyVector(c.worldPosition, weightCInverse)));
            Vec3 worldPosition =
                multiplyVector(weightedPosition, 1.0f / interpolatedInverseDistance);

            Vec3 weightedNormal = addVectors(
                multiplyVector(a.worldNormal, weightAInverse),
                addVectors(multiplyVector(b.worldNormal, weightBInverse),
                           multiplyVector(c.worldNormal, weightCInverse)));
            Vec3 worldNormal = normalizeVector(
                multiplyVector(weightedNormal, 1.0f / interpolatedInverseDistance));

            Color shadedColor = shadePhong(material, light, worldPosition, worldNormal,
                                           camera.position);
            frameBuffer.depthBuffer[index] = fragmentDistance;
            frameBuffer.colorBuffer[index] = shadedColor;
        }
    }
}

namespace {
void renderLitMeshInternal(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                           float angleRadians, const PointLight &light,
                           const Material &material, bool useFaceColors) {
    clearFrameBuffer(frameBuffer, BACKGROUND_COLOR);
    Mat4 model = createModelMatrix(angleRadians);
    Mat4 view = createViewMatrix(camera);
    float aspectRatio = static_cast<float>(frameBuffer.width) /
                        static_cast<float>(frameBuffer.height);
    Mat4 projection = createPerspectiveMatrix(camera.fieldOfViewDegrees * DEGREES_TO_RADIANS,
                                             aspectRatio, camera.nearPlane, camera.farPlane);
    Mat4 viewProjection = multiplyMatrices(projection, view);

    for (const Triangle &triangle : mesh.triangles) {
        const Vertex &firstVertex = mesh.vertices[triangle.first];
        const Vertex &secondVertex = mesh.vertices[triangle.second];
        const Vertex &thirdVertex = mesh.vertices[triangle.third];

        Vec3 worldFirst = transformPoint(model, firstVertex.position);
        Vec3 worldSecond = transformPoint(model, secondVertex.position);
        Vec3 worldThird = transformPoint(model, thirdVertex.position);

        Vec3 faceNormal = normalizeVector(crossProduct(subtractVectors(worldSecond, worldFirst),
                                                       subtractVectors(worldThird, worldFirst)));
        Vec3 faceCenter = multiplyVector(
            addVectors(addVectors(worldFirst, worldSecond), worldThird), 1.0f / 3.0f);
        Vec3 toCamera = subtractVectors(camera.position, faceCenter);
        if (dotProduct(faceNormal, toCamera) <= 0.0f) {
            continue;
        }

        Vec4 clipFirst = multiplyMatrixVector(
            viewProjection, createVec4(worldFirst.x, worldFirst.y, worldFirst.z, 1.0f));
        Vec4 clipSecond = multiplyMatrixVector(
            viewProjection, createVec4(worldSecond.x, worldSecond.y, worldSecond.z, 1.0f));
        Vec4 clipThird = multiplyMatrixVector(
            viewProjection, createVec4(worldThird.x, worldThird.y, worldThird.z, 1.0f));
        ProjectedVertex projectedFirst =
            projectVertex(clipFirst, frameBuffer.width, frameBuffer.height);
        ProjectedVertex projectedSecond =
            projectVertex(clipSecond, frameBuffer.width, frameBuffer.height);
        ProjectedVertex projectedThird =
            projectVertex(clipThird, frameBuffer.width, frameBuffer.height);
        if (!projectedFirst.inFrontOfCamera || !projectedSecond.inFrontOfCamera ||
            !projectedThird.inFrontOfCamera) {
            continue;
        }

        projectedFirst.worldPosition = worldFirst;
        projectedSecond.worldPosition = worldSecond;
        projectedThird.worldPosition = worldThird;
        projectedFirst.worldNormal =
            normalizeVector(transformDirection(model, firstVertex.normal));
        projectedSecond.worldNormal =
            normalizeVector(transformDirection(model, secondVertex.normal));
        projectedThird.worldNormal =
            normalizeVector(transformDirection(model, thirdVertex.normal));

        Material triangleMaterial = material;
        if (useFaceColors) {
            triangleMaterial.baseColor = FACE_COLORS[triangle.faceIndex];
        }
        rasterizeShadedTriangle(frameBuffer, projectedFirst, projectedSecond, projectedThird,
                                triangleMaterial, light, camera);
    }
}
}

void renderLitCube(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                   float angleRadians, const PointLight &light) {
    Material material = {TORUS_BASE_COLOR, MATERIAL_AMBIENT, MATERIAL_DIFFUSE,
                         MATERIAL_SPECULAR, MATERIAL_SHININESS};
    renderLitMeshInternal(mesh, camera, frameBuffer, angleRadians, light, material, true);
}

void renderLitMesh(const Mesh &mesh, const Camera &camera, FrameBuffer &frameBuffer,
                   float angleRadians, const PointLight &light, const Material &material) {
    renderLitMeshInternal(mesh, camera, frameBuffer, angleRadians, light, material, false);
}
