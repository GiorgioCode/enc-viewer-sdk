// military_test.cpp — Contratos de clasificación naval, SIDC y separación de semánticas.
// Recorre ambos perfiles y verifica rechazos transaccionales sin un contexto gráfico.
#include <enc/enc.h>
#include <iostream>
#include <set>
#include <stdexcept>

namespace {
void require(bool condition, const char* message) {
    if (!condition)
        throw std::runtime_error(message);
}
void ok(const enc::Status& status) {
    if (!status)
        throw std::runtime_error(status.message);
}
void catalogue() {
    for (const auto standard : {enc::ContactSymbology::APP6D, enc::ContactSymbology::MILSTD2525D}) {
        const auto entries = enc::militarySymbolCatalogue(standard);
        require(entries.size() == 51, "El catálogo naval publicado debe incluir 51 entidades.");
        std::set<std::string> unique;
        for (const auto& entry : entries) {
            const auto key = std::to_string(static_cast<int>(entry.domain)) + entry.entityCode;
            require(unique.insert(key).second && !entry.name.empty() && !entry.description.empty(),
                    "Entidad duplicada o sin descripción pública.");
            for (int affiliation = 0; affiliation < 7; ++affiliation)
                for (int status = 0; status < 2; ++status) {
                    enc::MilitarySymbol symbol{entry.domain, entry.entityCode,
                                               static_cast<enc::MilitaryAffiliation>(affiliation),
                                               static_cast<enc::MilitaryStatus>(status)};
                    const auto encoded = enc::militarySymbolSidc(standard, symbol);
                    require(static_cast<bool>(encoded), "No codifica una entidad publicada.");
                    const auto decoded = enc::militarySymbolFromSidc(standard, encoded.value);
                    require(decoded && decoded.value.domain == symbol.domain &&
                                decoded.value.entityCode == symbol.entityCode &&
                                decoded.value.affiliation == symbol.affiliation &&
                                decoded.value.status == symbol.status,
                            "La conversión SIDC pierde datos de clasificación.");
                    const auto resolved = enc::resolveMilitarySymbol(standard, symbol);
                    require(resolved && !resolved.value.fallback &&
                                resolved.value.sidc == encoded.value,
                            "Una entidad publicada se resolvió como respaldo.");
                }
        }
        const auto frigate = enc::militarySymbolFromSidc(standard, "10033000001202040000");
        require(frigate && frigate.value.domain == enc::MilitaryDomain::SeaSurface &&
                    frigate.value.entityCode == "120204" &&
                    frigate.value.affiliation == enc::MilitaryAffiliation::Friend,
                "El SIDC de fragata amiga no corresponde al catálogo D.");
        auto unknown = frigate.value;
        unknown.domain = enc::MilitaryDomain::SeaSubsurface;
        unknown.entityCode = "999999";
        unknown.affiliation = enc::MilitaryAffiliation::Neutral;
        const auto fallback = enc::resolveMilitarySymbol(standard, unknown);
        require(fallback && fallback.value.fallback &&
                    fallback.value.requested.entityCode == "999999" &&
                    fallback.value.rendered.entityCode == "000000" &&
                    fallback.value.rendered.domain == unknown.domain &&
                    fallback.value.rendered.affiliation == unknown.affiliation,
                "El respaldo pierde el dominio, la identidad o el código solicitado.");
        require(enc::militarySymbolSidc(standard, unknown).value.substr(10, 6) == "999999" &&
                    fallback.value.sidc.substr(10, 6) == "000000",
                "Se confundió SIDC solicitado con efectivo.");
    }
}
void validation() {
    const auto standard = enc::ContactSymbology::APP6D;
    for (const auto& text :
         {"", "1003300000120204000", "100330000012020400000", "1003300000120204000x"})
        require(enc::militarySymbolFromSidc(standard, text).status.code ==
                    enc::ErrorCode::InvalidArgument,
                "SIDC mal formado no se rechaza como argumento inválido.");
    for (const auto& text : {"11033000001202040000", "10133000001202040000", "10073000001202040000",
                             "10033020001202040000", "10033001001202040000", "10033000001202040100",
                             "10030100001202040000"})
        require(enc::militarySymbolFromSidc(standard, text).status.code ==
                    enc::ErrorCode::Unsupported,
                "Se descartó silenciosamente un campo SIDC no soportado.");
    require(!enc::resolveMilitarySymbol(enc::ContactSymbology::Nautical, {}) &&
                enc::militarySymbolCatalogue(enc::ContactSymbology::Nautical).empty(),
            "Nautical se trató como perfil militar.");
    enc::MilitarySymbol bad;
    bad.entityCode = "12x204";
    require(!enc::militarySymbolSidc(standard, bad), "Acepta código de entidad no decimal.");
    bad.entityCode = "120204";
    bad.affiliation = static_cast<enc::MilitaryAffiliation>(99);
    require(!enc::resolveMilitarySymbol(standard, bad), "Acepta afiliación fuera del enum.");
}
void contacts() {
    enc::Viewer viewer;
    require(viewer.contactSettings().symbology == enc::ContactSymbology::Nautical,
            "Cambió el perfil inicial.");
    enc::Contact contact;
    contact.id = "radar:1";
    contact.source = enc::ContactSource::Radar;
    contact.state = enc::ContactState::Activated;
    contact.military = enc::MilitarySymbol{};
    contact.military->entityCode = "120204";
    contact.military->affiliation = enc::MilitaryAffiliation::Hostile;
    ok(viewer.upsertContacts({contact}));
    require(!viewer.contact(contact.id)->dangerous && !viewer.contact(contact.id)->militarySymbol,
            "La afiliación hostil activa CPA o cambia el modo náutico.");
    auto settings = viewer.contactSettings();
    settings.symbology = enc::ContactSymbology::APP6D;
    ok(viewer.configureContacts(settings));
    require(viewer.contact(contact.id)->militarySymbol->entry.entityCode == "120204",
            "Falta clasificación efectiva.");
    contact.military->affiliation = enc::MilitaryAffiliation::Friend;
    contact.dangerous = true;
    ok(viewer.upsertContacts({contact}));
    require(viewer.contact(contact.id)->dangerous &&
                viewer.contact(contact.id)->militarySymbol->rendered.affiliation ==
                    enc::MilitaryAffiliation::Friend,
            "El peligro de navegación cambia la afiliación.");
    auto second = contact;
    second.id = "new";
    second.military->status = static_cast<enc::MilitaryStatus>(77);
    contact.name = "No confirmar";
    require(!viewer.upsertContacts({contact, second}) && viewer.contacts().size() == 1 &&
                viewer.contact(contact.id)->report.name.empty(),
            "Lote militar inválido se confirmó parcialmente.");
    settings.symbology = static_cast<enc::ContactSymbology>(88);
    require(!viewer.configureContacts(settings) &&
                viewer.contactSettings().symbology == enc::ContactSymbology::APP6D,
            "Configuración inválida modifica el perfil.");
    contact.military.reset();
    ok(viewer.upsertContacts({contact}));
    require(viewer.contact(contact.id)->militarySymbol->rendered.affiliation ==
                    enc::MilitaryAffiliation::Unknown &&
                viewer.contact(contact.id)->militarySymbol->rendered.entityCode == "000000",
            "Infiere identidad del origen radar.");
    viewer.clearCharts();
    require(viewer.contact(contact.id)->militarySymbol.has_value(),
            "Cambiar cartas elimina la clasificación.");
    ok(viewer.selectContact(contact.id));
    require(!viewer.pickContacts(viewer.geoToScreen(contact.position)).empty(),
            "El modo militar impide seleccionar.");
    ok(viewer.advanceContacts(181));
    require(viewer.contact(contact.id)->state == enc::ContactState::Lost,
            "El modo militar impide la pérdida temporal.");
    ok(viewer.acknowledgeContact(contact.id));
    require(!viewer.contact(contact.id)->visible, "La pérdida militar no se puede reconocer.");
}
} // namespace
int main() {
    try {
        catalogue();
        validation();
        contacts();
        std::cout << "Catálogo naval, SIDC y semánticas de contactos correctos.\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
