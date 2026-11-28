# Presentación de cartas S-57

Esta guía explica cómo el visor decide qué celdas, objetos, símbolos y etiquetas
mostrar. Los controles pertenecen a `Presentation`, las reglas por clase y la
cámara. La interfaz que los expone corresponde a la aplicación.

## Configurar la presentación

La aplicación puede partir del estado actual y modificar sólo los campos necesarios:

```cpp
auto presentation = viewer.presentation();
presentation.automaticMosaic = true;
presentation.respectScale = true;
presentation.displayMode = enc::DisplayMode::Standard;
presentation.textScale = 1.2;
presentation.labelDensity = 0.8;
presentation.preferNationalNames = true;
const auto configured = viewer.setPresentation(presentation);
// Comprobar configured: se valida el conjunto antes de aplicarlo.
```

El modo inicial es `All`. Las categorías propias del motor son `Base`, `Standard`
y `Other`: `DisplayMode::Base` muestra la primera; `Standard`, las dos primeras;
`All`, las tres. No se establece una equivalencia completa con las categorías de
una biblioteca de presentación S-52.

## Mosaico y cobertura

Con `automaticMosaic=true`, las celdas se ordenan de generales a detalladas según
su escala de compilación y propósito. Las áreas `M_COVR/CATCOV=1` delimitan cobertura;
`CATCOV=2` y los anillos interiores excluyen zonas sin datos. Una celda detallada
oculta la información de las inferiores sólo donde tiene cobertura efectiva.
El recorte se aplica también a la selección para mantener coherencia con lo visible.

Si no hay cobertura válida, se utiliza la extensión disponible. Desactivar el
mosaico muestra las celdas superpuestas y permite inspeccionar sus diferencias.
`visibleCells()` informa las candidatas, escala y factor de ampliación, no un
porcentaje de superficie visible.

`detailThreshold`, inicialmente 8, reduce la presentación de cartas demasiado
detalladas para una vista general cuando otras cartas aportan esa cobertura.
Se conservan las celdas con cobertura única y se omiten las generales totalmente
tapadas en la vista. Esta decisión no descarga datos ya leídos. Para reducir además
lectura y memoria, usar [carga progresiva](carga-progresiva.md).

## Escala física y filtros

`scaleInfo()` devuelve denominador, metros por píxel lógico y dimensiones de la
barra de escala. El cálculo es local al centro de la vista. La relación entre
píxeles lógicos y tamaño físico procede de `millimetresPerPixel`, inicialmente
0.2645833333 mm. La aplicación debe calibrarla si necesita una escala física precisa.
El tamaño físico del framebuffer HiDPI se entrega por separado en `RenderTarget`.

Con `respectScale=true`, `SCAMIN` y `SCAMAX` filtran puntos, líneas y áreas. Los
objetos de categoría base se conservan y la selección puede superar el filtro de
escala, pero no los filtros de categoría o capa. Un objeto ausente puede deberse
a cualquiera de esas decisiones; ver [diagnóstico](diagnostico.md).

`showScaleBar` y `showOverscale` controlan los indicadores. La sobreescala señala
que una carta se amplía más allá de su escala de compilación; el zoom no aumenta
la precisión ni el detalle de origen.

## Reglas por clase

`PortrayalRule` modifica categoría, prioridad, relleno y trazo por clase S-57.
Los colores se expresan como RGB hexadecimal. Los símbolos especializados siguen
su interpretación de atributos; cambiar la regla de una clase no reemplaza su
decodificador de símbolos.

```cpp
enc::PortrayalRule coastline;
coastline.objectClass = "COALNE";
coastline.category = enc::DisplayCategory::Base;
coastline.priority = 8;
coastline.line = 0x365E69;
coastline.lineWidth = 2;
coastline.pattern = enc::LinePattern::Solid;
const auto configured = viewer.setPortrayalRules({coastline});
```

Cada llamada parte de `defaultPortrayalRules()` y sustituye las clases indicadas;
no acumula modificaciones de llamadas previas. Un lote inválido o con clases
repetidas se rechaza sin cambios. `setPortrayalRules({})` restaura los valores
predeterminados. El tema nocturno transforma también los colores personalizados.

## Profundidades y peligros

`shallowDepth`, `safetyDepth` y `deepDepth` definen umbrales cromáticos en metros,
ordenados de menor a mayor. `safetyContour` solicita por separado un contorno:
para cada celda se elige el `DEPCNT/VALDCO` disponible igual o inmediatamente más
profundo. Si no existe, esa celda informa un valor ausente.

