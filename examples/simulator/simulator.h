// simulator.h — Estado del consumidor gráfico, mandos y reloj cinemático.
#pragma once
#include "../common/radar_scenario.h"
#include <enc/enc.h>
#include <map>
#include <string>
#include <utility>
namespace sim {
constexpr int panelWidth = 420, toolbarHeight = 80, footerHeight = 30;
struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
};
struct App {
    enc::Viewer viewer;
    enc_examples::RadarScenario radarScenario;
    enc::OwnShip truth;
    enc::OwnShipSettings ship;
    enc::NavigationSettings navigation;
    enc::GeoPoint start;
    std::string source = "GPS1", radarSource = "RADAR1", message = "Listo";
    char chartPath[4096]{};
    int width = 1440, height = 920, frameWidth = 1440, frameHeight = 920, preset = 1;
    double time = 0, accumulator = 0, timeScale = 1, drift = 0, travelledMetres = 0;
    bool running = false, place = false, contactsVisible = true;
    std::vector<enc::Contact> traffic, initialTraffic;
    std::map<std::string, Rect> controls;
    int mapWidth() const {
        return width - panelWidth;
    }
    int mapHeight() const {
        return height - toolbarHeight - footerHeight;
    }
    void report(enc::Status status);
    bool load(const std::filesystem::path& source);
    void profile(int index);
    void emit();
    void applyShip();
    void applyNavigation();
    void step(double seconds);
    void tick(double elapsed);
    void reset();
    void placeAt(enc::GeoPoint p);
    void setScale(double denominator);
    void recenter();
    void drawInterface();
    void handleMap();
    void rememberControl(const char* id);
    bool button(const char* label, const char* id = nullptr);
    bool checkbox(const char* label, bool& value, const char* id = nullptr);
};
} // namespace sim
