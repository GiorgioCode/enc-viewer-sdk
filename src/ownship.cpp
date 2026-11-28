// ownship.cpp — Compensación rígida de sensores, predicción y modos de navegación del buque.
// No adquiere sensores ni integra movimiento implícitamente: el anfitrión entrega cada informe.
#include "detail/camera.h"
#include "detail/gdal_support.h"
#include "viewer_impl.h"
#include <algorithm>
#include <cmath>
#include <set>

namespace enc {
namespace {
constexpr double pi = 3.14159265358979323846;
double degrees(double x) {
    return std::fmod(std::fmod(x, 360.) + 360., 360.);
}
bool finitePoint(VesselPoint p) {
    return std::isfinite(p.forward) && std::isfinite(p.starboard) && std::abs(p.forward) <= 2000 &&
           std::abs(p.starboard) <= 2000;
}
bool isAngle(std::optional<double> a) {
    return !a || (std::isfinite(*a) && *a >= 0 && *a < 360);
}
// Brazo en coordenadas EN, en metros; el rumbo crece en sentido horario.
std::pair<double, double> arm(double heading, VesselPoint from, VesselPoint to) {
    const double a = heading * pi / 180, f = to.forward - from.forward,
                 s = to.starboard - from.starboard;
    return {f * std::sin(a) + s * std::cos(a), f * std::cos(a) - s * std::sin(a)};
}
const SensorMount* sensor(const OwnShipSettings& settings, const std::string& id) {
    for (const auto& s : settings.sensors)
        if (s.id == id)
            return &s;
    return nullptr;
}
GeoPoint translate(GeoPoint p, double east, double north) {
    return destination(p, std::atan2(east, north) * 180 / pi, std::hypot(east, north) / 1852);
}
Status validateSettings(const OwnShipSettings& s) {
    if (s.symbol != OwnShipSymbol::Automatic && s.symbol != OwnShipSymbol::Symbol &&
        s.symbol != OwnShipSymbol::TrueScale)
        return detail::invalid("Modo de símbolo propio inválido.");
    if (!std::isfinite(s.outlineThresholdMm) || s.outlineThresholdMm < .5 ||
        s.outlineThresholdMm > 30 || !std::isfinite(s.vectorMinutes) || s.vectorMinutes < 0 ||
        s.vectorMinutes > 60 || !std::isfinite(s.timeMarkMinutes) || s.timeMarkMinutes < .1 ||
        s.timeMarkMinutes > 60 || s.sensors.size() > 32)
        return detail::invalid("Límites de presentación propia inválidos.");
    if (s.geometry) {
        const auto& g = *s.geometry;
        if (!std::isfinite(g.length) || !std::isfinite(g.beam) || g.length <= 0 ||
            g.length > 1000 || g.beam <= 0 || g.beam > 200 || !finitePoint(g.ccrp) ||
            g.ccrp.forward < 0 || g.ccrp.forward > g.length ||
            std::abs(g.ccrp.starboard) > g.beam / 2)
            return detail::invalid("Geometría o CCRP fuera del casco.");
    }
    std::set<std::string> ids;
    for (const auto& m : s.sensors)
        if (m.id.empty() || m.id.size() > 128 || !ids.insert(m.id).second ||
            !finitePoint(m.location) ||
            (m.kind != SensorKind::GNSS && m.kind != SensorKind::AISPosition &&
             m.kind != SensorKind::Radar))
            return detail::invalid("Sensor inválido o repetido.");
    if (!s.geometry && !s.sensors.empty())
        return detail::invalid("Los sensores requieren una geometría del buque.");
    return {};
}
} // namespace
namespace detail {
Status validateOwnShip(const OwnShip& s) {
    if (!validGeo(s.position) || !isAngle(s.heading) || !isAngle(s.courseOverGround) ||
        (s.speedOverGround && (!std::isfinite(*s.speedOverGround) || *s.speedOverGround < 0 ||
                               *s.speedOverGround > 200)) ||
        (s.rateOfTurn && (!std::isfinite(*s.rateOfTurn) || std::abs(*s.rateOfTurn) > 720)))
        return invalid("Datos de buque propio inválidos.");
    return {};
}
Result<OwnShip> resolveOwnShip(const OwnShipSettings& settings, const OwnShipReport& report) {
    auto ship = report.navigation;
    if (auto status = validateOwnShip(ship); !status)
        return {{}, status};
    if ((report.positionReference != ShipReference::CCRP &&
         report.positionReference != ShipReference::Sensor) ||
        (report.velocityReference != ShipReference::CCRP &&
         report.velocityReference != ShipReference::Sensor))
        return {{}, invalid("Referencia de sensor inválida.")};
    if (report.positionReference == ShipReference::CCRP &&
        report.velocityReference == ShipReference::CCRP)
        return {ship, {}};
    const auto* m = sensor(settings, report.sensorId);
    if (!m || !settings.geometry || m->kind == SensorKind::Radar)
        return {{}, invalid("Se requiere una fuente de posición instalada.")};
    const auto ccrp = settings.geometry->ccrp;
    const bool displaced = std::hypot(m->location.forward - ccrp.forward,
                                      m->location.starboard - ccrp.starboard) > 1e-9;
    if (displaced && !ship.heading)
        return {{}, {ErrorCode::Unsupported, "Falta HDG para compensar el brazo del sensor.", {}}};
    const auto [east, north] = arm(ship.heading.value_or(0), ccrp, m->location);
    if (report.positionReference == ShipReference::Sensor) {
        // Inversión iterativa de la proyección esférica usada para ubicar la antena.
        auto guess = translate(ship.position, -east, -north);
        for (int i = 0; i < 4; ++i) {
            const auto actual = translate(guess, east, north);
            guess.lon = wrapLongitude(guess.lon + wrapLongitude(ship.position.lon - actual.lon));
            guess.lat += ship.position.lat - actual.lat;
        }
        ship.position = guess;
    }
    if (report.velocityReference == ShipReference::Sensor && displaced && ship.speedOverGround &&
        ship.courseOverGround) {
        if (!ship.rateOfTurn) {
            ship.courseOverGround.reset();
            ship.speedOverGround.reset();
        } else {
            const double omega = *ship.rateOfTurn * pi / (180 * 60),
                         a = *ship.courseOverGround * pi / 180,
                         speed = *ship.speedOverGround * 1852 / 3600;
            const double ve = speed * std::sin(a) - omega * north,
                         vn = speed * std::cos(a) + omega * east;
            const double magnitude = std::hypot(ve, vn);
            ship.speedOverGround = magnitude < 1e-9 ? 0 : magnitude * 3600 / 1852;
            ship.courseOverGround = magnitude < 1e-9 ? ship.heading.value_or(0)
                                                     : degrees(std::atan2(ve, vn) * 180 / pi);
        }
    }
    if (auto status = validateOwnShip(ship); !status)
        return {{}, status};
    return {ship, {}};
}
} // namespace detail
Result<GeoPoint> vesselPointPosition(const OwnShip& ship, VesselPoint ccrp, VesselPoint point) {
    if (auto s = detail::validateOwnShip(ship); !s)
        return {{}, s};
    if (!finitePoint(ccrp) || !finitePoint(point))
        return {{}, detail::invalid("Punto del casco inválido.")};
    if (std::hypot(point.forward - ccrp.forward, point.starboard - ccrp.starboard) > 1e-9 &&
        !ship.heading)
        return {{}, {ErrorCode::Unsupported, "Falta HDG para orientar el casco.", {}}};
    const auto [e, n] = arm(ship.heading.value_or(0), ccrp, point);
    return {translate(ship.position, e, n), {}};
}
Result<OwnShip> propagateOwnShip(const OwnShip& ship, double seconds) {
    if (auto s = detail::validateOwnShip(ship); !s)
        return {{}, s};
    if (!std::isfinite(seconds) || seconds < 0 || seconds > 3600)
        return {{}, detail::invalid("La predicción admite 0..3600 segundos.")};
    if (!ship.speedOverGround || (!ship.courseOverGround && *ship.speedOverGround != 0))
        return {{}, {ErrorCode::Unsupported, "La predicción requiere COG/SOG.", {}}};
    OwnShip out = ship;
    const double turn = ship.rateOfTurn.value_or(0) * seconds / 60, half = turn * pi / 360,
                 sinc = std::abs(half) < 1e-8 ? 1 - half * half / 6 : std::sin(half) / half;
    const double distance = *ship.speedOverGround * seconds / 3600 * sinc;
    out.position = destination(
        ship.position, ship.courseOverGround.value_or(0) + turn / 2 + (distance < 0 ? 180 : 0),
        std::abs(distance));
    if (out.heading)
        out.heading = degrees(*out.heading + turn);
    if (out.courseOverGround)
        out.courseOverGround = degrees(*out.courseOverGround + turn);
    return {out, {}};
}
Result<std::vector<PredictedOwnShip>> predictOwnShip(const OwnShip& ship, double seconds,
                                                     double step) {
    if (!std::isfinite(step) || step < 1 || step > 3600)
        return {{}, detail::invalid("Paso predictivo fuera de 1..3600 segundos.")};
    const auto end = propagateOwnShip(ship, seconds);
    if (!end)
        return {{}, end.status};
    std::vector<PredictedOwnShip> points;
    for (int i = 0; i * step < seconds; ++i) {
        const auto p = propagateOwnShip(ship, i * step);
        points.push_back({i * step, p.value});
    }
    points.push_back({seconds, end.value});
    return {std::move(points), {}};
}
Status Viewer::configureOwnShip(const OwnShipSettings& settings) {
    if (auto s = validateSettings(settings); !s)
        return s;
    auto& state = impl_->scene.ownShip;
    std::optional<OwnShip> resolved;
    if (state.report) {
        auto r = detail::resolveOwnShip(settings, *state.report);
        if (!r)
            return r.status;
        resolved = r.value;
    }
    // setOwnShip también conserva la validación de vectores relativos y reconocimientos.
    auto savedReport = state.report;
    if (auto s = setOwnShip(resolved); !s)
        return s;
    state.report = std::move(savedReport);
    state.settings = settings;
    state.indication = state.report && state.report->navigation.speedOverGround && resolved &&
                               !resolved->speedOverGround
                           ? "Falta ROT: velocidad del sensor sin compensar, vector no disponible."
                           : "";
    detail::updateOwnShipRadar(impl_->scene);
    return {};
}
Status Viewer::setOwnShipReport(const OwnShipReport& report) {
    auto r = detail::resolveOwnShip(impl_->scene.ownShip.settings, report);
    if (!r)
        return r.status;
    if (auto s = setOwnShip(r.value); !s)
        return s;
    auto& state = impl_->scene.ownShip;
    state.report = report;
    state.indication = report.navigation.speedOverGround && !r.value.speedOverGround
                           ? "Falta ROT: velocidad del sensor sin compensar, vector no disponible."
                           : "";
    return {};
}
OwnShipInfo Viewer::ownShipInfo() const {
    const auto& state = impl_->scene.ownShip;
    OwnShipInfo out{state.settings, state.report, ownShip(), {}, state.indication};
    for (const auto& m : state.settings.sensors) {
        SensorPosition p{m, {}};
        if (out.resolved && state.settings.geometry) {
            auto r = vesselPointPosition(*out.resolved, state.settings.geometry->ccrp, m.location);
            if (r)
                p.position = r.value;
        }
        out.sensors.push_back(std::move(p));
    }
    return out;
}
Status Viewer::configureNavigation(const NavigationSettings& settings) {
    if ((settings.orientation != ChartOrientation::Manual &&
         settings.orientation != ChartOrientation::NorthUp &&
         settings.orientation != ChartOrientation::HeadUp) ||
        (settings.motion != ChartMotion::Free && settings.motion != ChartMotion::Follow &&
         settings.motion != ChartMotion::TrueMotion) ||
        !std::isfinite(settings.resetMargin) || settings.resetMargin < .05 ||
        settings.resetMargin > .4)
        return detail::invalid("Modo de navegación o margen inválido.");
    auto& s = impl_->scene;
    s.ownShip.navigation.settings = settings;
    s.ownShip.navigation.suspended = false;
    detail::updateOwnShipNavigation(s);
    return {};
}
NavigationInfo Viewer::navigationInfo() const {
    return impl_->scene.ownShip.navigation;
}
void Viewer::resumeNavigation() {
    impl_->scene.ownShip.navigation.suspended = false;
    detail::updateOwnShipNavigation(impl_->scene);
}
namespace detail {
void updateOwnShipNavigation(SceneState& s) {
    auto& nav = s.ownShip.navigation;
    const auto& config = nav.settings;
    const auto& own = s.contacts.ownShip;
    nav.indication.clear();
    nav.effectiveOrientation = config.orientation;
    if (config.orientation == ChartOrientation::HeadUp && (!own || !own->heading)) {
        nav.effectiveOrientation = ChartOrientation::NorthUp;
        nav.indication = "Falta HDG: norte arriba.";
    }
    // Al girar se mantiene fijo el punto propio de pantalla (no el centro de la ventana).
    if (nav.effectiveOrientation != ChartOrientation::Manual) {
        const auto before = own ? toScreen(s, {own->position.lon, own->position.lat}) : Point{};
        s.rotation = nav.effectiveOrientation == ChartOrientation::HeadUp
                         ? std::remainder(-*own->heading, 360.)
                         : 0;
        if (own && s.width > 0 && s.height > 0) {
            const auto after = toScreen(s, {own->position.lon, own->position.lat});
            panBy(s, before.x - after.x, before.y - after.y);
        }
    }
    if (!own) {
        if (config.motion != ChartMotion::Free)
            nav.indication += " Sin buque propio.";
        return;
    }
    if (nav.suspended || config.motion == ChartMotion::Free || s.width <= 0 || s.height <= 0)
        return;
    const auto p = toScreen(s, {own->position.lon, own->position.lat});
    const double margin = config.resetMargin;
    if (config.motion == ChartMotion::TrueMotion && p.x >= s.width * margin &&
        p.x <= s.width * (1 - margin) && p.y >= s.height * margin && p.y <= s.height * (1 - margin))
        return;
    double x = s.width * .5, y = s.height * .5;
    if (config.lookAhead) {
        const auto ahead = destination(
            own->position, own->courseOverGround.value_or(own->heading.value_or(0)), .1);
        const auto q = toScreen(s, {ahead.lon, ahead.lat});
        const double d = std::hypot(q.x - p.x, q.y - p.y);
        if (d > 1e-9) {
            const double radius = std::min(s.width, s.height) * .2;
            x -= radius * (q.x - p.x) / d;
            y -= radius * (q.y - p.y) / d;
        }
    }
    panBy(s, x - p.x, y - p.y);
}
void updateOwnShipRadar(SceneState& s) {
    auto& r = s.radar;
    if (!r.followOwnShip)
        return;
    r.available = false;
    r.indication = "Radar vinculado: falta buque propio o antena con HDG.";
    const auto& own = s.contacts.ownShip;
    const auto& settings = s.ownShip.settings;
    const auto* mount = sensor(settings, r.antennaId);
    if (!own || !settings.geometry || !mount || mount->kind != SensorKind::Radar)
        return;
    const auto antenna = vesselPointPosition(*own, settings.geometry->ccrp, mount->location);
    if (!antenna)
        return;
    r.available = true;
    r.indication.clear();
    r.origin = {antenna.value.lon, antenna.value.lat};
    r.measurementOrigin = {own->position.lon, own->position.lat};
}
} // namespace detail
} // namespace enc
