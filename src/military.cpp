// military.cpp — Catálogo naval, validación y conversión SIDC sin dependencias gráficas.
// Los códigos de entidad desconocidos conservan dominio e identidad en su respaldo genérico.
#include "detail/military_symbols.h"
#include <algorithm>
#include <iterator>

namespace enc {
namespace {
struct MilitaryEntry {
    MilitaryDomain domain;
    const char *code, *name, *description;
};
#include "detail/military_catalogue.inc"
bool militaryStandard(ContactSymbology standard) {
    return standard == ContactSymbology::APP6D || standard == ContactSymbology::MILSTD2525D;
}
bool digits(const std::string& value, std::size_t size) {
    return value.size() == size &&
           std::all_of(value.begin(), value.end(), [](char c) { return c >= '0' && c <= '9'; });
}
std::size_t entryIndex(const MilitarySymbol& symbol) {
    for (std::size_t i = 0; i < std::size(kMilitaryEntries); ++i)
        if (kMilitaryEntries[i].domain == symbol.domain &&
            symbol.entityCode == kMilitaryEntries[i].code)
            return i;
    for (std::size_t i = 0; i < std::size(kMilitaryEntries); ++i)
        if (kMilitaryEntries[i].domain == symbol.domain &&
            std::string(kMilitaryEntries[i].code) == "000000")
            return i;
    return 0; // Sólo alcanzable con un dominio inválido; se valida antes de consultar.
}
MilitaryCatalogueEntry describe(const MilitaryEntry& entry) {
    return {entry.domain, entry.code, entry.name, entry.description};
}
Status unsupported(const char* message) {
    return {ErrorCode::Unsupported, message, {}};
}
} // namespace
namespace detail {
bool validMilitarySymbol(const MilitarySymbol& symbol) {
    return (symbol.domain == MilitaryDomain::SeaSurface ||
            symbol.domain == MilitaryDomain::SeaSubsurface) &&
           digits(symbol.entityCode, 6) && symbol.affiliation >= MilitaryAffiliation::Pending &&
           symbol.affiliation <= MilitaryAffiliation::Hostile &&
           (symbol.status == MilitaryStatus::Present || symbol.status == MilitaryStatus::Planned);
}
unsigned militarySymbolTile(ContactSymbology standard, const MilitarySymbol& symbol) {
    if (!militaryStandard(standard) || !validMilitarySymbol(symbol))
        return 0;
    const auto profile = standard == ContactSymbology::APP6D ? 0u : 1u;
    const auto index = (profile * std::size(kMilitaryEntries) + entryIndex(symbol)) * 14 +
                       static_cast<unsigned>(symbol.affiliation) * 2 +
                       static_cast<unsigned>(symbol.status);
    return kMilitaryTiles[index];
}
} // namespace detail
std::vector<MilitaryCatalogueEntry> militarySymbolCatalogue(ContactSymbology standard) {
    std::vector<MilitaryCatalogueEntry> result;
    if (militaryStandard(standard))
        for (const auto& entry : kMilitaryEntries)
            result.push_back(describe(entry));
    return result;
}
Result<std::string> militarySymbolSidc(ContactSymbology standard, const MilitarySymbol& symbol) {
    if (!militaryStandard(standard))
        return {{}, unsupported("Seleccionar APP6D o MILSTD2525D para codificar un SIDC.")};
    if (!detail::validMilitarySymbol(symbol))
        return {{}, {ErrorCode::InvalidArgument, "Clasificación militar inválida.", {}}};
    const std::string domain = symbol.domain == MilitaryDomain::SeaSurface ? "30" : "35";
    return {"100" + std::to_string(static_cast<unsigned>(symbol.affiliation)) + domain +
                std::to_string(static_cast<unsigned>(symbol.status)) + "000" + symbol.entityCode +
                "0000",
            {}};
}
Result<MilitarySymbol> militarySymbolFromSidc(ContactSymbology standard, const std::string& sidc) {
    if (!militaryStandard(standard))
        return {{}, unsupported("Seleccionar APP6D o MILSTD2525D para decodificar un SIDC.")};
    if (!digits(sidc, 20))
        return {{},
                {ErrorCode::InvalidArgument,
                 "El SIDC debe contener exactamente 20 dígitos ASCII.",
                 {}}};
    if (sidc.substr(0, 2) != "10" || sidc[2] != '0' || sidc[3] > '6' || sidc[6] > '1' ||
        sidc.substr(7, 3) != "000" || sidc.substr(16, 4) != "0000")
        return {
            {},
            unsupported(
                "SIDC fuera del perfil naval v10 real, presente/previsto y sin modificadores.")};
    const auto set = sidc.substr(4, 2);
    if (set != "30" && set != "35")
        return {{},
                unsupported(
                    "El catálogo incorporado sólo admite superficie (30) y subsuperficie (35).")};
    return {{set == "30" ? MilitaryDomain::SeaSurface : MilitaryDomain::SeaSubsurface,
             sidc.substr(10, 6), static_cast<MilitaryAffiliation>(sidc[3] - '0'),
             static_cast<MilitaryStatus>(sidc[6] - '0')},
            {}};
}
Result<MilitarySymbolInfo> resolveMilitarySymbol(ContactSymbology standard,
                                                 const MilitarySymbol& symbol) {
    const auto encoded = militarySymbolSidc(standard, symbol);
    if (!encoded)
        return {{}, encoded.status};
    MilitarySymbolInfo info;
    info.requested = info.rendered = symbol;
    info.entry = describe(kMilitaryEntries[entryIndex(symbol)]);
    info.rendered.entityCode = info.entry.entityCode;
    info.fallback = symbol.entityCode != info.rendered.entityCode;
    info.sidc = militarySymbolSidc(standard, info.rendered).value;
    return {info, {}};
}
} // namespace enc
