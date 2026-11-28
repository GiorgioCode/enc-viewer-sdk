// radar_scenario.h — Generador de sensor radar de demostración, exclusivo de aplicaciones ejemplo.
// El SDK recibe únicamente RadarEcho georreferenciados: no conoce ruido, clima ni blancos sintéticos.
#pragma once
#include <cstdint>
#include <enc/enc.h>
namespace enc_examples {
struct RadarNoise {
    double receiver = .28, sea = .35, rain = .10;
};
struct RadarLocalPoint {
    double east = 0, north = 0;
};
// Modelo reproducible del sensor; se renueva por celda al pasar el barrido.
double radarNoiseReturn(RadarLocalPoint p, std::uint32_t seed, double level, double seconds,
                        double rpm);
class RadarScenario {
  public:
    RadarNoise noise;
    enc::Status configureNoise(RadarNoise settings);
    enc::Status update(enc::Viewer& viewer);
    void clear();

  private:
    struct Segment {
        enc::GeoPoint a, b;
    };
    std::vector<Segment> segments_;
    std::vector<enc::RadarEcho> coast_;
    std::vector<enc::GeoPoint> marks_;
    enc::GeoPoint cacheOrigin_;
    enc::FeatureId revision_ = 0;
    double cacheRange_ = 0;
    void readCharts(enc::Viewer& viewer, enc::FeatureId revision);
    void rebuild(enc::GeoPoint origin, double range);
};
} // namespace enc_examples
