#include <GLFW/glfw3.h>
#include <iostream>
#include <fstream>
#include <string>
#include <filesystem>
#include <exception>
#include "gl_loader.hpp"
#include "Engine.hpp"

#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#else
  #include <unistd.h>
  #include <limits.h>
#endif

static vg::Engine* gEngine = nullptr;
static std::ofstream gLog;

static void logLine(const std::string& message) {
    if (gLog.is_open()) gLog << message << std::endl;
    else std::cerr << message << std::endl;
}

static void showError(const std::string& message) {
    logLine(message);
#ifdef _WIN32
    MessageBoxA(nullptr, message.c_str(), "ViceGrid 3D - Startup Error", MB_OK | MB_ICONERROR);
#endif
}

static void glfwErrorCallback(int code, const char* description) {
    logLine("[GLFW " + std::to_string(code) + "] " + (description ? description : "Unknown error"));
}

static void setWorkingDirectoryToExecutable() {
    std::error_code ec;
#ifdef _WIN32
    std::wstring path(32768, L'\0');
    DWORD len = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (len > 0 && len < path.size()) {
        path.resize(len);
        std::filesystem::current_path(std::filesystem::path(path).parent_path(), ec);
    }
#elif defined(__APPLE__)
    // Embedded shaders remove runtime file dependencies on macOS too.
#else
    char path[PATH_MAX] = {};
    const ssize_t len = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (len > 0) {
        path[len] = '\0';
        std::filesystem::current_path(std::filesystem::path(path).parent_path(), ec);
    }
#endif
    if (ec) logLine("[Startup] Could not set executable directory: " + ec.message());
}

static void cursorCallback(GLFWwindow*, double xpos, double ypos) {
    if (gEngine) gEngine->onMouseMove(xpos, ypos);
}

static void keyCallback(GLFWwindow* win, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(win, GLFW_TRUE);
        return;
    }
    if (gEngine) gEngine->onKey(key, action);
}

int main() {
    try {
        setWorkingDirectoryToExecutable();
        gLog.open("ViceGrid.log", std::ios::out | std::ios::app);
        if (gLog.is_open()) std::cerr.rdbuf(gLog.rdbuf());
        logLine("============================================================");
        logLine("[Startup] ViceGrid 3D starting");
        logLine("[Startup] Working directory: " + std::filesystem::current_path().string());

        glfwSetErrorCallback(glfwErrorCallback);
        if (!glfwInit()) {
            showError("Failed to initialize GLFW. Check ViceGrid.log and update your graphics driver.");
            return 1;
        }

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif
        glfwWindowHint(GLFW_SAMPLES, 4);

        GLFWwindow* window = glfwCreateWindow(1280, 720, "ViceGrid 3D", nullptr, nullptr);
        if (!window) {
            glfwTerminate();
            showError("Could not create an OpenGL 3.3 window. This PC's graphics driver may not support OpenGL 3.3. Update the graphics driver.");
            return 1;
        }

        glfwMakeContextCurrent(window);
        glfwSwapInterval(1);
        glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

        if (!vg::gl::loadFunctions(reinterpret_cast<void*(*)(const char*)>(glfwGetProcAddress))) {
            glfwDestroyWindow(window);
            glfwTerminate();
            showError("OpenGL 3.3 functions could not be loaded. Update your graphics driver and check ViceGrid.log.");
            return 1;
        }

        int exitCode = 0;
        {
            // Keep the GL context alive until Engine/Shader/Mesh/Texture destructors finish.
            vg::Engine engine;
            gEngine = &engine;
            if (!engine.init(window)) {
                showError("ViceGrid's graphics engine could not initialize. See ViceGrid.log for details.");
                exitCode = 1;
            } else {
                logLine("[Startup] Engine initialized successfully");
                glfwSetCursorPosCallback(window, cursorCallback);
                glfwSetKeyCallback(window, keyCallback);

                double lastTime = glfwGetTime();
                double titleTimer = 0.0;
                while (!glfwWindowShouldClose(window)) {
                    double now = glfwGetTime();
                    float dt = float(now - lastTime);
                    lastTime = now;
                    if (dt > 0.1f) dt = 0.1f;

                    glfwPollEvents();
                    engine.update(dt);
                    int w = 1280, h = 720;
                    glfwGetFramebufferSize(window, &w, &h);
                    engine.render(w, h);
                    glfwSwapBuffers(window);

                    titleTimer += dt;
                    if (titleTimer > 0.25) {
                        glfwSetWindowTitle(window, engine.windowTitle().c_str());
                        titleTimer = 0.0;
                    }
                }
            }
            gEngine = nullptr;
        } // Release GPU resources before destroying the context.

        logLine(exitCode == 0 ? "[Shutdown] Normal exit" : "[Shutdown] Startup failed");
        glfwDestroyWindow(window);
        glfwTerminate();
        return exitCode;
    } catch (const std::exception& e) {
        showError(std::string("ViceGrid crashed: ") + e.what() + "\nDetails saved to ViceGrid.log.");
        return 2;
    } catch (...) {
        showError("ViceGrid encountered an unknown error. Details saved to ViceGrid.log.");
        return 3;
    }
}
