# Buque propio, sensores y navegación

El módulo de buque propio transforma informes de navegación en una referencia
común, los representa sobre la carta y proporciona funciones de predicción.
Su configuración separa tres aspectos: **instalación física**, **datos recibidos**
y **presentación**. Las declaraciones están en [`ownship.h`](../include/enc/ownship.h)
y las operaciones de escena en [`Viewer`](../include/enc/viewer.h).

## Modelo de referencia

El **CCRP** (*Consistent Common Reference Point*) es el punto del buque al que se
refiere la posición resuelta. Distancias a contactos, demoras, CPA/TCPA y vectores
relativos utilizan esa posición. Debe elegirse una vez para la instalación y
mantenerse coherente entre fuentes.

La instalación se describe en metros con un sistema ligado al casco:

| Campo | Significado |
| --- | --- |
| `OwnShipGeometry::length`, `beam` | Eslora y manga. |
| `VesselPoint::forward` | Distancia longitudinal desde popa, positiva hacia proa. |
| `VesselPoint::starboard` | Distancia transversal desde crujía, positiva a estribor y negativa a babor. |
| `OwnShipGeometry::ccrp` | Ubicación del CCRP en ese mismo sistema. |
| `SensorMount::location` | Ubicación física del sensor; no es un desplazamiento ya restado al CCRP. |

![Instalación del buque y resolución de referencias](diagrams/ownship-sensors.svg)

Por ejemplo, con CCRP `{20, 0}` y GPS `{15, -3}`, el brazo desde CCRP al GPS es
**5 m hacia popa y 3 m a babor**. Ambas coordenadas se miden desde el mismo origen;
no introducir `{-5, -3}` como ubicación del GPS.

