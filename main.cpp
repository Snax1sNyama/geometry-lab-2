#include "render_lab.h"

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

bool readInteger(const std::string &prompt, int minimum, int maximum, int &value) {
    std::string line;
    while (true) {
        std::cout << prompt;
        if (!std::getline(std::cin, line)) {
            return false;
        }
        std::istringstream stream(line);
        int parsedValue = 0;
        if (!(stream >> parsedValue)) {
            std::cout << "Invalid number. Try again." << std::endl;
            continue;
        }
        char leftover = 0;
        if (stream >> leftover) {
            std::cout << "Unexpected characters. Try again." << std::endl;
            continue;
        }
        if (parsedValue < minimum || parsedValue > maximum) {
            std::cout << "Value must be between " << minimum << " and " << maximum
                      << "." << std::endl;
            continue;
        }
        value = parsedValue;
        return true;
    }
}

Material createMaterial(const Color &baseColor) {
    Material material = {baseColor, MATERIAL_AMBIENT, MATERIAL_DIFFUSE,
                         MATERIAL_SPECULAR, MATERIAL_SHININESS};
    return material;
}

bool framesExist(const std::string &directoryName) {
    return std::filesystem::exists(directoryName + "/frame_0001.ppm");
}

std::string findFfmpeg() {
#ifdef _WIN32
    const std::filesystem::path candidates[] = {
        std::filesystem::path("..") / "tools" / "ffmpeg" / "bin" / "ffmpeg.exe",
        std::filesystem::path("tools") / "ffmpeg" / "bin" / "ffmpeg.exe",
        std::filesystem::path("ffmpeg.exe")
    };
#else
    const std::filesystem::path candidates[] = {
        std::filesystem::path("..") / "tools" / "ffmpeg" / "bin" / "ffmpeg",
        std::filesystem::path("tools") / "ffmpeg" / "bin" / "ffmpeg",
        std::filesystem::path("ffmpeg")
    };
#endif
    for (const std::filesystem::path &candidate : candidates) {
        if (std::filesystem::exists(candidate)) {
            return candidate.string();
        }
    }
    return "ffmpeg";
}

int runCommand(const std::string &command) {
#ifdef _WIN32
    std::string wrapped = "\"" + command + "\"";
    return std::system(wrapped.c_str());
#else
    return std::system(command.c_str());
#endif
}

bool ffmpegAvailable() {
    std::string command = "\"" + findFfmpeg() + "\" -version >";
#ifdef _WIN32
    command += "NUL 2>&1";
#else
    command += "/dev/null 2>&1";
#endif
    return runCommand(command) == 0;
}

bool assembleGif(const std::string &directoryName, const std::string &gifName) {
    if (!framesExist(directoryName)) {
        std::cout << "No frames found in " << directoryName << std::endl;
        return false;
    }
    std::string ffmpegPath = "\"" + findFfmpeg() + "\"";
    std::string inputPattern = directoryName + "/frame_%04d.ppm";
    std::string palettePath = directoryName + "/palette.png";
    std::string paletteCommand =
        ffmpegPath + " -y -hide_banner -loglevel error -framerate 25/2 -start_number 1 -i \""
        + inputPattern + "\" -vf palettegen -update 1 \"" + palettePath + "\"";
    int paletteResult = runCommand(paletteCommand);
    if (paletteResult != 0) {
        std::cout << "ffmpeg palettegen failed; GIF was not created: " << gifName << std::endl;
        return false;
    }
    std::string gifCommand =
        ffmpegPath + " -y -hide_banner -loglevel error -framerate 25/2 -start_number 1 -i \""
        + inputPattern + "\" -i \"" + palettePath
        + "\" -lavfi paletteuse -loop 0 \"" + gifName + "\"";
    int gifResult = runCommand(gifCommand);
    if (gifResult != 0) {
        std::cout << "ffmpeg paletteuse failed; GIF was not created: " << gifName << std::endl;
        return false;
    }
    std::cout << "GIF saved as " << gifName << std::endl;
    return true;
}

