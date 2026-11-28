// simulator_test.cpp — Regresión de movimiento real a 10 kn y reloj independiente del radar.
// Comprueba desplazamiento WGS84 y en pantalla contra magnitudes físicas, sin ventana.
#include "detail/radar_overlay.h"
#include "simulator.h"
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
namespace {
constexpr double pi = 3.14159265358979323846;
void require(bool v, const char* message) {
    if (!v)
        throw std::runtime_error(message);
}
void ok(enc::Status s) {
    if (!s)
        throw std::runtime_error(s.message);
}
double metres(enc::GeoPoint a, enc::GeoPoint b) {
    const double la = a.lat * pi / 180, lb = b.lat * pi / 180, dy = (lb - la) / 2,
                 dx = std::remainder(b.lon - a.lon, 360.) * pi / 360;
    return 2 * 6371008.8 *
           std::asin(std::sqrt(std::sin(dy) * std::sin(dy) +
                               std::cos(la) * std::cos(lb) * std::sin(dx) * std::sin(dx)));
}
void motionAndClock() {
    sim::App a;
    a.truth.position = {-71, 42};
    a.start = a.truth.position;
    a.truth.heading = 0;
    a.truth.courseOverGround = 0;
    a.truth.speedOverGround = 10;
    a.truth.rateOfTurn = 0;
    ok(a.viewer.resize(a.mapWidth(), a.mapHeight()));
    a.profile(1);
    auto initialCamera = a.viewer.camera();
    initialCamera.center = a.truth.position;
    initialCamera.referenceLatitude = a.truth.position.lat;
    ok(a.viewer.setCamera(initialCamera));
    enc::RadarSettings radar;
    radar.visible = true;
    radar.reference = enc::RadarReference::OwnShip;
    radar.antennaId = "RADAR1";
    ok(a.viewer.configureRadar(radar));
    a.navigation.orientation = enc::ChartOrientation::NorthUp;
    a.navigation.motion = enc::ChartMotion::TrueMotion;
    a.applyNavigation();
    a.setScale(6000);
    a.recenter();
    const auto start = a.truth.position;
    const auto camera = a.viewer.camera();
    const auto pixel = a.viewer.geoToScreen(start);
    const double mpp = a.viewer.scaleInfo().metresPerPixel;
    a.tick(1);
    require(a.time == 0 && metres(start, a.truth.position) < 1e-6,
            "La pausa de marcha mueve el buque.");
    require(std::abs(a.viewer.radarInfo().seconds - 1) < 1e-9,
            "La pausa de marcha detiene el radar.");
    require(std::abs(a.viewer.radarInfo().sweepRadians - 144 * pi / 180) < 1e-9,
            "RPM no coincide con tiempo real.");
    a.running = true;
    for (int i = 0; i < 10; ++i)
        a.tick(1);
    const double expected = 10. * 1852 / 3600 * 10;
    require(std::abs(metres(start, a.truth.position) - expected) < .001,
            "10 kn durante 10 s no desplaza 51.444 m.");
    const auto moved = a.viewer.geoToScreen(a.truth.position);
    require(std::abs((pixel.y - moved.y) * mpp - expected) < .1,
            "El barco no avanza por la carta a escala real.");
    require(metres(camera.center, a.viewer.camera().center) < 1e-6,
            "La carta sigue al buque en movimiento verdadero.");
    require(std::abs(a.travelledMetres - expected) < 1e-8, "Recorrido mostrado incorrecto.");
    require(std::abs(a.viewer.contactTime() - 10) < 1e-8 &&
                std::abs(a.viewer.radarInfo().seconds - 11) < 1e-8,
            "Los relojes se duplican o se mezclan.");
    a.running = false;
    const auto stopped = a.truth.position;
    const auto oldRadar = a.viewer.radarInfo().seconds;
    a.tick(.75);
    require(metres(stopped, a.truth.position) < 1e-8 && a.viewer.radarInfo().seconds > oldRadar,
            "El radar debe seguir girando con el buque pausado.");
    radar = a.viewer.radarInfo().settings;
    radar.paused = true;
    ok(a.viewer.configureRadar(radar));
    const auto frozen = a.viewer.radarInfo().seconds;
    a.tick(1);
    require(a.viewer.radarInfo().seconds == frozen, "Pausar barrido no congela el radar.");
    radar.paused = false;
    ok(a.viewer.configureRadar(radar));
    a.step(10);
    require(a.viewer.radarInfo().seconds == frozen,
            "Paso de navegación adelanta también el barrido real.");
    auto badNoise = a.radarScenario.noise;
    badNoise.receiver = std::numeric_limits<double>::quiet_NaN();
    require(!a.radarScenario.configureNoise(badNoise), "Acepta ruido no finito.");
    radar.mode = enc::RadarMode::Simulation;
    require(a.viewer.configureRadar(radar).code == enc::ErrorCode::Unsupported,
            "El SDK conserva un generador de sensores.");
}
void noise() {
    using enc_examples::radarNoiseReturn;
    const enc_examples::RadarLocalPoint east{.3, 0}, west{-.3, 0};
    const double first = radarNoiseReturn(east, 42, .5, 1, 24);
    require(first > 0 && first == radarNoiseReturn(east, 42, .5, 1, 24), "Ruido no determinista.");
    require(radarNoiseReturn(west, 42, .5, 1, 24) == 0, "Ruido antes de pasar el barrido.");
    require(radarNoiseReturn(east, 42, .5, 1.1, 24) < first, "El ruido no decae.");
    require(radarNoiseReturn(east, 42, 0, 1, 24) == 0, "Ruido cero no desactiva retornos.");
}

} // namespace
int main() {
    try {
        motionAndClock();
        noise();
        std::cout << "10 kn = 51.444 m / 10 s; movimiento en carta, barrido y ruido correctos.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
