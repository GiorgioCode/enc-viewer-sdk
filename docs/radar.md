# Superposición radar

El SDK presenta un PPI (*Plan Position Indicator*) sobre la carta a partir de ecos
georreferenciados. La aplicación suministra `RadarEcho` con posición WGS84 e
intensidad; el SDK resuelve su representación, anillos, barrido y tema visual.
Los tipos se declaran en [`viewer.h`](../include/enc/viewer.h).

El PPI y los contactos radar son capas distintas. Un eco no crea un contacto;
un contacto seguido se entrega por `upsertContacts()`. Adquisición, detección,
seguimiento, transporte y conversión desde coordenadas polares pertenecen al
adaptador de la aplicación.

## Configuración mínima

Con `viewer` ya creado, configurar el PPI antes de entregar ecos:

```cpp
enc::RadarSettings settings;
settings.visible = true;
settings.mode = enc::RadarMode::ExternalEchoes;
settings.reference = enc::RadarReference::Manual;
settings.origin = {-71.04, 42.355};
settings.rangeNm = 3;
const auto configured = viewer.configureRadar(settings);
if (configured) {
    const std::vector<enc::RadarEcho> echoes = {
        {{-71.035, 42.360}, 0.8f},
        {{-71.025, 42.350}, 0.4f}
    };
    const auto accepted = viewer.setRadarEchoes(echoes);
    // Comprobar accepted; el paquete sustituye los ecos anteriores.
}
```

`ExternalEchoes` es el modo predeterminado en 0.3. El valor histórico
`RadarMode::Simulation` devuelve `Unsupported`; ver [migración](version-0.3.md).
`enableRadar(true)` permite activar un PPI manual en el centro de la cámara si
no fue inicializado, pero no aporta datos ni selecciona un sensor.

| Parámetro | Valor inicial | Rango o significado |
| --- | --- | --- |
| `visible`, `paused` | `false`, `false` | Visibilidad y pausa del barrido. |
| `rangeNm` | 3 | 0.125–48 NM. |
| `opacity` | 0.6 | 0–1. |
| `gain` | 1 | 0–10; multiplica la intensidad de presentación. |
| `rpm` | 24 | 1–120; revoluciones por minuto del barrido visual. |
| `reference` | `Manual` | Origen independiente o vinculado al buque. |

`changeRadarRange(-1)` y `changeRadarRange(1)` recorren los alcances disponibles.
La configuración se valida antes de modificar el estado.

## Vincular una antena al buque

Primero configurar la geometría y un `SensorMount` de tipo `Radar`, y entregar
una posición propia válida, como se describe en [buque propio](buque-propio.md).
Después seleccionar esa instalación:

```cpp
auto settings = viewer.radarInfo().settings;
settings.visible = true;
settings.reference = enc::RadarReference::OwnShip;
settings.antennaId = "RADAR1";
const auto configured = viewer.configureRadar(settings);
```

En este modo hay dos puntos con funciones diferentes:

| Dato | Referencia |
| --- | --- |
| `RadarInfo::settings.origin` | CCRP resuelto; centro de anillos y medidas. |
| `RadarInfo::antennaPosition` | Posición física de la antena; origen del barrido. |

Para aceptar la configuración se requiere una antena radar instalada. La ausencia
de una solución propia o del HDG necesario puede dejar el PPI no disponible sin
invalidar la instalación. Consultar `RadarInfo::available` e `indication`; no
utilizar una posición de antena anterior como si fuera una solución vigente.
`setRadarOrigin()` cambia explícitamente a referencia manual.

## Entrega de ecos

`setRadarEchoes()` sustituye el conjunto completo, hasta **40000 ecos**. Cada
intensidad debe ser finita y estar entre 0 y 1; todas las posiciones deben ser
válidas. Si un elemento falla, se conserva el conjunto anterior. Un vector vacío
retira los ecos.

Las posiciones suministradas ya están georreferenciadas. Un adaptador de vídeo
polar debe aplicar antes su referencia de antena, orientación y sincronización.
El SDK no vuelve a aplicar esos offsets. Cambiar alcance, antena, posición propia
o colección ENC conserva las posiciones WGS84 recibidas.

Los ecos no tienen una caducidad de sensor automática. La aplicación decide la
frecuencia de sustitución y cómo tratar pérdida de datos. Un PPI visible sin ecos
es un estado válido. No se genera costa, ruido ni tráfico en la biblioteca.

## Reloj y presentación

En un ciclo con tiempo común, `advance(dt)` actualiza radar y contactos. Para
mantener tiempos independientes:

```cpp
const auto radarClock = viewer.advanceRadar(realSeconds);
const auto contactClock = viewer.advanceContacts(navigationSeconds);
// Comprobar ambos Status; no llamar además a advance() para estos intervalos.
```

El reloj del barrido avanza sólo con el radar visible y no pausado. `render()`
lo consulta sin modificarlo. Pausar el barrido no impide que la aplicación entregue
un paquete nuevo; si se necesita congelar también la entrada, debe detenerse su
entrega explícitamente. `radarInfo()` expone segundos, ángulo y cantidad de ecos.

La presentación diurna es verde y la nocturna roja. Los ecos utilizan la misma
transformación geográfica que la carta, incluidos giro y proyección. La animación
del barrido es una función de presentación; no implementa el procesamiento temporal
de un radar físico.

## Generadores de demostración

[`examples/common/radar_scenario.cpp`](../examples/common/radar_scenario.cpp)
consulta geometrías ENC mediante la API pública y genera retornos de costa,
ruido de receptor e interferencia de mar y lluvia (*clutter*). Se compila sólo en
los ejemplos. Sus parámetros no pertenecen a `RadarSettings` ni al SDK instalado.

El [simulador](../examples/simulator/README.md) avanza ese radar con tiempo real,
incluso con la navegación pausada, y ofrece una pausa de barrido independiente.
Al integrar equipos reales, sustituir el generador por el adaptador que entregue
los mismos `RadarEcho`.