HDG orienta casco y brazos. COG describe la dirección de desplazamiento sobre el
fondo; no se utiliza como sustituto de HDG en la compensación. SOG se expresa en
nudos y ROT en grados/minuto, con signo positivo a estribor. Los ángulos son
verdaderos, no magnéticos. Ver [unidades comunes](api.md#coordenadas-y-unidades).

## Configurar la instalación

Este fragmento se ejecuta antes de entregar informes referidos a sensores.
`viewer` es la instancia de la aplicación:

```cpp
enc::OwnShipSettings settings;
settings.geometry = enc::OwnShipGeometry{150, 24, {20, 0}};
settings.sensors = {
    {"GPS1", enc::SensorKind::GNSS, {15, -3}},
    {"AIS", enc::SensorKind::AISPosition, {17, 3}},
    {"RADAR1", enc::SensorKind::Radar, {30, 0}}
};
const auto configured = viewer.configureOwnShip(settings);
// Comprobar configured antes de utilizar estas referencias.
```

`AISPosition` identifica la fuente de posición GNSS utilizada por el AIS, no la
antena VHF. Los IDs son únicos dentro de la instalación y se usan al seleccionar
una fuente de posición o una antena radar.

| Parámetro | Validación |
| --- | --- |
| Eslora | Mayor que 0 y hasta 1000 m. |
| Manga | Mayor que 0 y hasta 200 m. |
| CCRP | Dentro de la envolvente rectangular del casco. |
| Sensores | Hasta 32; requieren geometría; ID no vacío de hasta 128 bytes. |
| Coordenadas de instalación | Finitas, con valor absoluto hasta 2000 m por componente. Los sensores pueden sobresalir del casco. |

`OwnShipSettings::geometry` no está configurada por defecto. Puede presentarse
un símbolo propio sin dimensiones, pero no compensar una instalación inexistente.
`configureOwnShip()` valida el conjunto y vuelve a resolver el último informe
con la instalación propuesta. Si deja de ser resoluble, se rechaza el cambio y
se conserva el estado anterior. Esto afecta, por ejemplo, a la eliminación de la
fuente que utiliza el informe vigente.

## Entregar informes

### Datos ya referidos al CCRP

Usar `setOwnShip()` cuando posición y velocidad ya corresponden al CCRP:

```cpp
enc::OwnShip ship;
ship.position = {-71.04, 42.355};
ship.heading = 25;
ship.courseOverGround = 28;
ship.speedOverGround = 8;
ship.rateOfTurn = 0;
const auto accepted = viewer.setOwnShip(ship);
```

`setOwnShip(std::nullopt)` retira el buque propio, siempre que la configuración de
vectores relativos no requiera su velocidad. Un dato ausente se representa con
`std::nullopt`; ROT igual a cero significa giro conocido y nulo.

### Datos medidos en una antena

`OwnShipReport` declara por separado la referencia de posición y velocidad. Esto
permite recibir una posición de antena con una velocidad ya compensada, o ambas
magnitudes medidas en el sensor:

```cpp
enc::OwnShipReport report;
report.navigation.position = {-71.04, 42.355}; // Posición geográfica de GPS1.
report.navigation.heading = 25;
report.navigation.courseOverGround = 28;
report.navigation.speedOverGround = 8;
report.navigation.rateOfTurn = 0;
report.sensorId = "GPS1";
report.positionReference = enc::ShipReference::Sensor;
report.velocityReference = enc::ShipReference::Sensor;
const auto accepted = viewer.setOwnShipReport(report);
if (accepted) {
    const auto info = viewer.ownShipInfo();
    // info.report: informe original; info.resolved: posición y velocidad en CCRP.
}
```

Dentro de este informe, el significado de `navigation.position` lo determina
`positionReference`. Fuera de él, `ownShip()` y `OwnShipInfo::resolved` siempre
expresan la solución CCRP. No volver a aplicar offsets a la posición resuelta.
`ownShipInfo()` incluye además la ubicación geográfica calculada de cada sensor
y una indicación de indisponibilidad cuando corresponda.

Los informes no contienen marcas temporales ni caducan automáticamente. La
aplicación debe sincronizar posición, HDG, COG/SOG y ROT, comprobar su calidad y
retirar o señalizar una fuente que deje de ser válida. El SDK no realiza fusión
ni selección automática de equipos.

<a id="compensacion-de-sensores"></a>

## Compensación de sensores

Para un brazo longitudinal `f` y transversal `s`, medido desde CCRP al sensor,
y HDG `h`, las componentes este/norte son:

```text
e = f · sin(h) + s · cos(h)
n = f · cos(h) - s · sin(h)
```

La posición se corrige invirtiendo el desplazamiento geográfico del brazo.
Para la velocidad se considera también la rotación del casco. Con `omega` en
radianes/segundo y velocidades en metros/segundo:

```text
v_sensor = v_ccrp + (omega · n, -omega · e)
v_ccrp   = v_sensor - (omega · n, -omega · e)
```

Esta corrección evita interpretar el movimiento angular de la antena como
traslación del CCRP. El SDK valida el informe antes de sustituir el estado:

| Condición | Resultado |
| --- | --- |
| Referencias CCRP | Se acepta el informe sin corrección de brazos. |
| Referencia `Sensor` sin instalación o con ID de radar | Se rechaza: se requiere una fuente GNSS o AIS de posición instalada. |
| Brazo no nulo sin HDG | Se devuelve `Unsupported`; COG no sustituye HDG. |
| Velocidad de sensor completa, brazo no nulo y ROT ausente | Se resuelve la posición, pero se retiran COG/SOG resueltos y se informa la causa. |
| ROT conocido igual a cero | Se conserva la velocidad, sin componente angular. |

Si están activos los vectores relativos de contactos, una actualización que
elimine la velocidad propia necesaria se rechaza. La aplicación debe decidir
primero si cambia a vectores verdaderos. Las referencias explícitas evitan
compensaciones duplicadas; no permiten inferir cómo procesó los datos un equipo.

`vesselPointPosition(ship, ccrp, point)` expone el cálculo de posición de un punto
rígido sin contexto gráfico. Es útil para consultar una instalación o implementar
un adaptador. También requiere HDG cuando el brazo no es nulo.

## Presentación del buque

| Opción | Comportamiento |
| --- | --- |
| `symbol = Automatic` | Cambia de doble círculo a silueta cuando la eslora proyectada alcanza `outlineThresholdMm`. |
| `symbol = Symbol` | Mantiene el símbolo convencional. |
| `symbol = TrueScale` | Solicita la silueta a escala. Sin geometría o HDG se utiliza el símbolo convencional. |
| `showHeading`, `showBeam` | Líneas de proa y manga. |
| `showSensors` | Puntos de instalación; la antena radar activa tiene su indicación propia. |
| `showVector`, `showPredictor`, `showFutureOutlines` | Vector de avance, curva predictiva y siluetas futuras, independientes entre sí. |

El umbral automático inicial es **3 mm**. Se calcula con
`Presentation::millimetresPerPixel`, que debe calibrarse para el tamaño físico
real de la pantalla. La capa propia se dibuja después del tráfico y no depende
de `ContactSettings::visible`.

<a id="orientacion-y-movimiento"></a>

## Orientación y movimiento

La orientación y el traslado de la cámara son decisiones independientes:

| Orientación | Efecto |
| --- | --- |
| `Manual` | Mantiene el giro establecido con `Camera::rotationDegrees`. Es el modo inicial. |
| `NorthUp` | Mantiene el norte geográfico arriba. |
| `HeadUp` | Mantiene la proa arriba usando HDG. Sin HDG, utiliza norte arriba e informa la degradación. |

| Movimiento | Efecto al recibir posiciones propias |
| --- | --- |
| `Free` | La cámara no sigue al buque. Es el modo inicial. |
| `Follow` | Reubica la carta para mantener el buque centrado o desplazado por `lookAhead`. |
| `TrueMotion` | El buque recorre la carta; la vista se reencuadra cuando el CCRP alcanza el margen configurado. |

```cpp
enc::NavigationSettings navigation;
navigation.orientation = enc::ChartOrientation::HeadUp;
navigation.motion = enc::ChartMotion::TrueMotion;
navigation.lookAhead = true;
navigation.resetMargin = 0.2;
const auto configured = viewer.configureNavigation(navigation);
```

`resetMargin` es una fracción de cada dimensión lógica, entre 0.05 y 0.4; el valor
inicial es 0.2. `lookAhead` reserva espacio en dirección de COG, con HDG como
alternativa. En movimiento verdadero se aplica al reencuadrar. Cambiar orientación
preserva la posición de pantalla del buque antes de aplicar el traslado automático.

`panBy()` suspende el traslado automático para permitir explorar la carta;
`resumeNavigation()` lo reanuda. La orientación sigue actualizándose durante esa
suspensión. `navigationInfo()` distingue configuración solicitada, orientación
efectiva, suspensión e indicaciones de datos faltantes.

<a id="prediccion"></a>

## Predicción

El vector muestra el avance recto a COG/SOG constantes. El predictor incorpora
ROT constante y conserva la diferencia entre HDG y COG. Ambos utilizan el mismo
horizonte de presentación, inicialmente seis minutos, con marcas de un minuto.
Las siluetas futuras están desactivadas por defecto.

Las funciones CPU permiten obtener resultados sin renderizar:

```cpp
const auto ship = viewer.ownShip();
if (ship) {
    const auto future = enc::propagateOwnShip(*ship, 60);       // Pose a 60 s.
    const auto track = enc::predictOwnShip(*ship, 360, 5);     // Muestras cada 5 s.
    // Comprobar cada Result antes de utilizar value.
}
```

El horizonte admitido es de 0 a 3600 s; el paso de muestreo, de 1 a 3600 s.
`predictOwnShip()` incluye el inicio y el extremo final. Sin SOG, o sin COG cuando
SOG es distinta de cero, se devuelve `Unsupported`. Con velocidad cero se puede
predecir un cambio de orientación sin traslación. Si falta ROT se utiliza giro cero.

El modelo es cinemático, local y sobre una esfera: no representa timón, inercia,
aceleración ni variación de corriente. Sus resultados no actualizan los informes
del visor. `advance()` y `render()` tampoco desplazan el buque. Por ejemplo, una
simulación a 10 kn debe entregar nuevas posiciones que recorran **51.44 m cada
10 s**; el [simulador](../examples/simulator/README.md) implementa ese ciclo.

## Radar y referencias visuales

Para ligar el PPI al buque, instalar un sensor `Radar` y configurar
`RadarReference::OwnShip`. Los anillos utilizan CCRP y el barrido parte de la
antena. Los ecos ya georreferenciados no reciben una corrección adicional.
La [guía de radar](radar.md) incluye configuración, disponibilidad y reloj.

La simbología y los modos descritos toman como referencias:

- [OMI SN.1/Circ.243/Rev.2 y Corr.1](https://wwwcdn.imo.org/localresources/en/OurWork/Safety/Documents/IMO%20Documents%20related%20to/SN.1-Circ.243-Rev.2%20%2B%20Corr.1.pdf), tabla 1: símbolos relacionados con buque propio.
- [OMI MSC.192(79)](https://wwwcdn.imo.org/localresources/en/KnowledgeCentre/IndexofIMOResolutions/MSCResolutions/MSC.192%2879%29.pdf), sección 5.9: referencia común y compensación radar.
- [OMI MSC.232(82)](https://wwwcdn.imo.org/localresources/en/KnowledgeCentre/IndexofIMOResolutions/MSCResolutions/MSC.232%2882%29.pdf), secciones 7–8: superposición, orientación y movimiento.

La [tabla de trazabilidad](contactos.md#presentacion-y-trazabilidad) delimita el
subconjunto representado. Estas referencias no acreditan certificación ni cobertura
completa de los requisitos de los documentos citados.
