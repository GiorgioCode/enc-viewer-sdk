// radar_scenario.cpp — Ecos de carta y ruido de receptor/mar/lluvia generados fuera del SDK.
// Consume consultas públicas de geometría ENC y entrega paquetes RadarEcho en WGS84.
#include "radar_scenario.h"
#include <algorithm>
#include <cmath>
#include <unordered_set>
namespace enc_examples {
namespace {
constexpr double pi = 3.14159265358979323846;
double random(std::uint32_t h) {
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    h *= 0x846ca68bu;
    h ^= h >> 16;
    return (h + .5) / 4294967296.;
}
RadarLocalPoint local(enc::GeoPoint origin, enc::GeoPoint p) {
    return {std::remainder(p.lon - origin.lon, 360.) * 60 *
                std::max(.01, std::cos(origin.lat * pi / 180)),
            (p.lat - origin.lat) * 60};
}
enc::GeoPoint geographic(enc::GeoPoint origin, RadarLocalPoint p) {
    return {std::remainder(
                origin.lon + p.east / (60 * std::max(.01, std::cos(origin.lat * pi / 180))), 360.),
            origin.lat + p.north / 60};
}
double phosphor(RadarLocalPoint p, double seconds, double rpm) {
    const double sweep = std::fmod(seconds * rpm * 2 * pi / 60, 2 * pi),
                 angle = std::fmod(sweep - std::atan2(p.east, p.north) + 4 * pi, 2 * pi);
    return .12 + .88 * std::exp(-angle / (2 * pi) * 60 / rpm / 1.8);
}
} // namespace
double radarNoiseReturn(RadarLocalPoint p, std::uint32_t seed, double level, double seconds,
                        double rpm) {
    if (level <= 0 || rpm <= 0 || !std::isfinite(seconds) || seconds < 0)
        return 0;
    const double omega = rpm * 2 * pi / 60, period = 60 / rpm,
                 sweep = std::fmod(seconds * omega, 2 * pi),
                 ageAngle = std::fmod(sweep - std::atan2(p.east, p.north) + 4 * pi, 2 * pi),
                 age = ageAngle / omega, last = seconds - age;
    if (last < -1e-8)
        return 0;
    const auto cycle =
        static_cast<std::uint32_t>(std::fmod(std::floor(std::max(0., last) / period), 4294967296.));
    const double energy = -std::log(std::max(.0001, random(seed ^ (cycle * 0x9e3779b9u))));
    return std::clamp(level * energy * .55 * std::exp(-age / 1.2), 0., 1.);
}
enc::Status RadarScenario::configureNoise(RadarNoise s) {
    for (double value : {s.receiver, s.sea, s.rain})
        if (!std::isfinite(value) || value < 0 || value > 1)
            return {enc::ErrorCode::InvalidArgument, "Ruido y clutter requieren valores 0..1.", {}};
    noise = s;
    return {};
}
void RadarScenario::clear() {
    segments_.clear();
    marks_.clear();
    coast_.clear();
    revision_ = 0;
    cacheRange_ = 0;
}
void RadarScenario::readCharts(enc::Viewer& viewer, enc::FeatureId revision) {
    segments_.clear();
    marks_.clear();
    coast_.clear();
    revision_ = revision;
    cacheRange_ = 0;
    const bool coast = !viewer.queryFeatures({}, "COALNE", 1).empty();
    for (const auto& cls :
         std::vector<std::string>{coast ? "COALNE" : "LNDARE", "SLCONS", "BRIDGE", "BUISGL"}) {
        for (const auto& feature : viewer.queryFeatures({}, cls, 10000)) {
            const auto geometry = viewer.featureGeometry(feature.id);
            if (!geometry)
                continue;
            const auto trace = [&](const std::vector<enc::GeoPoint>& points) {
                for (std::size_t i = 1; i < points.size(); ++i)
                    segments_.push_back({points[i - 1], points[i]});
            };
            for (const auto& line : geometry->lines)
                trace(line);
            for (const auto& polygon : geometry->polygons)
                for (const auto& ring : polygon)
                    trace(ring);
        }
    }
    for (const auto& cls : {"BOYLAT", "BOYCAR", "BOYSAW", "BOYISD", "BCNLAT", "BCNCAR"})
        for (const auto& f : viewer.queryFeatures({}, cls, 10000))
            if (f.position)
                marks_.push_back(*f.position);
}
void RadarScenario::rebuild(enc::GeoPoint origin, double range) {
    cacheOrigin_ = origin;
    cacheRange_ = range;
    coast_.clear();
    std::unordered_set<std::uint64_t> bins;
    const double radius = range * 1.3;
    const auto add = [&](RadarLocalPoint p, float intensity) {
        if (std::hypot(p.east, p.north) > radius || coast_.size() >= 27000)
            return;
        const auto x = static_cast<std::uint32_t>(std::floor((p.east / range + 2) * 300)),
                   y = static_cast<std::uint32_t>(std::floor((p.north / range + 2) * 300));
        if (bins.insert((std::uint64_t(x) << 32) | y).second)
            coast_.push_back({geographic(origin, p), intensity});
    };
    for (const auto& segment : segments_) {
        const auto a = local(origin, segment.a), b = local(origin, segment.b);
        const double dx = b.east - a.east, dy = b.north - a.north, len = dx * dx + dy * dy;
        if (len < 1e-18) {
            add(a, .8f);
            continue;
        }
        const double lin = 2 * (a.east * dx + a.north * dy),
                     c = a.east * a.east + a.north * a.north - radius * radius,
                     disc = lin * lin - 4 * len * c;
        if (disc < 0)
            continue;
        const double lo = std::max(0., (-lin - std::sqrt(disc)) / (2 * len)),
                     hi = std::min(1., (-lin + std::sqrt(disc)) / (2 * len));
        if (lo > hi)
            continue;
        const int samples =
            std::clamp(int(std::ceil(std::sqrt(len) * (hi - lo) / (range / 260))), 1, 1024);
        for (int i = 0; i <= samples; ++i) {
            const double t = lo + (hi - lo) * i / samples;
            add({a.east + t * dx, a.north + t * dy}, .8f);
        }
    }
    for (const auto& p : marks_)
        add(local(origin, p), .95f);
}
enc::Status RadarScenario::update(enc::Viewer& viewer) {
    const auto r = viewer.radarInfo();
    if (!r.settings.visible || r.settings.paused || !r.available || !r.antennaPosition)
        return {};
    const auto first = viewer.queryFeatures({}, "", 1);
    const auto revision = first.empty() ? enc::FeatureId(0) : first.front().id;
    if (revision != revision_)
        readCharts(viewer, revision);
    const auto origin = *r.antennaPosition;
    const auto delta = local(origin, cacheOrigin_);
    if (cacheRange_ != r.settings.rangeNm ||
        std::hypot(delta.east, delta.north) > r.settings.rangeNm * .2)
        rebuild(origin, r.settings.rangeNm);
    std::vector<enc::RadarEcho> echoes;
    echoes.reserve(coast_.size() + 11200);
    for (const auto& echo : coast_) {
        const auto p = local(origin, echo.position);
        if (std::hypot(p.east, p.north) > r.settings.rangeNm)
            continue;
        echoes.push_back(
            {echo.position, float(echo.intensity * phosphor(p, r.seconds, r.settings.rpm))});
    }
    for (int kind = 0; kind < 3; ++kind) {
        const double level = kind == 0 ? noise.receiver : kind == 1 ? noise.sea : noise.rain;
        if (level <= 0)
            continue;
        const int count = kind == 0 ? 6000 : 2600;
        for (int i = 0; i < count; ++i) {
            const std::uint32_t seed = 1 + i * 7 + kind * 100003;
            const double angle = random(seed) * 2 * pi, u = random(seed + 1),
                         radius = r.settings.rangeNm * (kind == 1 ? u * u * .45 : std::sqrt(u));
            RadarLocalPoint p{radius * std::sin(angle), radius * std::cos(angle)};
            if (kind == 2) {
                const double patch = i % 2 ? 1.1 : 4.0;
                p = {r.settings.rangeNm *
                         (.55 * std::sin(patch) + (random(seed + 2) - random(seed + 3)) * .35),
                     r.settings.rangeNm *
                         (.55 * std::cos(patch) + (random(seed + 4) - random(seed + 5)) * .28)};
            }
            const double intensity = radarNoiseReturn(p, seed, level, r.seconds, r.settings.rpm);
            if (intensity < .015 || std::hypot(p.east, p.north) > r.settings.rangeNm)
                continue;
            echoes.push_back({geographic(origin, p), float(intensity)});
        }
    }
    // En el escenario de demostración, los buques también son reflectores.
    for (const auto& contact : viewer.contacts()) {
        if (echoes.size() >= 40000)
            break;
        const auto p = local(origin, contact.report.position);
        if (std::hypot(p.east, p.north) <= r.settings.rangeNm &&
            contact.state != enc::ContactState::Lost)
            echoes.push_back(
                {contact.report.position, float(.95 * phosphor(p, r.seconds, r.settings.rpm))});
    }
    return viewer.setRadarEchoes(echoes);
}
} // namespace enc_examples
