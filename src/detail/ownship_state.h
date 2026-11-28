// ownship_state.h — Resolución CPU de sensores y enlace cámara/radar, sin ventana.
#pragma once
#include <enc/ownship.h>
namespace enc::detail {
struct SceneState;
struct OwnShipState {
    OwnShipSettings settings;
    std::optional<OwnShipReport> report;
    std::string indication;
    NavigationInfo navigation;
};
Status validateOwnShip(const OwnShip& ship);
Result<OwnShip> resolveOwnShip(const OwnShipSettings& settings, const OwnShipReport& report);
void updateOwnShipNavigation(SceneState& scene);
void updateOwnShipRadar(SceneState& scene);
void drawOwnShip(SceneState& scene);
} // namespace enc::detail
