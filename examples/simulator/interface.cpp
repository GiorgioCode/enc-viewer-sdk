// interface.cpp — Paneles gráficos de gobierno, instalación, presentación y radar.
// Todos los mandos se operan con mouse; la entrada de texto es opcional.
#include "imgui.h"
#include "simulator.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace sim {
namespace {
bool number(const char* label, double& value, double step, double low, double high) {
    const double old = value;
    const bool changed = ImGui::InputDouble(label, &value, step, step * 10, "%.2f");
    if (!std::isfinite(value))
        value = old;
    value = std::clamp(value, low, high);
    return changed && value != old;
}
bool slider(const char* label, double& value, double low, double high,
            const char* format = "%.1f") {
    return ImGui::SliderScalar(label, ImGuiDataType_Double, &value, &low, &high, format);
}
void label(const char* text) {
    ImGui::Spacing();
    ImGui::TextColored(ImVec4(.38f, .8f, .75f, 1), "%s", text);
    ImGui::Separator();
}
// Mando cinemático: la rosa fija HDG; la palanca ordena SOG.
bool helm(App& app, double& heading, double& speed, double& rot) {
    bool changed = false;
    ImGui::BeginGroup();
    ImGui::TextDisabled("PROA (arrastra)");
    const auto top = ImGui::GetCursorScreenPos();
    constexpr float size = 164;
    ImGui::InvisibleButton("Rosa de gobierno", ImVec2(size, size));
    app.rememberControl("helm");
    const ImVec2 center(top.x + size / 2, top.y + size / 2);
    if (ImGui::IsItemActive()) {
        const auto mouse = ImGui::GetIO().MousePos;
        const double dx = mouse.x - center.x, dy = center.y - mouse.y;
        if (std::hypot(dx, dy) > 12) {
            heading = std::fmod(std::atan2(dx, dy) * 180 / 3.141592653589793 + 360, 360.);
            rot = 0;
            changed = true;
        }
    }
    auto* draw = ImGui::GetWindowDrawList();
    draw->AddCircleFilled(center, 79, IM_COL32(14, 30, 42, 255), 64);
    draw->AddCircle(center, 76, IM_COL32(66, 111, 131, 255), 64, 1.5f);
    for (int deg = 0; deg < 360; deg += 15) {
        const double a = deg * 3.141592653589793 / 180;
        const float inner = deg % 45 ? 67 : 62;
        draw->AddLine(ImVec2(center.x + inner * std::sin(a), center.y - inner * std::cos(a)),
                      ImVec2(center.x + 73 * std::sin(a), center.y - 73 * std::cos(a)),
                      IM_COL32(104, 143, 161, 255));
    }
    const char* directions[] = {"N", "E", "S", "W"};
    for (int i = 0; i < 4; ++i) {
        const double a = i * 3.141592653589793 / 2;
        draw->AddText(ImVec2(center.x + 52 * std::sin(a) - 4, center.y - 52 * std::cos(a) - 7),
                      IM_COL32(198, 218, 229, 255), directions[i]);
    }
    const double a = heading * 3.141592653589793 / 180;
    const ImVec2 tip(center.x + 43 * std::sin(a), center.y - 43 * std::cos(a));
    draw->AddLine(center, tip, IM_COL32(80, 230, 190, 255), 3);
    draw->AddTriangleFilled(tip,
                            ImVec2(tip.x - 12 * std::sin(a) - 5 * std::cos(a),
                                   tip.y + 12 * std::cos(a) - 5 * std::sin(a)),
                            ImVec2(tip.x - 12 * std::sin(a) + 5 * std::cos(a),
                                   tip.y + 12 * std::cos(a) + 5 * std::sin(a)),
                            IM_COL32(80, 230, 190, 255));
    draw->AddCircleFilled(center, 5, IM_COL32(80, 230, 190, 255));
    ImGui::Text("Proa %05.1f grados", heading);
    ImGui::EndGroup();
    ImGui::SameLine(205);
    ImGui::BeginGroup();
    ImGui::TextDisabled("VELOCIDAD / kn");
    const double low = 0, high = 40;
    if (ImGui::VSliderScalar("##Avante", ImVec2(92, 164), ImGuiDataType_Double, &speed, &low, &high,
                             "%.1f kn")) {
        speed = std::round(speed * 10) / 10;
        changed = true;
    }
    app.rememberControl("throttle");
    ImGui::Text("%.2f m/s", speed * 1852 / 3600);
    ImGui::EndGroup();
    ImGui::Spacing();
    if (app.button("-5 grados", "headingPort")) {
        heading = std::fmod(heading + 355, 360.);
        rot = 0;
        changed = true;
    }
    ImGui::SameLine();
    if (app.button("+5 grados", "headingStarboard")) {
        heading = std::fmod(heading + 5, 360.);
        rot = 0;
        changed = true;
    }
    ImGui::SameLine();
    if (app.button("DETENER", "stop")) {
        speed = rot = 0;
        changed = true;
    }
    ImGui::Spacing();
    ImGui::TextDisabled("ORDEN DE GIRO");
    const auto command = [&](const char* text, const char* id, double value, bool active) {
        if (active)
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(.12f, .43f, .38f, 1));
        const bool clicked = app.button(text, id);
        if (active)
            ImGui::PopStyleColor();
        if (clicked) {
            rot = value;
            changed = true;
        }
    };
    command("Babor", "port", -20, rot < 0);
    ImGui::SameLine();
    command("Mantener proa", "straight", 0, rot == 0);
    ImGui::SameLine();
    command("Estribor", "starboard", 20, rot > 0);
    changed |= slider("Giro / grados-min", rot, -60, 60);
    ImGui::Text("%s | %.1f grados/min",
                rot < 0   ? "BABOR"
                : rot > 0 ? "ESTRIBOR"
                          : "PROA CONSTANTE",
                std::abs(rot));
    ImGui::TextWrapped("La rosa fija la proa y cancela el giro. Babor / Estribor mantienen el giro "
                       "hasta ordenar Mantener proa.");
    return changed;
}

