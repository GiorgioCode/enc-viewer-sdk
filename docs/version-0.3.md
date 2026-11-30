# Migración a 0.3

La versión 0.3 incorpora geometría y sensores de buque propio, resolución al CCRP,
orientación norte/proa arriba, movimiento verdadero y predicción. También elimina
la generación de mediciones radar dentro de la biblioteca. Esta guía describe las
acciones necesarias para actualizar un consumidor de 0.2.

## Ampliación de contactos en la rama actual

La rama incorpora clasificación opcional `Contact::military`, selección de
`ContactSettings::symbology` y resolución `ContactInfo::militarySymbol`.
El valor inicial sigue siendo `Nautical`; los perfiles `APP6D` y `MILSTD2525D`
se habilitan explícitamente. Al ampliar estructuras públicas, recompilar SDK
y consumidores; no se mantiene compatibilidad ABI con binarios anteriores.
Consultar [integración militar](simbologia-militar.md) y
[catálogo visual](catalogo-militar.md). Esta ampliación no anuncia una nueva versión publicada.

## Cambios que requieren adaptación

| Área | En 0.3 | Acción del consumidor |
| --- | --- | --- |
| Paquete | API de la serie menor 0.3. | Recompilar biblioteca y aplicación; actualizar a `find_package(EncSDK 0.3 REQUIRED CONFIG)`. |
| Modo radar | `ExternalEchoes` es el predeterminado. `RadarMode::Simulation` devuelve `Unsupported`. | Generar o recibir ecos en la aplicación y entregarlos con `setRadarEchoes()`. |
| Reloj | `advance()` usa el intervalo completo; `advanceRadar()` permite separar tiempos. | Revisar el bucle para no duplicar avances ni depender del antiguo recorte de tiempo. |
| Buque propio | `OwnShip` admite ROT y la posición resuelta corresponde al CCRP. | Declarar correctamente referencias de posición y velocidad antes de compensar antenas. |

No es necesario sustituir `setOwnShip()` cuando los datos ya corresponden al CCRP.
Para mediciones de antena, configurar la instalación con `configureOwnShip()` y
entregar `OwnShipReport` con `positionReference` y `velocityReference` explícitas.
Las nuevas opciones de navegación comienzan en orientación manual y movimiento
libre; se habilitan mediante `configureNavigation()`.

## Sustituir el radar de demostración

La biblioteca dibuja datos externos sin inventar retornos. Un consumidor que antes
seleccionaba simulación debe configurar un PPI externo:

```cpp
enc::RadarSettings radar;
radar.mode = enc::RadarMode::ExternalEchoes;
radar.visible = true;
radar.origin = {-71.04, 42.355};
const auto configured = viewer.configureRadar(radar);
if (configured) {
    const auto accepted = viewer.setRadarEchoes({{{-71.035, 42.360}, 0.8f}});
    // Comprobar accepted y sustituir el paquete cuando lleguen nuevos datos.
}
```

Los ejemplos compilan su generador desde `examples/common/radar_scenario`.
Ese código no pertenece al SDK instalado. Para una aplicación real, sustituirlo
por un adaptador de equipos. La [guía de radar](radar.md) define las referencias,
capacidad y gestión de datos.

## Frontera entre biblioteca y aplicación

| Biblioteca | Aplicación real o simulador |
| --- | --- |
| Lectura ENC, geometría WGS84, cámara y composición. | Ventana, contexto, entrada y bucle de ejecución. |
| Compensación de brazos y velocidad angular al CCRP. | Recepción o generación de datos sincronizados y control de calidad. |
| Vectores, CPA/TCPA y proyección cinemática. | Actualización de posiciones y política de vigencia de sensores. |
| PPI, anillos, barrido y ecos recibidos. | Vídeo o retornos radar; costa, ruido, mar y lluvia si se simulan. |

`featureGeometry()` permite consultar copias de geometrías ENC desde la API pública,
sin depender de estructuras internas. Los IDs tienen la misma validez que en
`feature()`: caducan al sustituir la colección.

## Revisar el reloj

Si contactos y radar usan el mismo tiempo, conservar `advance(dt)`. Si utilizan
relojes independientes, llamar a `advanceContacts(dtContactos)` y
`advanceRadar(dtRadar)` en su lugar. No combinar ambas estrategias en el mismo ciclo.
El radar sólo avanza visible y sin pausa; los contactos mantienen su reloj con la
capa oculta. Ninguna llamada de avance mueve posiciones reportadas.

El simulador ilustra esta separación: navegación con pasos cinemáticos y escala
temporal; barrido radar en tiempo real, con pausa independiente. Ese comportamiento
pertenece al ejecutable, no a una política de simulación del SDK.

## Verificar la actualización

Revisar especialmente la alineación de fuentes al cambiar GPS/AIS, los datos
ausentes de HDG/ROT, la disponibilidad de vectores relativos y el origen de la
antena radar. Confirmar que los ecos WGS84 permanecen fijos al cambiar referencia,
alcance o cartas, y que la aplicación retira datos obsoletos según su propia política.

Las [pruebas de validación](validacion.md) cubren offsets, predicción, relojes y
consumo del paquete instalado. Los procedimientos para generar y comprobar una
distribución se mantienen en [mantenimiento](mantenimiento.md#empaquetado).
