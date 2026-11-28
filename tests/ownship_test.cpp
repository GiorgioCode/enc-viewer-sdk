// ownship_test.cpp — Contratos de sensores, geometría, predicción, cámara y referencia radar.
// Compara cinemática con soluciones analíticas y comprueba invariantes de la API pública.
#include "detail/app_state.h"
#include "detail/radar_overlay.h"
#include <cmath>
#include <enc/enc.h>
#include <iostream>
#include <limits>
#include <stdexcept>
namespace {
constexpr double pi = 3.14159265358979323846;
void require(bool value, const char* text) {
    if (!value)
        throw std::runtime_error(text);
}
void ok(enc::Status s) {
    if (!s)
        throw std::runtime_error(s.message);
}
double distance(enc::GeoPoint a, enc::GeoPoint b) {
    const double x = std::remainder(a.lon - b.lon, 360.) * pi / 180 *
                     std::cos((a.lat + b.lat) * pi / 360),
                 y = (a.lat - b.lat) * pi / 180;
    return std::hypot(x, y) * 6371008.8;
}
enc::OwnShipSettings installation() {
    enc::OwnShipSettings s;
    s.geometry = enc::OwnShipGeometry{150, 24, {20, 2}};
    s.sensors = {{"GPS", enc::SensorKind::GNSS, {12, -4}},
                 {"AIS", enc::SensorKind::AISPosition, {8, 5}},
                 {"R1", enc::SensorKind::Radar, {31, 0}},
                 {"R2", enc::SensorKind::Radar, {65, -3}}};
    return s;
}
void sensors() {
    enc::Viewer viewer;
    auto config = installation();
    ok(viewer.configureOwnShip(config));
    for (double lat : {0., 42., 80., -80.})
        for (double hdg : {0., 90., 180., 270.}) {
            enc::OwnShip trueShip;
            trueShip.position = {179.9999, lat};
            trueShip.heading = hdg;
            trueShip.courseOverGround = 37;
            trueShip.speedOverGround = 9;
            trueShip.rateOfTurn = 12;
            for (int i = 0; i < 2; ++i) {
                const auto& sensor = config.sensors[i];
                const auto raw =
                    enc::vesselPointPosition(trueShip, config.geometry->ccrp, sensor.location);
                require(bool(raw), "No convierte el sensor a WGS84.");
                enc::OwnShipReport report;
                report.navigation = trueShip;
                report.navigation.position = raw.value;
                report.sensorId = sensor.id;
                report.positionReference = report.velocityReference = enc::ShipReference::Sensor;
                const double a = hdg * pi / 180, f = sensor.location.forward - 20,
                             s = sensor.location.starboard - 2,
                             e = f * std::sin(a) + s * std::cos(a),
                             n = f * std::cos(a) - s * std::sin(a), omega = 12 * pi / 10800,
                             ve = 9. * 1852 / 3600 * std::sin(37 * pi / 180) + omega * n,
                             vn = 9. * 1852 / 3600 * std::cos(37 * pi / 180) - omega * e;
                report.navigation.speedOverGround = std::hypot(ve, vn) * 3600 / 1852;
                report.navigation.courseOverGround =
                    std::fmod(std::atan2(ve, vn) * 180 / pi + 360, 360.);
                ok(viewer.setOwnShipReport(report));
                const auto resolved = viewer.ownShip();
                require(resolved && distance(resolved->position, trueShip.position) < .001,
                        "Compensacion posicional incorrecta.");
                require(std::abs(*resolved->speedOverGround - 9) < 1e-9 &&
                            std::abs(*resolved->courseOverGround - 37) < 1e-9,
                        "Falta compensacion de velocidad angular.");
                report.positionReference = report.velocityReference = enc::ShipReference::CCRP;
                report.navigation = trueShip;
                ok(viewer.setOwnShipReport(report));
                require(distance(viewer.ownShip()->position, trueShip.position) < 1e-8,
                        "Aplica offset dos veces.");
            }
        }
    enc::OwnShipReport missing;
    missing.sensorId = "GPS";
    missing.positionReference = enc::ShipReference::Sensor;
    const auto before = viewer.ownShip();
    require(!viewer.setOwnShipReport(missing), "Acepta brazo no nulo sin HDG.");
    require(distance(before->position, viewer.ownShip()->position) == 0,
            "El fallo cambia el estado confirmado.");
    auto invalid = config;
    invalid.geometry->beam = -1;
    require(!viewer.configureOwnShip(invalid), "Acepta manga negativa.");
    require(viewer.ownShipInfo().settings.geometry->beam == 24,
            "Geometria invalida no transaccional.");
    invalid = config;
    invalid.sensors.push_back(config.sensors.front());
    require(!viewer.configureOwnShip(invalid), "Acepta IDs de sensores repetidos.");
    auto own = *viewer.ownShip();
    own.rateOfTurn = std::numeric_limits<double>::quiet_NaN();
    require(!viewer.setOwnShip(own), "Acepta ROT no finito.");
    auto report = *viewer.ownShipInfo().report;
    report.positionReference = enc::ShipReference::Sensor;
    report.velocityReference = enc::ShipReference::Sensor;
    report.sensorId = "GPS";
    report.navigation.rateOfTurn.reset();
    ok(viewer.setOwnShipReport(report));
    require(!viewer.ownShip()->speedOverGround && !viewer.ownShipInfo().indication.empty(),
            "Inventa velocidad compensada sin ROT.");
}
void prediction() {
    enc::OwnShip ship;
    ship.position = {0, 0};
    ship.heading = 0;
    ship.courseOverGround = 0;
    ship.speedOverGround = 1;
    ship.rateOfTurn = 0;
    auto p = enc::propagateOwnShip(ship, 3600);
    require(bool(p), "Prediccion recta fallida.");
    require(std::abs(p.value.position.lat * pi / 180 * 6371008.8 - 1852) < 1e-6,
            "Una hora a un nudo no es una NM.");
    ship.speedOverGround = 10;
    ship.rateOfTurn = 30;
    ship.heading = 350;
    ship.courseOverGround = 10;
    p = enc::propagateOwnShip(ship, 180);
    require(bool(p), "Prediccion curva fallida.");
    const double radius = (10. * 1852 / 3600) / (30 * pi / 10800),
                 east = radius * (std::cos(10 * pi / 180) - std::cos(100 * pi / 180)),
                 north = radius * (std::sin(100 * pi / 180) - std::sin(10 * pi / 180));
    const auto expected = enc::destination({0, 0}, std::atan2(east, north) * 180 / pi,
                                           std::hypot(east, north) / 1852);
    require(distance(p.value.position, expected) < 1e-6, "Curva no coincide con arco analitico.");
    require(std::abs(*p.value.heading - 80) < 1e-9 &&
                std::abs(*p.value.courseOverGround - 100) < 1e-9,
            "Pierde HDG-COG o cruce de norte.");
    ship.rateOfTurn = -30;
    ship.heading = 10;
    ship.courseOverGround = 0;
    const auto port = enc::propagateOwnShip(ship, 180);
    require(port.value.position.lon < 0, "Signo ROT a babor incorrecto.");
    ship.rateOfTurn = 1e-12;
    const auto near = enc::propagateOwnShip(ship, 60);
    ship.rateOfTurn = 0;
    require(distance(near.value.position, enc::propagateOwnShip(ship, 60).value.position) < 1e-6,
            "Discontinuidad ROT cero.");
    ship.speedOverGround = 0;
    ship.courseOverGround.reset();
    ship.rateOfTurn = 30;
    p = enc::propagateOwnShip(ship, 120);
    require(p && distance(p.value.position, ship.position) < 1e-9, "Buque detenido deriva.");
    const auto samples = enc::predictOwnShip(ship, 61, 5);
    require(samples && samples.value.size() == 14 && samples.value.back().seconds == 61,
            "Falta extremo temporal.");
    require(!enc::predictOwnShip(ship, 4000) && !enc::predictOwnShip(ship, 10, 0),
            "Acepta limites predictivos invalidos.");
}
void navigation() {
    enc::Viewer viewer;
    ok(viewer.resize(1000, 800));
    enc::OwnShip own;
    own.position = {179.999, 60};
    own.heading = 90;
    own.courseOverGround = 90;
    own.speedOverGround = 10;
    ok(viewer.setOwnShip(own));
    auto c = viewer.camera();
    c.center = own.position;
    c.referenceLatitude = 60;
    c.pixelsPerDegree = 10000;
    for (auto projection : {enc::Projection::LocalEquirectangular, enc::Projection::Mercator}) {
        c.projection = projection;
        ok(viewer.setOwnShip(own));
        ok(viewer.setCamera(c));
        enc::NavigationSettings n;
        n.orientation = enc::ChartOrientation::HeadUp;
        n.motion = enc::ChartMotion::Follow;
        ok(viewer.configureNavigation(n));
        auto p = viewer.geoToScreen(own.position);
        require(std::hypot(p.x - 500, p.y - 400) < 1e-6, "Seguimiento fuera de centro.");
        auto ahead = enc::destination(own.position, 90, .01);
        auto q = viewer.geoToScreen(ahead);
        require(q.y < p.y && std::abs(q.x - p.x) < 1, "Proa arriba no orienta HDG.");
        own.heading = 359;
        ok(viewer.setOwnShip(own));
        own.heading = 0;
        ok(viewer.setOwnShip(own));
        require(std::abs(viewer.camera().rotationDegrees) < 1e-9, "Discontinuidad de norte.");
        ok(viewer.panBy(80, 40));
        require(viewer.navigationInfo().suspended, "Arrastre no suspende seguimiento.");
        viewer.resumeNavigation();
        require(!viewer.navigationInfo().suspended, "No retoma seguimiento.");
        n.orientation = enc::ChartOrientation::NorthUp;
        n.motion = enc::ChartMotion::TrueMotion;
        ok(viewer.configureNavigation(n));
        const auto initial = viewer.camera();
        own.position = enc::destination(own.position, 90, .01);
        ok(viewer.setOwnShip(own));
        require(distance(initial.center, viewer.camera().center) < 1e-6,
                "TM mueve carta antes del margen.");
        own.position = enc::destination(own.position, 90, 10);
        ok(viewer.setOwnShip(own));
        p = viewer.geoToScreen(own.position);
        require(p.x >= 200 && p.x <= 800 && p.y >= 160 && p.y <= 640, "TM no reencuadra.");
        own.heading.reset();
        n.orientation = enc::ChartOrientation::HeadUp;
        ok(viewer.configureNavigation(n));
        ok(viewer.setOwnShip(own));
        require(viewer.navigationInfo().effectiveOrientation == enc::ChartOrientation::NorthUp &&
                    !viewer.navigationInfo().indication.empty(),
                "Sin HDG no indica fallback.");
        own.heading = 90;
    }
}
void radarAndGeometry() {
    enc::Viewer viewer;
    auto config = installation();
    ok(viewer.configureOwnShip(config));
    enc::OwnShip own;
    own.position = {179.9999, 60};
    own.heading = 90;
    own.courseOverGround = 90;
    own.speedOverGround = 8;
    ok(viewer.setOwnShip(own));
    enc::RadarSettings r;
    r.reference = enc::RadarReference::OwnShip;
    r.antennaId = "R1";
    r.mode = enc::RadarMode::ExternalEchoes;
    ok(viewer.configureRadar(r));
    const auto echo = enc::destination(own.position, 20, .3);
    ok(viewer.setRadarEchoes({{echo, 1}}));
    auto info = viewer.radarInfo();
    require(info.available && info.antennaPosition, "Antena no resuelta.");
    require(distance(info.settings.origin, own.position) < 1e-9, "Referencia radar no es CCRP.");
    require(distance(*info.antennaPosition, own.position) > 10, "Antena confundida con CCRP.");
    own.position = enc::destination(own.position, 70, .2);
    ok(viewer.setOwnShip(own));
    r.antennaId = "R2";
    ok(viewer.configureRadar(r));
    require(viewer.radarInfo().echoCount == 1, "Mover o cambiar antena borra ecos externos.");
    enc::detail::overlays::Radar local;
    local.origin = {179.9999, 60};
    local.external = true;
    local.addEcho(local.local({echo.lon, echo.lat}), 1);
    local.origin = {-179.999, 60};
    require(distance({local.coast[0].position.lon, local.coast[0].position.lat}, echo) < 1e-6,
            "Eco se mueve con antena.");
    require(std::abs(local.local({179.999, 60}).east) < 1,
            "Radar cruza el mundo en antimeridiano.");
    const auto stern = enc::vesselPointPosition(own, config.geometry->ccrp, {0, 0}),
               bow = enc::vesselPointPosition(own, config.geometry->ccrp, {150, 0}),
               port = enc::vesselPointPosition(own, config.geometry->ccrp, {75, -12}),
               starboard = enc::vesselPointPosition(own, config.geometry->ccrp, {75, 12});
    require(stern && bow && port && starboard &&
                std::abs(distance(stern.value, bow.value) - 150) < .05 &&
                std::abs(distance(port.value, starboard.value) - 24) < .05,
            "Dimensiones reales del casco incorrectas.");
    enc::detail::overlays::Radar cache;
    cache.followOwnShip = true;
    cache.rangeNm = 1;
    cache.addEcho({-1.2, -.1}, 1);
    require(cache.coast.size() == 1, "La cache extendida pierde ecos al oeste del alcance.");
    own.heading.reset();
    ok(viewer.setOwnShip(own));
    require(!viewer.radarInfo().available, "Radar aplica offset sin HDG.");
}
} // namespace
int main() {
    try {
        sensors();
        prediction();
        navigation();
        radarAndGeometry();
        std::cout << "Sensores, CCRP, prediccion, navegacion y radar correctos.\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
