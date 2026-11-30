// main.cpp — Prueba de que una aplicación externa puede enlazar y utilizar el paquete instalado.
// Sólo incluye contratos públicos y carga datos recibidos como argumento para evitar rutas internas.
#include <enc/enc.h>
#include <iostream>
int main(int argc, char** argv) {
    if (argc != 2)
        return 1;
    enc::Catalog catalog;
    auto indexed = catalog.scan(argv[1]);
    if (!indexed) {
        std::cerr << indexed.message << '\n';
        return 2;
    }
    enc::Viewer viewer;
    auto loaded = viewer.loadCatalog(catalog);
    if (!loaded) {
        std::cerr << loaded.message << '\n';
        return 3;
    }
    // El consumidor también enlaza las APIs 0.2 desde el paquete trasladado.
    auto camera = viewer.camera();
    camera.projection = enc::Projection::Mercator;
    camera.rotationDegrees = 15;
    if (!viewer.setCamera(camera) || !viewer.setPortrayalRules({}))
        return 5;
    enc::Contact report;
    report.id = "consumer-ais";
    report.military = enc::MilitarySymbol{};
    report.military->entityCode = "120204";
    auto settings = viewer.contactSettings();
    settings.symbology = enc::ContactSymbology::APP6D;
    if (!viewer.configureContacts(settings) ||
        enc::militarySymbolCatalogue(settings.symbology).empty())
        return 9;
    report.position = viewer.camera().center;
    if (!viewer.upsertContacts({report}) || viewer.contacts().size() != 1 ||
        viewer.visibleCells().empty() || viewer.scaleInfo().denominator <= 0 ||
        enc::objectClassDescription("BOYLAT").empty())
        return 6;
    if (!viewer.contact(report.id)->militarySymbol ||
        viewer.contact(report.id)->militarySymbol->entry.entityCode != "120204")
        return 10;
    enc::OwnShipSettings shipSettings;
    shipSettings.geometry = enc::OwnShipGeometry{150, 24, {20, 0}};
    enc::OwnShip own;
    own.position = viewer.camera().center;
    own.heading = 0;
    own.courseOverGround = 0;
    own.speedOverGround = 8;
    own.rateOfTurn = 0;
    enc::NavigationSettings nav;
    nav.orientation = enc::ChartOrientation::HeadUp;
    if (!viewer.configureOwnShip(shipSettings) || !viewer.setOwnShip(own) ||
        !viewer.configureNavigation(nav) || !viewer.ownShipInfo().resolved ||
        !enc::predictOwnShip(own, 60))
        return 8;
    enc::ChartStreamer stream(catalog);
    if (!stream.requestView(viewer.viewBounds(), viewer.scaleInfo().denominator))
        return 7;
    stream.cancel();
    const auto info = viewer.sceneInfo();
    std::cout << "Paquete " << enc::version() << ": " << info.cellCount << " celdas / "
              << info.featureCount << " objetos\n";
    return info.cellCount == 3 && info.featureCount > 6000 ? 0 : 4;
}