bool runAnimation(int mode) {
    Mesh mesh;
    Camera camera = createDefaultCamera();
    FrameBuffer frameBuffer = createFrameBuffer(IMAGE_WIDTH, IMAGE_HEIGHT);
    PointLight light = {createVec3(LIGHT_POSITION_X, LIGHT_POSITION_Y, LIGHT_POSITION_Z),
                        LIGHT_INTENSITY};
    Material torusMaterial = createMaterial(TORUS_BASE_COLOR);

    std::string directoryName;
    std::string gifName;
    std::string modeName;
    if (mode == 1) {
        mesh = createCubeMesh(CUBE_HALF_SIZE);
        directoryName = "frames_wireframe";
        gifName = "animation_wireframe.gif";
        modeName = "Level 1: rotating wireframe cube";
    } else if (mode == 2) {
        mesh = createCubeMesh(CUBE_HALF_SIZE);
        directoryName = "frames_opaque";
        gifName = "animation_opaque.gif";
        modeName = "Level 2: rotating opaque cube with z-buffer";
    } else if (mode == 3) {
        mesh = createHardNormalCubeMesh(CUBE_HALF_SIZE);
        directoryName = "frames_lit_cube";
        gifName = "animation_lit_cube.gif";
        modeName = "Level 3: rotating Phong-lit cube";
    } else if (mode == 4) {
        mesh = createTorusMesh(TORUS_MAJOR_RADIUS, TORUS_MINOR_RADIUS,
                               TORUS_U_SEGMENTS, TORUS_V_SEGMENTS);
        camera.position = createVec3(0.0f, 0.0f, TORUS_CAMERA_DISTANCE);
        directoryName = "frames_torus";
        gifName = "animation_torus.gif";
        modeName = "Level 4: rotating Phong-lit torus";
    } else {
        return false;
    }

    std::filesystem::create_directories(directoryName);
    std::cout << modeName << std::endl;
    std::cout << "Rendering " << FRAME_COUNT << " frames into " << directoryName
              << " (" << IMAGE_WIDTH << "x" << IMAGE_HEIGHT << "), triangles: "
              << mesh.triangles.size() << ", edges: " << mesh.edges.size() << std::endl;

    double totalMilliseconds = 0.0;
    for (int frameIndex = 0; frameIndex < FRAME_COUNT; ++frameIndex) {
        float angleDegrees = frameIndex * ROTATION_SPEED_DEGREES;
        float angleRadians = angleDegrees * DEGREES_TO_RADIANS;

        auto startTime = std::chrono::steady_clock::now();
        if (mode == 1) {
            renderWireframeCube(mesh, camera, frameBuffer, angleRadians);
        } else if (mode == 2) {
            renderOpaqueCube(mesh, camera, frameBuffer, angleRadians);
        } else if (mode == 3) {
            renderLitCube(mesh, camera, frameBuffer, angleRadians, light);
        } else if (mode == 4) {
            renderLitMesh(mesh, camera, frameBuffer, angleRadians, light, torusMaterial);
        }
        auto endTime = std::chrono::steady_clock::now();

        double frameMilliseconds =
            std::chrono::duration<double, std::milli>(endTime - startTime).count();
        totalMilliseconds += frameMilliseconds;

        std::ostringstream nameStream;
        nameStream << directoryName << "/frame_" << std::setw(4) << std::setfill('0')
                   << frameIndex + 1 << ".ppm";
        std::string filename = nameStream.str();

        bool saved = saveFrameBufferPpm(frameBuffer, filename);
        if (!saved) {
            std::cout << "Failed to save " << filename << std::endl;
            return false;
        }

        std::cout << "Frame " << frameIndex + 1 << "/" << FRAME_COUNT << " (" << std::fixed
                  << std::setprecision(2) << angleDegrees << " deg) saved as " << filename
                  << " in " << frameMilliseconds << " ms" << std::endl;
    }

    std::cout << "Done. Frames: " << FRAME_COUNT << ", triangles: " << mesh.triangles.size()
              << ", total render time: " << totalMilliseconds << " ms" << std::endl;
    if (ffmpegAvailable()) {
        if (!assembleGif(directoryName, gifName)) {
            std::cout << "GIF was not created for " << modeName << std::endl;
        }
    } else {
        std::cout << "ffmpeg was not found. Frames are saved; put ffmpeg into PATH or tools/ffmpeg/bin and run the mode again to build the GIF." << std::endl;
    }
    return true;
}

int main() {
    std::cout << "Lab 2: 3D rendering" << std::endl;
    std::cout << "1 - Level 1: rotating wireframe cube" << std::endl;
    std::cout << "2 - Level 2: rotating opaque cube with backface culling and z-buffer" << std::endl;
    std::cout << "3 - Level 3: rotating Phong-lit cube" << std::endl;
    std::cout << "4 - Level 4: rotating Phong-lit torus (64x32)" << std::endl;
    std::cout << "0 - Exit" << std::endl;

    while (true) {
        int choice = 0;
        bool readResult = readInteger("Choose mode: ", 0, 4, choice);
        if (!readResult) {
            return 0;
        }
        if (choice == 0) {
            return 0;
        }
        bool finished = runAnimation(choice);
        if (!finished) {
            return 1;
        }
    }
}
