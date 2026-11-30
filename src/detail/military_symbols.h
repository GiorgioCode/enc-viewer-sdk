// military_symbols.h — Resolución privada de teselas y validación del perfil naval.
#pragma once
#include <enc/military.h>
namespace enc::detail {
bool validMilitarySymbol(const MilitarySymbol& symbol);
unsigned militarySymbolTile(ContactSymbology standard, const MilitarySymbol& symbol);
} // namespace enc::detail
