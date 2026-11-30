// military.h — Clasificación y catálogo naval APP-6(D) / MIL-STD-2525D.
// Funciones CPU sin contexto gráfico; el anfitrión determina la identidad del contacto.
#pragma once
#include "types.h"

namespace enc {
enum class ContactSymbology { Nautical, APP6D, MILSTD2525D };
enum class MilitaryDomain { SeaSurface, SeaSubsurface };
enum class MilitaryAffiliation {
    Pending,
    Unknown,
    AssumedFriend,
    Friend,
    Neutral,
    Suspect,
    Hostile
};
enum class MilitaryStatus { Present, Planned };
struct MilitarySymbol {
    MilitaryDomain domain = MilitaryDomain::SeaSurface;
    std::string entityCode = "000000"; // Seis dígitos; desconocidos usan el marco genérico.
    MilitaryAffiliation affiliation = MilitaryAffiliation::Unknown;
    MilitaryStatus status = MilitaryStatus::Present;
};
struct MilitaryCatalogueEntry {
    MilitaryDomain domain = MilitaryDomain::SeaSurface;
    std::string entityCode, name, description;
};
struct MilitarySymbolInfo {
    MilitarySymbol requested, rendered;
    std::string sidc; // Código efectivo de 20 dígitos del símbolo representado.
    MilitaryCatalogueEntry entry;
    bool fallback = false;
};
// Ambos perfiles exponen sólo el catálogo naval incorporado; Nautical no es un perfil militar.
std::vector<MilitaryCatalogueEntry> militarySymbolCatalogue(ContactSymbology standard);
Result<MilitarySymbolInfo> resolveMilitarySymbol(ContactSymbology standard,
                                                 const MilitarySymbol& symbol);
Result<std::string> militarySymbolSidc(ContactSymbology standard, const MilitarySymbol& symbol);
// Acepta SIDC numérico v10, contexto real, dominios 30/35 y sin amplificadores/modificadores.
// Los campos bien formados fuera de ese perfil devuelven Unsupported; nunca se descartan.
Result<MilitarySymbol> militarySymbolFromSidc(ContactSymbology standard, const std::string& sidc);
} // namespace enc