void schematic(App& a) {
    if (!a.ship.geometry)
        return;
    const auto& g = *a.ship.geometry;
    const ImVec2 pos = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x, h = 190;
    ImGui::InvisibleButton("Esquema del casco", ImVec2(w, h));
    auto* draw = ImGui::GetWindowDrawList();
    draw->PushClipRect(pos, ImVec2(pos.x + w, pos.y + h), true);
    draw->AddRectFilled(pos, ImVec2(pos.x + w, pos.y + h), IM_COL32(15, 29, 40, 255), 8);
    const float scale = static_cast<float>(std::min(140 / g.length, 90 / g.beam));
    const float cx = pos.x + w * .5f, bottom = pos.y + h - 25;
    const auto point = [&](enc::VesselPoint p) {
        return ImVec2(cx + static_cast<float>(p.starboard) * scale,
                      bottom - static_cast<float>(p.forward) * scale);
    };
    const ImVec2 hull[] = {point({0, -g.beam / 2}), point({g.length * .85, -g.beam / 2}),
                           point({g.length, 0}), point({g.length * .85, g.beam / 2}),
                           point({0, g.beam / 2})};
    draw->AddPolyline(hull, 5, IM_COL32(194, 212, 222, 255), ImDrawFlags_Closed, 1.5f);
    const auto c = point(g.ccrp);
    draw->AddCircle(c, 5, IM_COL32(255, 202, 102, 255));
    draw->AddText(ImVec2(c.x + 9, c.y - 6), IM_COL32(255, 202, 102, 255), "CCRP");
    for (std::size_t i = 0; i < a.ship.sensors.size(); ++i) {
        const auto& sensor = a.ship.sensors[i];
        const auto p = point(sensor.location);
        const ImU32 color = sensor.kind == enc::SensorKind::Radar ? IM_COL32(83, 224, 162, 255)
                                                                  : IM_COL32(97, 181, 255, 255);
        draw->AddCircleFilled(p, 3, color);
        // Las etiquetas se reparten por los laterales para no ocultar los puntos próximos.
        const float tx = i % 2 ? pos.x + 12 : pos.x + w - 90,
                    ty = pos.y + 25 + static_cast<float>(i / 2) * 34;
        draw->AddLine(p, ImVec2(tx + 30, ty + 7), color);
        draw->AddText(ImVec2(tx, ty), color, sensor.id.c_str());
    }
    draw->AddText(ImVec2(pos.x + 10, pos.y + 8), IM_COL32(162, 183, 197, 255), "PROA");
    draw->AddText(ImVec2(pos.x + 10, pos.y + h - 22), IM_COL32(162, 183, 197, 255), "POPA / 0 m");
    draw->PopClipRect();
}
} // namespace
void App::rememberControl(const char* id) {
    const auto p = ImGui::GetItemRectMin(), q = ImGui::GetItemRectMax();
    controls[id] = {p.x, p.y, q.x - p.x, q.y - p.y};
}
bool App::button(const char* text, const char* id) {
    const bool clicked = ImGui::Button(text);
    rememberControl(id ? id : text);
    return clicked;
}
bool App::checkbox(const char* text, bool& value, const char* id) {
    const bool changed = ImGui::Checkbox(text, &value);
    rememberControl(id ? id : text);
    return changed;
}
void App::drawInterface() {
    controls.clear();
    const ImGuiWindowFlags fixed = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                                   ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoBringToFrontOnFocus;
    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(width), toolbarHeight));
    ImGui::Begin("Gobierno", nullptr, fixed);
    ImGui::TextColored(ImVec4(.38f, .8f, .75f, 1), "ENC / SIMULADOR");
    ImGui::SameLine(175);
    ImGui::PushStyleColor(ImGuiCol_Button,
                          running ? ImVec4(.55f, .29f, .12f, 1) : ImVec4(.1f, .43f, .32f, 1));
    if (button(running ? "Pausar marcha" : "Navegar", "run"))
        running = !running;
    ImGui::PopStyleColor();
    ImGui::SameLine();
    if (button("+1 s", "step1"))
        step(1);
    ImGui::SameLine();
    if (button("+10 s", "step10"))
        step(10);
    ImGui::SameLine();
    if (button("Reiniciar", "reset"))
        reset();
    ImGui::SameLine();
    ImGui::SetNextItemWidth(80);
    int rate = timeScale == 1 ? 0 : timeScale == 2 ? 1 : timeScale == 5 ? 2 : 3;
    if (ImGui::Combo("##Reloj", &rate, "1x\0002x\0005x\00010x\000"))
        timeScale = rate == 0 ? 1 : rate == 1 ? 2 : rate == 2 ? 5 : 10;
    ImGui::SameLine();
    ImGui::Text("T + %07.1f s  |  %s", time, running ? "EN MARCHA" : "PAUSA");
    const auto choice = [&](const char* text, const char* id, bool active) {
        if (active)
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(.12f, .43f, .38f, 1));
        const bool clicked = button(text, id);
        if (active)
            ImGui::PopStyleColor();
        return clicked;
    };
    if (choice("Norte arriba", "north", navigation.orientation == enc::ChartOrientation::NorthUp)) {
        navigation.orientation = enc::ChartOrientation::NorthUp;
        applyNavigation();
    }
    ImGui::SameLine();
    if (choice("Proa arriba", "head", navigation.orientation == enc::ChartOrientation::HeadUp)) {
        navigation.orientation = enc::ChartOrientation::HeadUp;
        applyNavigation();
    }
    ImGui::SameLine();
    if (choice("Libre", "free", navigation.motion == enc::ChartMotion::Free)) {
        navigation.motion = enc::ChartMotion::Free;
        applyNavigation();
    }
    ImGui::SameLine();
    if (choice("Seguir", "follow", navigation.motion == enc::ChartMotion::Follow)) {
        navigation.motion = enc::ChartMotion::Follow;
        applyNavigation();
    }
    ImGui::SameLine();
    if (choice("Mov. verdadero", "true", navigation.motion == enc::ChartMotion::TrueMotion)) {
        navigation.motion = enc::ChartMotion::TrueMotion;
        applyNavigation();
    }
    ImGui::SameLine();
    if (button("Centrar / retomar", "center"))
        recenter();
    ImGui::SameLine();
    if (button("-", "zoomOut"))
        report(viewer.zoomAt({mapWidth() * .5, mapHeight() * .5}, 1 / 1.4));
    ImGui::SameLine();
    if (button("+", "zoomIn"))
        report(viewer.zoomAt({mapWidth() * .5, mapHeight() * .5}, 1.4));
    ImGui::SameLine();
    if (button(viewer.theme() == enc::Theme::Day ? "Noche" : "Dia", "theme"))
        viewer.setTheme(viewer.theme() == enc::Theme::Day ? enc::Theme::Night : enc::Theme::Day);
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(static_cast<float>(mapWidth()), toolbarHeight));
    ImGui::SetNextWindowSize(ImVec2(panelWidth, static_cast<float>(mapHeight())));
    ImGui::Begin("Instrumentos", nullptr, fixed & ~ImGuiWindowFlags_NoScrollbar);
    ImGui::PushItemWidth(220);
    ImGui::Text("HDG %05.1f  COG %05.1f  SOG %.1f kn", truth.heading.value_or(0),
                truth.courseOverGround.value_or(0), truth.speedOverGround.value_or(0));
    const auto info = viewer.ownShipInfo();
    ImGui::TextDisabled("CCRP %.6f / %.6f", truth.position.lat, truth.position.lon);
    ImGui::Text("Recorrido %.1f m | %.2f m/s", travelledMetres,
                truth.speedOverGround.value_or(0) * 1852 / 3600);
    if (ImGui::BeginTabBar("Paneles")) {
        if (ImGui::BeginTabItem("Buque")) {
            rememberControl("tabShip");
            label("GOBIERNO CINEMATICO");
            double heading = truth.heading.value_or(0), speed = truth.speedOverGround.value_or(0),
                   rot = truth.rateOfTurn.value_or(0);
            bool changed = helm(*this, heading, speed, rot);
            if (ImGui::CollapsingHeader("Ajustes numericos de gobierno")) {
                changed |= number("Proa HDG", heading, 1, 0, 359.99);
                changed |= number("Velocidad / kn", speed, .5, 0, 200);
                changed |= number("Tasa de giro", rot, 1, -720, 720);
                changed |= slider("COG - HDG", drift, -45, 45);
            }
            if (changed) {
                truth.heading = heading;
                truth.speedOverGround = speed;
                truth.rateOfTurn = rot;
                emit();
            }
            if (ImGui::CollapsingHeader("Casco y presentacion")) {
                label("CASCO Y PRESENTACION");
                if (ImGui::Combo("Perfil", &preset, "20 x 5 m\000150 x 24 m\000300 x 48 m\000"))
                    profile(preset);
                if (ship.geometry) {
                    bool geometry = number("Eslora / m", ship.geometry->length, 1, 1, 1000);
                    geometry |= number("Manga / m", ship.geometry->beam, .5, 1, 200);
                    if (geometry) {
                        ship.geometry->ccrp.forward =
                            std::min(ship.geometry->ccrp.forward, ship.geometry->length);
                        ship.geometry->ccrp.starboard =
                            std::clamp(ship.geometry->ccrp.starboard, -ship.geometry->beam / 2,
                                       ship.geometry->beam / 2);
                        applyShip();
                    }
                }
                int symbol = static_cast<int>(ship.symbol);
                if (ImGui::Combo("Simbolo", &symbol,
                                 "Automatico\000Doble circulo\000Silueta real\000")) {
                    ship.symbol = static_cast<enc::OwnShipSymbol>(symbol);
                    applyShip();
                }
                if (number("Umbral / mm", ship.outlineThresholdMm, .5, .5, 30))
                    applyShip();
                if (checkbox("Linea de proa", ship.showHeading))
                    applyShip();
                if (checkbox("Linea de manga", ship.showBeam))
                    applyShip();
                schematic(*this);
            }
            ImGui::EndTabItem();
        } else
            rememberControl("tabShip");
        if (ImGui::BeginTabItem("Sensores")) {
            rememberControl("tabSensors");
            label("FUENTES Y REFERENCIAS");
            ImGui::TextWrapped("Metros desde popa hacia proa. Transversal: + estribor, - babor. "
                               "AIS usa su antena GNSS.");
            const char* sources[] = {"GPS1", "GPS2", "AIS"};
            int selected = source == "GPS1" ? 0 : source == "GPS2" ? 1 : 2;
            if (ImGui::Combo("Posicion", &selected, sources, 3)) {
                source = sources[selected];
                emit();
            }
            if (button("Usar GPS1", "gps")) {
                source = "GPS1";
                emit();
            }
            ImGui::SameLine();
            if (button("Usar GPS2", "gps2")) {
                source = "GPS2";
                emit();
            }
            ImGui::SameLine();
            if (button("Usar AIS", "ais")) {
                source = "AIS";
                emit();
            }
            bool edited = false;
            if (ship.geometry) {
                edited |= number("CCRP desde popa", ship.geometry->ccrp.forward, 1, 0,
                                 ship.geometry->length);
                edited |= number("CCRP estribor", ship.geometry->ccrp.starboard, .5,
                                 -ship.geometry->beam / 2, ship.geometry->beam / 2);
            }
            for (auto& mount : ship.sensors) {
                ImGui::PushID(mount.id.c_str());
                ImGui::TextColored(ImVec4(.38f, .8f, .75f, 1), "%s", mount.id.c_str());
                edited |= number("Desde popa", mount.location.forward, 1, -2000, 2000);
                edited |= number("Estribor", mount.location.starboard, .5, -2000, 2000);
                ImGui::PopID();
            }
            if (edited)
                applyShip();
            if (checkbox("Marcar sensores en carta", ship.showSensors, "sensors"))
                applyShip();
            schematic(*this);
            if (info.report)
                ImGui::TextWrapped("Posicion cruda (%s): %.6f, %.6f", source.c_str(),
                                   info.report->navigation.position.lat,
                                   info.report->navigation.position.lon);
            if (!info.indication.empty())
                ImGui::TextWrapped("%s", info.indication.c_str());
            ImGui::EndTabItem();
        } else
            rememberControl("tabSensors");
        if (ImGui::BeginTabItem("Vista")) {
            rememberControl("tabDisplay");
            label("PREDICCION SOBRE EL FONDO");
            bool edited = checkbox("Vector COG / SOG", ship.showVector, "vector");
            edited |= checkbox("Trayectoria predictiva", ship.showPredictor, "predictor");
            edited |= checkbox("Siluetas futuras", ship.showFutureOutlines, "future");
            edited |= number("Horizonte / min", ship.vectorMinutes, 1, 0, 60);
            edited |= number("Marcas / min", ship.timeMarkMinutes, .5, .1, 60);
            if (edited)
                applyShip();
            ImGui::TextWrapped("Prediccion cinematica: velocidad y ROT constantes. Las siluetas "
                               "usan HDG; el avance usa COG.");
            label("MOVIMIENTO DE LA CARTA");
            if (checkbox("Espacio adelantado", navigation.lookAhead, "ahead"))
                applyNavigation();
            double margin = navigation.resetMargin * 100;
            if (slider("Margen TM / %", margin, 5, 40, "%.0f")) {
                navigation.resetMargin = margin / 100;
                applyNavigation();
            }
            ImGui::TextWrapped("Al arrastrar, el seguimiento se suspende. Centrar / retomar "
                               "recupera el modo seleccionado.");
            auto camera = viewer.camera();
            int projection = static_cast<int>(camera.projection);
            if (ImGui::Combo("Proyeccion", &projection, "Local\000Mercator\000")) {
                camera.projection = static_cast<enc::Projection>(projection);
                report(viewer.setCamera(camera));
            }
            double denominator = viewer.scaleInfo().denominator;
            if (number("Escala 1:", denominator, 1000, 100, 10000000))
                setScale(denominator);
            auto presentation = viewer.presentation();
            if (number("Calibracion mm/px", presentation.millimetresPerPixel, .01, .05, 2))
                report(viewer.setPresentation(presentation));
            ImGui::EndTabItem();
        } else
            rememberControl("tabDisplay");
        if (ImGui::BeginTabItem("Radar")) {
            rememberControl("tabRadar");
            auto radar = viewer.radarInfo().settings;
            label("PPI / REFERENCIA CCRP");
            bool edited = checkbox("Radar visible", radar.visible, "radar");
            edited |= checkbox("Pausar barrido", radar.paused, "radarPause");
            int antenna = radarSource == "RADAR1" ? 0 : 1;
            if (ImGui::Combo("Antena activa", &antenna, "RADAR1\000RADAR2\000")) {
                radarSource = antenna ? "RADAR2" : "RADAR1";
                edited = true;
            }
            if (button("Seleccionar RADAR1", "radar1")) {
                radarSource = "RADAR1";
                edited = true;
            }
            if (button("Seleccionar RADAR2", "radar2")) {
                radarSource = "RADAR2";
                edited = true;
            }
            edited |= number("Alcance / NM", radar.rangeNm, .125, .125, 48);
            edited |= slider("Opacidad", radar.opacity, 0, 1, "%.2f");
            edited |= slider("Ganancia", radar.gain, 0, 10, "%.1f");
            edited |= number("Rotacion / RPM", radar.rpm, 1, 1, 120);
            label("RUIDO Y CLUTTER SIMULADOS");
            edited |= slider("Ruido receptor", radarScenario.noise.receiver, 0, 1, "%.2f");
            edited |= slider("Clutter de mar", radarScenario.noise.sea, 0, 1, "%.2f");
            edited |= slider("Clutter de lluvia", radarScenario.noise.rain, 0, 1, "%.2f");
            if (edited) {
                radar.antennaId = radarSource;
                report(viewer.configureRadar(radar));
            }
            if (button("Ruido suave", "noiseSoft")) {
                radarScenario.noise.receiver = .15;
                radarScenario.noise.sea = .15;
                radarScenario.noise.rain = .05;
                report(viewer.configureRadar(radar));
            }
            ImGui::SameLine();
            if (button("Mar agitado", "noiseSea")) {
                radarScenario.noise.receiver = .35;
                radarScenario.noise.sea = .8;
                radarScenario.noise.rain = .2;
                report(viewer.configureRadar(radar));
            }
            const auto radarInfo = viewer.radarInfo();
            ImGui::Text("Barrido %s / %.0f RPM / %03.0f grados",
                        radar.paused ? "PAUSADO" : "ACTIVO", radar.rpm,
                        radarInfo.sweepRadians * 180 / 3.141592653589793);
            ImGui::TextWrapped("El radar gira aunque la navegacion este en pausa.");
            ImGui::TextWrapped("Anillos y mediciones: CCRP. Barrido: antena seleccionada. Los ecos "
                               "conservan su posicion geografica.");
            if (radarInfo.antennaPosition)
                ImGui::Text("Antena %.6f / %.6f", radarInfo.antennaPosition->lat,
                            radarInfo.antennaPosition->lon);
            if (!radarInfo.indication.empty())
                ImGui::TextWrapped("%s", radarInfo.indication.c_str());
            label("TRAFICO DE DEMOSTRACION");
            if (checkbox("Contactos visibles", contactsVisible, "contacts")) {
                auto c = viewer.contactSettings();
                c.visible = contactsVisible;
                report(viewer.configureContacts(c));
            }
            ImGui::EndTabItem();
        } else
            rememberControl("tabRadar");
        if (ImGui::BeginTabItem("Cartas")) {
            rememberControl("tabCharts");
            label("COLECCION ENC");
            ImGui::InputTextMultiline("##Ruta", chartPath, sizeof(chartPath), ImVec2(-1, 70));
            if (button("Abrir cartas", "load"))
                load(chartPath);
            if (button(place ? "Cancelar colocacion" : "Colocar buque en carta", "place"))
                place = !place;
            if (button("Encuadrar cartas", "fit")) {
                navigation.motion = enc::ChartMotion::Free;
                applyNavigation();
                viewer.fitCharts();
            }
            const auto scene = viewer.sceneInfo();
            ImGui::Text("%zu celdas / %zu objetos", scene.cellCount, scene.featureCount);
            auto p = viewer.presentation();
            bool edited = checkbox("Etiquetas", p.showLabels, "labels");
            edited |= checkbox("Sondas", p.showSoundings, "soundings");
            if (edited)
                report(viewer.setPresentation(p));
            ImGui::TextWrapped("Arrastrar desplaza la carta. La rueda acerca o aleja alrededor del "
                               "cursor. Todos los mandos estan en estos paneles.");
            ImGui::EndTabItem();
        } else
            rememberControl("tabCharts");
        ImGui::EndTabBar();
    }
    ImGui::PopItemWidth();
    ImGui::End();

    ImGui::SetNextWindowPos(ImVec2(0, static_cast<float>(height - footerHeight)));
    ImGui::SetNextWindowSize(ImVec2(static_cast<float>(width), footerHeight));
    ImGui::Begin("Estado", nullptr, fixed);
    const auto nav = viewer.navigationInfo();
    ImGui::Text("%s | %s | 1:%.0f | %s",
                nav.effectiveOrientation == enc::ChartOrientation::HeadUp ? "PROA ARRIBA"
                                                                          : "NORTE ARRIBA",
                nav.suspended                                       ? "SEGUIMIENTO SUSPENDIDO"
                : navigation.motion == enc::ChartMotion::TrueMotion ? "MOVIMIENTO VERDADERO"
                : navigation.motion == enc::ChartMotion::Follow     ? "SEGUIMIENTO"
                                                                    : "LIBRE",
                viewer.scaleInfo().denominator, message.c_str());
    ImGui::End();
    const ImVec2 northOrigin(45, toolbarHeight + 105);
    const double a = viewer.camera().rotationDegrees * 3.141592653589793 / 180;
    const ImVec2 tip(northOrigin.x + static_cast<float>(std::sin(a)) * 24,
                     northOrigin.y - static_cast<float>(std::cos(a)) * 24);
    auto* draw = ImGui::GetForegroundDrawList();
    draw->AddCircle(northOrigin, 29, IM_COL32(93, 132, 151, 200), 32, 1);
    draw->AddLine(northOrigin, tip, IM_COL32(20, 53, 66, 255), 2);
    draw->AddText(ImVec2(tip.x - 4, tip.y - 16), IM_COL32(20, 53, 66, 255), "N");
    if (place)
        draw->AddText(ImVec2(100, toolbarHeight + 20), IM_COL32(255, 170, 35, 255),
                      "Clic en el mapa para colocar el CCRP");
}
void App::handleMap() {
    const auto& io = ImGui::GetIO();
    const auto p = io.MousePos;
    if (io.WantCaptureMouse || p.x < 0 || p.x >= mapWidth() || p.y < toolbarHeight ||
        p.y >= height - footerHeight)
        return;
    const enc::ScreenPoint local{p.x, p.y - toolbarHeight};
    if (place && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        placeAt(viewer.screenToGeo(local));
        return;
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left, 3)) {
        const auto delta = ImGui::GetMouseDragDelta(ImGuiMouseButton_Left);
        report(viewer.panBy(delta.x, delta.y));
        ImGui::ResetMouseDragDelta(ImGuiMouseButton_Left);
    }
    if (io.MouseWheel != 0)
        report(viewer.zoomAt(local, std::pow(1.2, io.MouseWheel)));
}
} // namespace sim
