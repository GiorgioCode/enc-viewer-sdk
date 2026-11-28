// main.cpp — Ventana GLFW e interfaz Dear ImGui; consumidor exclusivo de enc/enc.h.
// Las opciones de captura y prueba automatizada no son necesarias para operar el simulador.
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl2.h"
#include "simulator.h"
#include <GLFW/glfw3.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace {
void capture(int w, int h, const std::filesystem::path& path) {
    std::vector<unsigned char> pixels(static_cast<std::size_t>(w) * h * 3);
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
    std::ofstream file(path, std::ios::binary);
    file << "P6\n" << w << ' ' << h << "\n255\n";
    for (int row = h - 1; row >= 0; --row)
        file.write(
            reinterpret_cast<const char*>(pixels.data() + static_cast<std::size_t>(row) * w * 3),
            w * 3);
    if (!file)
        throw std::runtime_error("No se pudo escribir la captura.");
}
struct MouseWalkthrough {
    std::vector<std::string> clicks = {"tabDisplay",  "future",
                                       "vector",      "vector",
                                       "predictor",   "predictor",
                                       "tabRadar",    "radar2",
                                       "radarPause",  "radarPause",
                                       "noiseSoft",   "noiseSea",
                                       "contacts",    "radar",
                                       "radar",       "tabSensors",
                                       "ais",         "gps2",
                                       "gps",         "tabShip",
                                       "helm",        "headingStarboard",
                                       "headingPort", "throttle",
                                       "stop",        "reset",
                                       "run",         "run",
                                       "starboard",   "step10",
                                       "head",        "true",
                                       "free",        "follow",
                                       "theme",       "theme",
                                       "reset",       "starboard",
                                       "step10",      "zoomOut",
                                       "zoomOut",     "tabDisplay"};
    int frame = 0;
    void input(sim::App& app) {
        auto& io = ImGui::GetIO();
        if (frame < 16) {
            ++frame;
            return;
        } // Espera a que el diseño inicial de las pestañas se estabilice.
        const int i = (frame - 16) / 8, phase = (frame - 16) % 8;
        if (i < static_cast<int>(clicks.size())) {
            const auto it = app.controls.find(clicks[i]);
            if (it == app.controls.end() && phase == 2)
                throw std::runtime_error("Control no encontrado: " + clicks[i]);
            if (it != app.controls.end()) {
                const auto& r = it->second;
                io.AddMousePosEvent(r.x + r.w * (clicks[i] == "helm" ? .75f : .5f),
                                    r.y + r.h * (clicks[i] == "helm" ? .25f : .5f));
                if (phase == 2)
                    io.AddMouseButtonEvent(0, true);
                if (phase == 4)
                    io.AddMouseButtonEvent(0, false);
            }
        }
        ++frame;
    }
    bool finished() const {
        return frame > static_cast<int>(clicks.size()) * 8 + 24;
    }
    void verify(const sim::App& app) const {
        const auto radar = app.viewer.radarInfo();
        const auto nav = app.viewer.navigationInfo();
        if (!app.ship.showFutureOutlines || !app.ship.showPredictor || !app.ship.showVector ||
            app.source != "GPS1" || app.radarSource != "RADAR2" || !radar.settings.visible ||
            app.contactsVisible || radar.settings.paused ||
            app.radarScenario.noise.receiver != .35 || radar.seconds <= 0 || app.time < 9.99 ||
            app.truth.heading.value_or(0) < 3 ||
            nav.settings.orientation != enc::ChartOrientation::HeadUp ||
            nav.settings.motion != enc::ChartMotion::Follow)
            throw std::runtime_error("La prueba de mouse no produjo el estado esperado.");
        std::cout << "UI mouse: " << clicks.size()
                  << " controles, fuentes, radar, modos y prediccion correctos.\n";
    }
};
} // namespace
int main(int argc, char** argv) {
    std::filesystem::path charts = "sample-charts", screenshot;
#ifdef ENC_SIM_CHARTS
    charts = ENC_SIM_CHARTS;
#endif
    int smoke = 0;
    bool test = false, night = false, future = false, head = false, run = false;
    double scale = 6000;
    try {
        for (int i = 1; i < argc; ++i) {
            const std::string arg = argv[i];
            if (arg == "--smoke-frames" && i + 1 < argc) {
                smoke = std::stoi(argv[++i]);
                if (smoke < 1)
                    throw std::runtime_error("Cuadros invalidos.");
            } else if (arg == "--screenshot" && i + 1 < argc)
                screenshot = argv[++i];
            else if (arg == "--scale" && i + 1 < argc)
                scale = std::stod(argv[++i]);
            else if (arg == "--ui-test")
                test = true;
            else if (arg == "--run")
                run = true;
            else if (arg == "--night")
                night = true;
            else if (arg == "--future")
                future = true;
            else if (arg == "--head-up")
                head = true;
            else if (arg == "--help") {
                std::cout << "enc-simulator [CARPETA_O_CELDA] [--smoke-frames N] [--screenshot "
                             "vista.ppm] [--ui-test]\nTodos los controles de navegacion y "
                             "simulacion estan en la interfaz grafica.\n";
                return 0;
            } else if (!arg.empty() && arg[0] == '-')
                throw std::runtime_error("Opcion desconocida: " + arg);
            else
                charts = arg;
        }
        if (!std::isfinite(scale) || scale < 100 || scale > 10000000)
            throw std::runtime_error("Escala invalida.");
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
    glfwSetErrorCallback([](int, const char* error) { std::cerr << error << '\n'; });
    if (!glfwInit())
        return 2;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    GLFWwindow* window = glfwCreateWindow(
        1440, 920, (std::string("ENC ") + enc::version() + " / Simulador de navegacion").c_str(),
        nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 3;
    }
    glfwSetWindowSizeLimits(window, 1100, 760, GLFW_DONT_CARE, GLFW_DONT_CARE);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    auto& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    io.FontGlobalScale = 1.05f;
    ImGui::StyleColorsDark();
    auto& style = ImGui::GetStyle();
    style.WindowRounding = 0;
    style.FrameRounding = 4;
    style.GrabRounding = 4;
    style.WindowPadding = ImVec2(14, 10);
    style.ItemSpacing = ImVec2(8, 7);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(.055f, .09f, .125f, 1);
    style.Colors[ImGuiCol_Button] = ImVec4(.11f, .23f, .29f, 1);
    style.Colors[ImGuiCol_ButtonHovered] = ImVec4(.16f, .4f, .44f, 1);
    style.Colors[ImGuiCol_CheckMark] = ImVec4(.32f, .83f, .73f, 1);
    style.Colors[ImGuiCol_SliderGrab] = ImVec4(.32f, .83f, .73f, 1);
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL2_Init();
    int result = 0;
    {
        sim::App app;
        app.truth.heading = 0;
        app.truth.courseOverGround = 0;
        app.truth.speedOverGround = 10;
        app.truth.rateOfTurn = 0;
        app.report(app.viewer.resize(app.mapWidth(), app.mapHeight()));
        app.profile(1);
        const bool loaded = app.load(charts);
        if (!loaded && (smoke || test)) {
            std::cerr << app.message << '\n';
            result = 4;
        }
        app.viewer.setTheme(night ? enc::Theme::Night : enc::Theme::Day);
        app.ship.showFutureOutlines = future;
        app.applyShip();
        if (head) {
            app.navigation.orientation = enc::ChartOrientation::HeadUp;
            app.applyNavigation();
        }
        app.setScale(scale);
        app.running = run;
        double previous = glfwGetTime();
        int frames = 0;
        MouseWalkthrough walkthrough;
        try {
            while (!result && !glfwWindowShouldClose(window)) {
                glfwPollEvents();
                glfwGetWindowSize(window, &app.width, &app.height);
                glfwGetFramebufferSize(window, &app.frameWidth, &app.frameHeight);
                const double now = glfwGetTime(), elapsed = now - previous;
                previous = now;
                if (app.frameWidth <= 0 || app.frameHeight <= 0) {
                    glfwWaitEventsTimeout(.05);
                    continue;
                }
                app.report(app.viewer.resize(app.mapWidth(), app.mapHeight()));
                app.tick(elapsed);
                ImGui_ImplOpenGL2_NewFrame();
                ImGui_ImplGlfw_NewFrame();
                if (test)
                    walkthrough.input(app);
                ImGui::NewFrame();
                app.drawInterface();
                app.handleMap();
                ImGui::Render();
                glViewport(0, 0, app.frameWidth, app.frameHeight);
                glClearColor(.05f, .09f, .12f, 1);
                glClear(GL_COLOR_BUFFER_BIT);
                const double sx = double(app.frameWidth) / app.width,
                             sy = double(app.frameHeight) / app.height;
                const auto rendered =
                    app.viewer.render({0, static_cast<int>(sim::footerHeight * sy),
                                       static_cast<int>(app.mapWidth() * sx),
                                       static_cast<int>(app.mapHeight() * sy)});
                if (!rendered)
                    throw std::runtime_error(rendered.message);
                ImGui_ImplOpenGL2_RenderDrawData(ImGui::GetDrawData());
                ++frames;
                const bool done = test ? walkthrough.finished() : (smoke > 0 && frames >= smoke);
                if (done) {
                    if (test)
                        walkthrough.verify(app);
                    if (!screenshot.empty())
                        capture(app.frameWidth, app.frameHeight, screenshot);
                    glfwSetWindowShouldClose(window, GLFW_TRUE);
                }
                glfwSwapBuffers(window);
            }
        } catch (const std::exception& e) {
            std::cerr << e.what() << '\n';
            if (!screenshot.empty())
                capture(app.frameWidth, app.frameHeight, screenshot);
            result = 5;
        }
        app.report(app.viewer.releaseGraphicsResources());
    }
    ImGui_ImplOpenGL2_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
