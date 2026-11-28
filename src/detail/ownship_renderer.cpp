// ownship_renderer.cpp — Silueta propia, CCRP, sensores y predicción sobre la carta.
// Usa la misma proyección que las ENC; sus dimensiones reales nunca se escalan como iconos.
#include "app_state.h"
#include "camera.h"
#include "opengl.h"
#include "ownship_state.h"
#include "text_renderer.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace enc::detail {
namespace {
void vertex(const SceneState& s, GeoPoint p) {
    const auto q = toScreen(s, {p.lon, p.lat});
    glVertex2d(q.x, q.y);
}
void segment(Point a, Point b) {
    glBegin(GL_LINES);
    glVertex2d(a.x, a.y);
    glVertex2d(b.x, b.y);
    glEnd();
}
void cross(Point p, double radius) {
    segment({p.x - radius, p.y - radius}, {p.x + radius, p.y + radius});
    segment({p.x - radius, p.y + radius}, {p.x + radius, p.y - radius});
}
void ring(Point p, double radius) {
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 48; ++i) {
        const double a = i * 2 * kPi / 48;
        glVertex2d(p.x + radius * std::sin(a), p.y + radius * std::cos(a));
    }
    glEnd();
}
void hull(const SceneState& s, const OwnShip& own, const OwnShipGeometry& g) {
    if (!own.heading)
        return;
    glBegin(GL_LINE_LOOP);
    for (auto v : std::array<VesselPoint, 5>{{{0, -g.beam / 2},
                                              {g.length * .85, -g.beam / 2},
                                              {g.length, 0},
                                              {g.length * .85, g.beam / 2},
                                              {0, g.beam / 2}}}) {
        const auto p = vesselPointPosition(own, g.ccrp, v);
        if (p)
            vertex(s, p.value);
    }
    glEnd();
}
Point direction(const SceneState& s, const OwnShip& own, double bearing) {
    const auto p = toScreen(s, {own.position.lon, own.position.lat});
    const auto d = destination(own.position, bearing, .1);
    const auto q = toScreen(s, {d.lon, d.lat});
    const double n = std::hypot(q.x - p.x, q.y - p.y);
    return n > 1e-9 ? Point{(q.x - p.x) / n, (q.y - p.y) / n} : Point{0, -1};
}
void dashed(bool enabled) {
    if (enabled) {
        glEnable(GL_LINE_STIPPLE);
        glLineStipple(1, 0x3333);
    } else
        glDisable(GL_LINE_STIPPLE);
}
} // namespace
void drawOwnShip(SceneState& s) {
    const auto& own = s.contacts.ownShip;
    if (!own)
        return;
    const auto& settings = s.ownShip.settings;
    const auto p = toScreen(s, {own->position.lon, own->position.lat});
    glPushAttrib(GL_ENABLE_BIT | GL_LINE_BIT | GL_CURRENT_BIT | GL_COLOR_BUFFER_BIT);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LINE_STIPPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    const float ink = s.nightMode ? .96f : .05f;
    glColor4f(ink, ink, ink, 1);
    glLineWidth(2);
    const bool outline =
        settings.geometry && own->heading &&
        (settings.symbol == OwnShipSymbol::TrueScale ||
         (settings.symbol == OwnShipSymbol::Automatic &&
          settings.geometry->length / metresPerPixel(s) * s.presentation.millimetresPerPixel >=
              settings.outlineThresholdMm));
    if (outline)
        hull(s, *own, *settings.geometry);
    else {
        ring(p, 5);
        ring(p, 9);
    }
    // El CCRP siempre identifica el origen de las mediciones, incluso con silueta.
    if (outline) {
        segment({p.x - 4, p.y}, {p.x + 4, p.y});
        segment({p.x, p.y - 4}, {p.x, p.y + 4});
    }
    if (own->heading) {
        const auto u = direction(s, *own, *own->heading);
        glLineWidth(1);
        if (settings.showHeading)
            segment(p, {p.x + u.x * 95, p.y + u.y * 95});
        if (settings.showBeam)
            segment({p.x - u.y * 18, p.y + u.x * 18}, {p.x + u.y * 18, p.y - u.x * 18});
    }
    for (const auto& m : settings.sensors) {
        if (!settings.geometry)
            break;
        const bool activeRadar = s.radar.followOwnShip && s.radar.antennaId == m.id;
        if (!settings.showSensors && !(outline && activeRadar))
            continue;
        const auto pos = vesselPointPosition(*own, settings.geometry->ccrp, m.location);
        if (!pos)
            continue;
        const auto q = toScreen(s, {pos.value.lon, pos.value.lat});
        if (m.kind == SensorKind::Radar)
            cross(q, 4);
        else
            ring(q, 3);
        if (settings.showSensors)
            drawLabelText(s, q.x + 6, q.y - 8, m.id, s.nightMode ? 0xF0F0F0 : 0x101010, .7);
    }
    const double horizon = settings.vectorMinutes * 60;
    if (settings.showVector && own->courseOverGround && own->speedOverGround && horizon > 0) {
        glLineWidth(2);
        dashed(true);
        const auto end = destination(own->position, *own->courseOverGround,
                                     *own->speedOverGround * horizon / 3600);
        glBegin(GL_LINES);
        vertex(s, own->position);
        vertex(s, end);
        glEnd();
        dashed(false);
        const auto u = direction(s, *own, *own->courseOverGround);
        for (double t = settings.timeMarkMinutes * 60; t <= horizon + .001;
             t += settings.timeMarkMinutes * 60) {
            const auto d = destination(own->position, *own->courseOverGround,
                                       *own->speedOverGround * t / 3600);
            const auto q = toScreen(s, {d.lon, d.lat});
            // Se suprimen marcas que no se pueden distinguir en esta escala.
            if (*own->speedOverGround * settings.timeMarkMinutes / 60 * 1852 / metresPerPixel(s) <
                8)
                break;
            segment({q.x - u.y * 4, q.y + u.x * 4}, {q.x + u.y * 4, q.y - u.x * 4});
        }
        const auto q = toScreen(s, {end.lon, end.lat});
        for (int i = 0; i < 2; ++i) {
            Point a{q.x - u.x * i * 5, q.y - u.y * i * 5};
            segment(a, {a.x - u.x * 7 - u.y * 4, a.y - u.y * 7 + u.x * 4});
            segment(a, {a.x - u.x * 7 + u.y * 4, a.y - u.y * 7 - u.x * 4});
        }
    }
    if (settings.showPredictor && horizon > 0) {
        const auto prediction = predictOwnShip(*own, horizon, 1);
        if (prediction) {
            glColor4f(ink, ink, ink, .8f);
            glLineWidth(1.5f);
            dashed(true);
            glBegin(GL_LINE_STRIP);
            for (const auto& pose : prediction.value)
                vertex(s, pose.ship.position);
            glEnd();
            dashed(false);
        }
    }
    if (settings.showFutureOutlines && settings.geometry && own->heading) {
        glColor4f(ink, ink, ink, .45f);
        glLineWidth(1);
        dashed(true);
        for (double t = settings.timeMarkMinutes * 60; t <= horizon + .001;
             t += settings.timeMarkMinutes * 60) {
            const auto pose = propagateOwnShip(*own, t);
            if (!pose)
                break;
            hull(s, pose.value, *settings.geometry);
            const auto q = toScreen(s, {pose.value.position.lon, pose.value.position.lat});
            char label[32];
            std::snprintf(label, sizeof(label), "+%.1f min", t / 60);
            drawLabelText(s, q.x + 8, q.y, label, s.nightMode ? 0xA0A0A0 : 0x505050, .7);
        }
    }
    glPopAttrib();
}
} // namespace enc::detail
