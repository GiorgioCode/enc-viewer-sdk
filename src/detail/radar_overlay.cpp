// radar_overlay.cpp — Estado de presentación radar PPI, independiente de OpenGL.
// Gestiona alcance, reloj, persistencia, retornos y blancos en coordenadas relativas al origen.
// Contiene la implementación de esta responsabilidad.

#include "radar_overlay.h"

namespace enc::detail::overlays {

// Protege la conversión de longitud cerca de los polos.
double Radar::cosine() const {
    return std::max(.01, std::cos(origin.lat * pi / 180));
}

// Expresa una posición geográfica como desplazamiento este/norte en millas náuticas.
LocalPoint Radar::local(GeoPoint p) const {
    return {std::remainder(p.lon - origin.lon, 360.) * 60 * cosine(), (p.lat - origin.lat) * 60};
}

// Convierte un eco local a WGS84 para que siga la cámara de la carta.
GeoPoint Radar::geographic(LocalPoint p) const {
    return {std::remainder(origin.lon + p.east / (60 * cosine()), 360.), origin.lat + p.north / 60};
}

// Obtiene el ángulo del barrido a partir del tiempo de presentación y las revoluciones por minuto.
double Radar::sweep() const {
    return std::fmod(seconds * rpm * 2 * pi / 60, 2 * pi);
}

// Avanza sólo cuando el radar está visible y en marcha, consumiendo todo el intervalo.
void Radar::advance(double dt) {
    if (visible && !paused && dt > 0)
        seconds += dt;
}

// Recorre los alcances normalizados sin salir de los extremos disponibles.
void Radar::changeRange(int direction) {
    auto it = std::min_element(radarRanges.begin(), radarRanges.end(), [&](double a, double b) {
        return std::abs(a - rangeNm) < std::abs(b - rangeNm);
    });
    const auto index = std::clamp(static_cast<int>(it - radarRanges.begin()) + direction, 0,
                                  static_cast<int>(radarRanges.size()) - 1);
    rangeNm = radarRanges[static_cast<std::size_t>(index)];
}

// Atenúa el fósforo según el tiempo transcurrido desde el último paso del barrido.
double Radar::persistence(LocalPoint p) const {
    const double bearing = std::atan2(p.east, p.north);
    // Convierte el retraso angular del barrido en edad del eco, con vuelta modular completa.
    const double ageAngle = std::fmod(sweep() - bearing + 4 * pi, 2 * pi);
    const double revolution = 60 / rpm;
    return .12 + .88 * std::exp(-ageAngle / (2 * pi) * revolution / 1.8);
}

// Descarta los ecos y sus celdas ocupadas antes de reconstruir una escena.
void Radar::clearScene() {
    coast.clear();
    echoBins.clear();
}

// Deduplica retornos próximos y limita el número de muestras a dibujar.
void Radar::addEcho(LocalPoint p, float intensity) {
    if (coast.size() < 40000)
        coast.push_back({p, intensity, geographic(p)});
}
} // namespace enc::detail::overlays
