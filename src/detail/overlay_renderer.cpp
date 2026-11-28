// overlay_renderer.cpp — Composición gráfica de las superposiciones.
// Dibuja primero el TIFF y después el PPI, recortados al mapa y adaptados al modo día o noche.
// Contiene la implementación de esta responsabilidad.

#include "overlay_renderer.h"
#include "camera.h"
#include "opengl.h"
#include "render_primitives.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace enc::detail {

namespace {

// Dibuja el TIFF sobre la carta con su alfa, ubicación y atenuación nocturna.
void drawRaster(SceneState& app, overlays::Raster& image) {
    if (!image.loaded() || !image.visible || image.opacity <= 0)
        return;
    // Una huella sobre ±180° mantiene una rama común; cada copia se recorta antes de dibujar.
    std::array<Point, 4> corners;
    const double anchor = image.placedCorner(0).lon;
    for (int i = 0; i < 4; ++i) {
        const auto point = image.placedCorner(i);
        corners[i] = {anchor + wrapLongitude(point.lon - anchor), point.lat};
    }
    std::vector<std::array<Point, 4>> copies;
    for (int copy = -1; copy <= 1; ++copy) {
        std::array<Point, 4> projected;
        double left = 1e30, right = -1e30, top = 1e30, bottom = -1e30;
        for (int i = 0; i < 4; ++i) {
            projected[i] = toScreenContinuous(app, corners[i], anchor, copy);
            left = std::min(left, projected[i].x);
            right = std::max(right, projected[i].x);
            top = std::min(top, projected[i].y);
            bottom = std::max(bottom, projected[i].y);
        }
        if (right >= -1 && left <= app.width + 1 && bottom >= -1 && top <= app.height + 1)
            copies.push_back(projected);
    }
    if (copies.empty())
        return;
    image.upload(app.gpu);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, image.texture->id);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    // Atenúa la muestra al dibujar: los píxeles fuente permanecen disponibles para el modo diurno.
    const double brightness = app.nightMode ? .35 : 1.0;
    glColor4d(brightness, brightness, brightness, image.opacity);
    constexpr double uv[][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
    glBegin(GL_QUADS);
    for (const auto& projected : copies)
        for (int i = 0; i < 4; ++i) {
            glTexCoord2dv(uv[i]);
            glVertex2d(projected[i].x, projected[i].y);
        }
    glEnd();
    glBindTexture(GL_TEXTURE_2D, 0);
    glDisable(GL_TEXTURE_2D);
    setHex(0xE9A84C, .75f);
    glLineWidth(1);
    for (const auto& projected : copies) {
        glBegin(GL_LINE_LOOP);
        for (auto point : projected)
            glVertex2d(point.x, point.y);
        glEnd();
    }
}

// Usa fósforo verde de día y rojo de noche, conservando la intensidad y el alfa.
void radarColour(const SceneState& app, double r, double g, double b, double alpha) {
    if (app.nightMode)
        glColor4d(g, .06 * g, .035 * g, alpha);
    else
        glColor4d(r, g, b, alpha);
}

// Compone disco, barrido, anillos, ecos persistentes y blancos en coordenadas del radar.
void drawRadar(const SceneState& app) {
    const auto& r = app.radar;
    if (!r.visible || !r.initialized || !r.available || r.opacity <= 0)
        return;
    const auto reference = r.followOwnShip ? r.measurementOrigin : r.origin;
    const GeoPoint center{reference.lon, reference.lat}, antenna{r.origin.lon, r.origin.lat};
    const auto point = [&](GeoPoint p) { return toScreen(app, {p.lon, p.lat}); };
    const auto vertex = [&](GeoPoint p) {
        const auto q = point(p);
        glVertex2d(q.x, q.y);
    };
    const auto radial = [&](GeoPoint p, double a, double distance) {
        return destination(p, a * 180 / kPi, distance);
    };
    const auto visible = [&](overlays::GeoPoint p) {
        const auto local = r.local(p);
        const double n = (p.lat - reference.lat) * 60, e = wrapLongitude(p.lon - reference.lon) *
                                                           60 * std::cos(reference.lat * kPi / 180);
        return std::hypot(e, n) <= r.rangeNm && std::hypot(local.east, local.north) <= r.rangeNm;
    };
    const auto c = point(center), edge = point(destination(center, 0, r.rangeNm));
    if (std::hypot(edge.x - c.x, edge.y - c.y) < 3)
        return;
    radarColour(app, 0, .025, .012, r.opacity * .6);
    glBegin(GL_TRIANGLE_FAN);
    vertex(center);
    for (int i = 0; i <= 180; ++i)
        vertex(radial(center, i * 2 * kPi / 180, r.rangeNm));
    glEnd();
    // Conserva el sector de fósforo detrás de los ecos, trasladado a la antena física.
    const auto offset = r.local(reference);
    if (std::hypot(offset.east, offset.north) < r.rangeNm) {
        const auto rayRange = [&](double angle) {
            const double along = offset.east * std::sin(angle) + offset.north * std::cos(angle);
            return std::min(r.rangeNm,
                            along + std::sqrt(std::max(0., along * along + r.rangeNm * r.rangeNm -
                                                               offset.east * offset.east -
                                                               offset.north * offset.north)));
        };
        glBegin(GL_TRIANGLES);
        for (int i = 0; i < 40; ++i) {
            const double a = r.sweep() - (40 - i) * .012, b = a + .012;
            radarColour(app, .05, .95, .25, r.opacity * .48 * i / 40);
            vertex(antenna);
            vertex(radial(antenna, a, rayRange(a)));
            vertex(radial(antenna, b, rayRange(b)));
        }
        glEnd();
    }
    radarColour(app, .15, .8, .35, r.opacity * .42);
    glLineWidth(1);
    for (int ring = 1; ring <= 4; ++ring) {
        glBegin(GL_LINE_LOOP);
        for (int i = 0; i < 180; ++i)
            vertex(radial(center, i * 2 * kPi / 180, r.rangeNm * ring / 4));
        glEnd();
    }
    glBegin(GL_LINES);
    for (int degree = 0; degree < 360; degree += 10) {
        vertex(destination(center, degree, r.rangeNm * (degree % 30 == 0 ? .94 : .975)));
        vertex(destination(center, degree, r.rangeNm));
    }
    glEnd();
    // Los ecos guardan WGS84: cambiar la antena no desplaza la costa.
    const auto [sx, sy] = framebufferScale(app);
    (void)sy;
    glEnable(GL_POINT_SMOOTH);
    for (int pass = 0; pass < 2; ++pass) {
        glPointSize(static_cast<float>((pass ? 2.4 : 5.5) * sx));
        glBegin(GL_POINTS);
        for (const auto& echo : r.coast) {
            if (!visible(echo.position))
                continue;
            const double brightness = std::clamp(echo.intensity * r.gain, 0., 1.);
            radarColour(app, .08, 1, .22, r.opacity * brightness * (pass ? .9 : .18));
            vertex({echo.position.lon, echo.position.lat});
        }
        glEnd();
    }
    glDisable(GL_POINT_SMOOTH);
    // Aguja de alto contraste, con halo oscuro y ancho corregido para HiDPI.
    for (int pass = 0; pass < 2; ++pass) {
        if (pass == 0)
            glColor4d(0, 0, 0, .55);
        else
            radarColour(app, .45, 1, .55, std::clamp(r.opacity * 2.2, .45, .98));
        glLineWidth(static_cast<float>((pass ? 2.0 : 4.0) * sx));
        glBegin(GL_LINES);
        GeoPoint previous = antenna;
        for (int i = 1; i <= 128; ++i) {
            const auto p = radial(antenna, r.sweep(), r.rangeNm * i / 128);
            if (visible({p.lon, p.lat})) {
                vertex(previous);
                vertex(p);
            }
            previous = p;
        }
        glEnd();
    }
    drawText(edge.x + 5, edge.y - 12, "N", 0x2A9A59);
    for (int ring = 1; ring <= 4; ++ring) {
        const auto q = point(destination(center, 0, r.rangeNm * ring / 4));
        std::ostringstream label;
        label << std::fixed << std::setprecision(2) << r.rangeNm * ring / 4 << " NM";
        drawText(q.x + 6, q.y + 4, label.str(), 0x279456);
    }
    drawText(14, 38, r.followOwnShip ? "RADAR / CCRP" : "RADAR / MANUAL", 0x25874C);
}

} // namespace

// Recorta las superposiciones al mapa y compone primero el TIFF y después el PPI.
void drawOverlays(SceneState& app) {
    const auto [sx, sy] = framebufferScale(app);
    glEnable(GL_SCISSOR_TEST);
    glScissor(app.viewportX, app.viewportY + static_cast<int>(kStatusHeight * sy),
              static_cast<int>(std::max(1, app.width - kSidebarWidth) * sx),
              static_cast<int>(std::max(1, app.height - kToolbarHeight - kStatusHeight) * sy));
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    for (auto& layer : app.rasters)
        drawRaster(app, layer.image);
    drawRadar(app);
    glDisable(GL_BLEND);
    glDisable(GL_SCISSOR_TEST);
}

} // namespace enc::detail
