#include "render_lab.h"

#include <cmath>
#include <cstdlib>
#include <fstream>
#include <limits>

FrameBuffer createFrameBuffer(int width, int height) {
    FrameBuffer frameBuffer = {};
    frameBuffer.width = width;
    frameBuffer.height = height;
    std::size_t pixelCount = static_cast<std::size_t>(width) * height;
    frameBuffer.colorBuffer.assign(pixelCount, Color{0, 0, 0});

    frameBuffer.depthBuffer.assign(pixelCount, std::numeric_limits<float>::infinity());
    return frameBuffer;
}

void clearFrameBuffer(FrameBuffer &frameBuffer, const Color &background) {
    std::size_t pixelCount = frameBuffer.colorBuffer.size();
    for (std::size_t index = 0; index < pixelCount; ++index) {
        frameBuffer.colorBuffer[index] = background;
        frameBuffer.depthBuffer[index] = std::numeric_limits<float>::infinity();
    }
}

void setPixel(FrameBuffer &frameBuffer, int x, int y, const Color &color) {
    if (x < 0 || x >= frameBuffer.width || y < 0 || y >= frameBuffer.height) {
        return;
    }
    std::size_t index = static_cast<std::size_t>(y) * frameBuffer.width + x;
    frameBuffer.colorBuffer[index] = color;
}

bool saveFrameBufferPpm(const FrameBuffer &frameBuffer, const std::string &filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }

    file << "P6\n" << frameBuffer.width << ' ' << frameBuffer.height << "\n255\n";
    for (int y = 0; y < frameBuffer.height; ++y) {
        for (int x = 0; x < frameBuffer.width; ++x) {

            std::size_t index = static_cast<std::size_t>(y) * frameBuffer.width + x;
            const Color &color = frameBuffer.colorBuffer[index];
            file.put(static_cast<char>(color.red));
            file.put(static_cast<char>(color.green));
            file.put(static_cast<char>(color.blue));
        }
    }
    return file.good();
}

void drawLineBresenham(FrameBuffer &frameBuffer, int startX, int startY,
                       int endX, int endY, const Color &color) {
    int deltaX = std::abs(endX - startX);
    int deltaY = std::abs(endY - startY);
    int stepX = 0;
    int stepY = 0;
    if (endX > startX) {
        stepX = 1;
    }
    if (endX < startX) {
        stepX = -1;
    }
    if (endY > startY) {
        stepY = 1;
    }
    if (endY < startY) {
        stepY = -1;
    }

    int error = deltaX - deltaY;
    int currentX = startX;
    int currentY = startY;
    while (true) {
        setPixel(frameBuffer, currentX, currentY, color);
        if (currentX == endX && currentY == endY) {
            break;
        }

        int doubledError = 2 * error;
        if (doubledError > -deltaY) {
            error -= deltaY;
            currentX += stepX;
        }
        if (doubledError < deltaX) {
            error += deltaX;
            currentY += stepY;
        }
    }
}
