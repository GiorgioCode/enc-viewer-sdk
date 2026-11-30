// military_renderer.cpp — Atlas APP-6(D)/MIL-STD-2525D sin dependencias de fuentes ni JavaScript.
// Comparte la propiedad diferida de texturas y liberación explícita de las demás capas.
#include "military_renderer.h"
#include "military_data.h"
#include "military_symbols.h"
#include <algorithm>
#include <stdexcept>

namespace enc::detail {
namespace {
void prepare(SceneState& scene) {
    auto& atlas = scene.militaryAtlas;
    if (!atlas.loaded()) {
        const auto integer = [](std::size_t offset) {
            unsigned result = 0;
            for (unsigned i = 0; i < 4; ++i)
                result |= static_cast<unsigned>(kEmbeddedMilitaryAtlas[offset + i]) << (8 * i);
            return result;
        };
        atlas.width = static_cast<int>(integer(0));
        atlas.height = static_cast<int>(integer(4));
        atlas.rgba.reserve(static_cast<std::size_t>(atlas.width) * atlas.height * 4);
        for (std::size_t i = 8; i + 4 < sizeof(kEmbeddedMilitaryAtlas); i += 5)
            for (unsigned n = 0; n < kEmbeddedMilitaryAtlas[i]; ++n)
                atlas.rgba.insert(atlas.rgba.end(), kEmbeddedMilitaryAtlas + i + 1,
                                  kEmbeddedMilitaryAtlas + i + 5);
        if (atlas.rgba.size() != static_cast<std::size_t>(atlas.width) * atlas.height * 4)
            throw std::runtime_error("Atlas militar incorporado inválido.");
    }
    atlas.upload(scene.gpu);
}
} // namespace
void drawMilitaryContact(SceneState& scene, ContactSymbology standard,
                         const MilitarySymbol& symbol) {
    prepare(scene);
    const auto& atlas = scene.militaryAtlas;
    const auto tile = militarySymbolTile(standard, symbol);
    const double u = (tile % 32) * 64. / atlas.width, v = (tile / 32) * 64. / atlas.height;
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_TEXTURE_BIT | GL_CURRENT_BIT);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, atlas.texture->id);
    glTexEnvi(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
    glColor4ub(255, 255, 255, 255);
    // La tesela tiene 64 px de recurso y ocupa 40 px lógicos. El marco no gira
    // con HDG/COG: el vector comunica el movimiento sin girar sus letras internas.
    glBegin(GL_QUADS);
    glTexCoord2d(u, v);
    glVertex2d(-20, -20);
    glTexCoord2d(u + 64. / atlas.width, v);
    glVertex2d(20, -20);
    glTexCoord2d(u + 64. / atlas.width, v + 64. / atlas.height);
    glVertex2d(20, 20);
    glTexCoord2d(u, v + 64. / atlas.height);
    glVertex2d(-20, 20);
    glEnd();
    glPopAttrib();
}
} // namespace enc::detail
