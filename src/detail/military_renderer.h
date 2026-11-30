// military_renderer.h — Dibujo de símbolos navales con anclaje geográfico central.
#pragma once
#include "app_state.h"
namespace enc::detail {
void drawMilitaryContact(SceneState& scene, ContactSymbology standard,
                         const MilitarySymbol& symbol);
} // namespace enc::detail
