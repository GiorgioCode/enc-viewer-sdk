// ownship.h — Geometría, sensores, presentación y navegación del buque propio.
// Coordenadas de instalación en metros desde popa/crujía; HDG/COG verdaderos, SOG en nudos.
#pragma once
#include "contacts.h"

namespace enc {
struct VesselPoint {
    double forward = 0, starboard = 0;
};
struct OwnShipGeometry {
    double length = 150, beam = 24;
    VesselPoint ccrp{20, 0};
};
enum class SensorKind { GNSS, AISPosition, Radar };
struct SensorMount {
    std::string id;
    SensorKind kind = SensorKind::GNSS;
    VesselPoint location;
};
enum class ShipReference { CCRP, Sensor };
struct OwnShipReport {
    OwnShip navigation;
    ShipReference positionReference = ShipReference::CCRP;
    std::string sensorId;
    ShipReference velocityReference = ShipReference::CCRP;
};
enum class OwnShipSymbol { Automatic, Symbol, TrueScale };
struct OwnShipSettings {
    std::optional<OwnShipGeometry> geometry;
    std::vector<SensorMount> sensors;
    OwnShipSymbol symbol = OwnShipSymbol::Automatic;
    double outlineThresholdMm = 3, vectorMinutes = 6, timeMarkMinutes = 1;
    bool showHeading = true, showBeam = true, showVector = true;
    bool showPredictor = true, showFutureOutlines = false, showSensors = false;
};
struct PredictedOwnShip {
    double seconds = 0;
    OwnShip ship;
};
struct SensorPosition {
    SensorMount mount;
    std::optional<GeoPoint> position;
};
struct OwnShipInfo {
    OwnShipSettings settings;
    std::optional<OwnShipReport> report;
    std::optional<OwnShip> resolved;
    std::vector<SensorPosition> sensors;
    std::string indication;
};
enum class ChartOrientation { Manual, NorthUp, HeadUp };
enum class ChartMotion { Free, Follow, TrueMotion };
struct NavigationSettings {
    ChartOrientation orientation = ChartOrientation::Manual;
    ChartMotion motion = ChartMotion::Free;
    bool lookAhead = false;
    double resetMargin = .2; // Fracción del ancho/alto lógico, entre .05 y .4.
};
struct NavigationInfo {
    NavigationSettings settings;
    ChartOrientation effectiveOrientation = ChartOrientation::Manual;
    bool suspended = false;
    std::string indication;
};
// Traslada un punto rígido del casco desde CCRP. No sustituye HDG por COG.
Result<GeoPoint> vesselPointPosition(const OwnShip& ship, VesselPoint ccrp, VesselPoint point);
// Funciones CPU puras; modelo cinemático local de velocidad y giro constantes.
Result<OwnShip> propagateOwnShip(const OwnShip& ship, double seconds);
Result<std::vector<PredictedOwnShip>> predictOwnShip(const OwnShip& ship, double seconds,
                                                     double stepSeconds = 5);
} // namespace enc
