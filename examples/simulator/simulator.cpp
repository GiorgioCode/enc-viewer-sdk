// simulator.cpp — Reloj fijo, movimiento del CCRP e informes sintéticos de sensores instalados.
// El estado real simulado se conserva separado de las posiciones que recibe el SDK.
#include "simulator.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace sim {
namespace {
constexpr double pi = 3.14159265358979323846;
double angle(double d) {
    return std::fmod(std::fmod(d, 360.) + 360., 360.);
}
} // namespace
void App::report(enc::Status status) {
    if (!status)
        message = status.message;
}
void App::profile(int index) {
    preset = index;
    const double length = index == 0   ? 20
                          : index == 1 ? 150
                                       : 300,
                 beam = index == 0   ? 5
                        : index == 1 ? 24
                                     : 48;
    ship.geometry = enc::OwnShipGeometry{length, beam, {length * .14, 0}};
    ship.sensors = {{"GPS1", enc::SensorKind::GNSS, {length * .1, -beam * .15}},
                    {"GPS2", enc::SensorKind::GNSS, {length * .13, beam * .15}},
                    {"AIS", enc::SensorKind::AISPosition, {length * .12, beam * .12}},
                    {"RADAR1", enc::SensorKind::Radar, {length * .18, 0}},
                    {"RADAR2", enc::SensorKind::Radar, {length * .25, -beam * .1}}};
    applyShip();
}
bool App::load(const std::filesystem::path& path) {
    running = false;
    const bool first = viewer.sceneInfo().cellCount == 0;
    const auto loaded = viewer.loadFolder(path);
    radarScenario.clear();
    if (!loaded) {
        report(loaded);
        return false;
    }
    std::snprintf(chartPath, sizeof(chartPath), "%s", path.string().c_str());
    // El consumidor elige el área inicial; el SDK no inventa posiciones de sensores.
    if (first && path.filename() == "sample-charts") {
        // Vista inicial de demostración del puerto de Boston, dentro de las celdas incluidas.
        auto c = viewer.camera();
        c.center = {-71.04, 42.355};
        report(viewer.setCamera(c));
    }
    viewer.enableRadar(true);
    enc::RadarSettings radar = viewer.radarInfo().settings;
    const auto initialWater = radar.origin;
    viewer.enableRadar(false);
    // Reinicializar con un visor temporal no es necesario: el origen inicial se obtiene
    // de áreas de profundidad mediante la consulta pública.
    auto center = viewer.camera().center;
    double best = 1e100;
    for (const auto& f : viewer.queryFeatures({}, "DEPARE")) {
        if (!f.bounds.valid)
            continue;
        const double lon = f.bounds.west + std::remainder(f.bounds.east - f.bounds.west, 360.) / 2;
        enc::GeoPoint p{std::remainder(lon, 360.), (f.bounds.south + f.bounds.north) / 2};
        if (f.position)
            p = *f.position;
        const double d = std::hypot(p.lon - center.lon, p.lat - center.lat);
        if (d < best) {
            best = d;
            start = p;
        }
    }
    if (best == 1e100)
        start = center;
    if (first)
        start = initialWater;
    truth.position = start;
    truth.heading = 0;
    truth.courseOverGround = 0;
    truth.speedOverGround = 10;
    truth.rateOfTurn = 0;
    time = accumulator = travelledMetres = 0;
    drift = 0;
    applyShip();
    radar = viewer.radarInfo().settings;
    radar.reference = enc::RadarReference::OwnShip;
    radar.antennaId = radarSource;
    radar.visible = true;
    radar.rangeNm = .75;
    radar.opacity = .4;
    report(viewer.configureRadar(radar));
    navigation.orientation = enc::ChartOrientation::NorthUp;
    navigation.motion = enc::ChartMotion::TrueMotion;
    navigation.lookAhead = true;
    applyNavigation();
    setScale(6000);
    recenter();
    traffic.clear();
    viewer.clearContacts();
    for (int i = 0; i < 4; ++i) {
        enc::Contact c;
        c.id = "sim:" + std::to_string(i);
        c.name = i % 2 ? "Radar seguido" : "AIS activo";
        c.source = i % 2 ? enc::ContactSource::Radar : enc::ContactSource::AIS;
        c.state = enc::ContactState::Activated;
        c.position = enc::destination(start, 45 + i * 85, .25 + i * .12);
        c.heading = angle(210 + i * 27);
        c.courseOverGround = c.heading;
        c.speedOverGround = 3 + i;
        traffic.push_back(c);
    }
    initialTraffic = traffic;
    report(viewer.upsertContacts(traffic));
    message = "Cartas cargadas.";
    return true;
}
void App::emit() {
    truth.courseOverGround = angle(truth.heading.value_or(0) + drift);
    enc::OwnShipReport reportValue;
    reportValue.navigation = truth;
    reportValue.sensorId = source;
    reportValue.positionReference = reportValue.velocityReference = enc::ShipReference::Sensor;
    const auto it = std::find_if(ship.sensors.begin(), ship.sensors.end(),
                                 [&](const auto& s) { return s.id == source; });
    if (it == ship.sensors.end() || !ship.geometry)
        return;
    const auto p = enc::vesselPointPosition(truth, ship.geometry->ccrp, it->location);
    if (!p) {
        report(p.status);
        return;
    }
    reportValue.navigation.position = p.value;
    const double a = *truth.heading * pi / 180,
                 f = it->location.forward - ship.geometry->ccrp.forward,
                 st = it->location.starboard - ship.geometry->ccrp.starboard,
                 e = f * std::sin(a) + st * std::cos(a), n = f * std::cos(a) - st * std::sin(a),
                 omega = truth.rateOfTurn.value_or(0) * pi / (180 * 60),
                 c = *truth.courseOverGround * pi / 180,
                 speed = truth.speedOverGround.value_or(0) * 1852 / 3600,
                 ve = speed * std::sin(c) + omega * n, vn = speed * std::cos(c) - omega * e;
    reportValue.navigation.speedOverGround = std::hypot(ve, vn) * 3600 / 1852;
    reportValue.navigation.courseOverGround = angle(std::atan2(ve, vn) * 180 / pi);
    report(viewer.setOwnShipReport(reportValue));
}
void App::applyShip() {
    const auto status = viewer.configureOwnShip(ship);
    if (!status) {
        report(status);
        ship = viewer.ownShipInfo().settings;
        return;
    }
    emit();
}
void App::applyNavigation() {
    report(viewer.configureNavigation(navigation));
}
void App::step(double seconds) {
    const int count = static_cast<int>(std::ceil(seconds / .05));
    for (int i = 0; i < count; ++i) {
        const double dt = std::min(.05, seconds - i * .05);
        if (dt <= 0)
            break;
        const auto next = enc::propagateOwnShip(truth, dt);
        if (!next) {
            report(next.status);
            running = false;
            break;
        }
        truth = next.value;
        time += dt;
        travelledMetres += truth.speedOverGround.value_or(0) * 1852 / 3600 * dt;
        report(viewer.advanceContacts(dt));
        for (auto& c : traffic)
            c.position =
                enc::destination(c.position, *c.courseOverGround, *c.speedOverGround * dt / 3600);
        emit();
    }
    if (!traffic.empty())
        report(viewer.upsertContacts(traffic));
}
void App::tick(double elapsed) {
    if (!std::isfinite(elapsed) || elapsed < 0)
        return;
    report(viewer.advanceRadar(elapsed));
    if (running) {
        accumulator += elapsed * timeScale;
        const int steps = static_cast<int>(std::min(accumulator / .05, 200.));
        if (steps) {
            step(steps * .05);
            accumulator -= steps * .05;
        }
    }
    report(radarScenario.update(viewer));
}

void App::reset() {
    running = false;
    truth.position = start;
    truth.heading = 0;
    truth.speedOverGround = 10;
    truth.courseOverGround = 0;
    truth.rateOfTurn = 0;
    drift = 0;
    time = accumulator = travelledMetres = 0;
    traffic = initialTraffic;
    viewer.clearContacts();
    report(viewer.upsertContacts(traffic));
    emit();
    recenter();
    message = "Escenario reiniciado; reloj de sensores monotono conservado.";
}
void App::placeAt(enc::GeoPoint p) {
    truth.position = start = p;
    emit();
    recenter();
    place = false;
}
void App::setScale(double denominator) {
    auto c = viewer.camera();
    const double current = viewer.scaleInfo().denominator;
    if (current > 0)
        c.pixelsPerDegree *= current / denominator;
    report(viewer.setCamera(c));
}
void App::recenter() {
    auto c = viewer.camera();
    c.center = truth.position;
    report(viewer.setCamera(c));
    viewer.resumeNavigation();
}
} // namespace sim