Por ejemplo, si se solicitan 5 m y una celda sólo tiene contornos de 2, 10 y 20 m,
se resalta el de 10 m. `depthInfo()` informa el resultado por celda y sólo devuelve
un contorno común cuando coincide en todas las candidatas.

Las sondas distinguen las profundidades menores o iguales a `safetyDepth`.
`WRECKS`, `OBSTRN` y `UWTROC` reciben una evaluación básica según `VALSOU`, `WATLEV`
y ese umbral; `FeatureInfo::danger` expone el mismo resultado. No se consideran
calado, marea, margen bajo quilla ni comprobaciones de derrota. Los términos de
seguridad de la API identifican controles visuales, no una validación operativa.

## Símbolos y asociación de equipos

El motor interpreta atributos como `BOYSHP`, `BCNSHP`, `COLOUR`, `COLPAT`, `CATCAM`,
`TOPSHP`, `CATLMK` y `WATLEV`. Para asociar luces, marcas y otras ayudas con una
estructura utiliza referencias `LNAM_REFS` y, si no están disponibles, coincidencia
de posición. La asociación queda limitada a la misma celda, identificada por su
ruta completa.

Los sectores `SECTR1/SECTR2` se representan con arcos esquemáticos, incluidos los
que cruzan 0°. El trazado aplica la dirección recíproca a las demoras de sector
para dibujarlas desde la luz. No se deduce región IALA si falta el color lateral.

`describeSymbol()` devuelve una descripción consultable y `symbolExamples()`
proporciona 44 ejemplos. `renderSymbolCatalogue()` los dibuja con el tema activo.
Son herramientas para inspeccionar la interpretación del SDK, no un catálogo
completo de simbología S-52.

## Etiquetas y atributos

La lectura solicita a GDAL `RECODE_BY_DSSI=ON` para convertir texto a UTF-8 según
la codificación declarada por la celda. Ver la documentación del
[controlador S-57](https://gdal.org/en/stable/drivers/vector/s57.html).
El atlas incorporado cubre latín extendido, griego, cirílico y puntuación; otros
caracteres utilizan un glifo sustituto. No se necesita FreeType en ejecución.

`preferNationalNames` prioriza `NOBJNM` sobre `OBJNAM`. `textScale` admite 0.5–3
y `labelDensity`, 0.1–4. La distribución de etiquetas reserva espacio para símbolos,
prueba posiciones y conserva candidatos entre cuadros. Puede omitir nombres para
evitar colisiones; seleccionar un objeto mejora su prioridad.

`FeatureInfo::attributes` conserva acrónimos y valores originales.
`description` y `decodedAttributes` añaden descripciones de los diccionarios GDAL,
que pueden estar en inglés. Para consultar varios objetos superpuestos, usar
`pickAll()` y presentar las alternativas en la aplicación.

## Proyección, giro e historial

```cpp
viewer.rememberView(); // Una vez al comenzar la modificación de vista.
auto camera = viewer.camera();
camera.projection = enc::Projection::Mercator;
camera.rotationDegrees = 30;
const auto configured = viewer.setCamera(camera);
```

La proyección inicial es equirectangular local. Al configurar manualmente una
vista local, situar `referenceLatitude` cerca de su región; ajusta la proporción
longitudinal mediante el coseno de esa latitud. `fitBounds()` y los encuadres
calculan esa referencia. `setCamera()` admite una referencia entre −80° y 80°.

Mercator admite centros hasta ±85.05112878° y no representa los polos.
`pixelsPerDegree` escala las coordenadas proyectadas; no equivale directamente a
metros por píxel. Para esa magnitud consultar `scaleInfo()`.

El giro positivo es horario en pantalla. Cartografía, imágenes y datos de
navegación comparten la transformación; `zoomAt()` conserva el punto geográfico
bajo el cursor también con giro. Si la orientación automática del buque está
activa, ésta determina el giro efectivo; ver [navegación](buque-propio.md#orientacion-y-movimiento).

`Bounds` con `west > east` admite regiones que cruzan el antimeridiano. Las
imágenes que lo crucen deben dividirse antes de cargarlas. `fitFeatures()` encuadra
IDs vigentes. `previousView()` y `nextView()` recorren el historial, de hasta
100 vistas, agrupado mediante `rememberView()`.
