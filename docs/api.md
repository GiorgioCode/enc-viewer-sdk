# API y modelo de ejecución

La cabecera de entrada es [`<enc/enc.h>`](../include/enc/enc.h). Esta referencia
define los contratos compartidos por los módulos; las guías temáticas desarrollan
los casos de uso. Las declaraciones y los valores iniciales se encuentran en
las [cabeceras públicas](../include/enc/).

## Objetos principales

| Objeto o cabecera | Responsabilidad | Propiedad de los datos |
| --- | --- | --- |
| [`Catalog`](../include/enc/catalog.h) | Descubrimiento, metadatos y consultas de celdas. | Mantiene una instantánea del índice; no contiene la escena renderizada. |
| [`Viewer`](../include/enc/viewer.h) | Escena, cámara, capas, consultas y renderizado. | Mantiene geometrías, imágenes, informes y recursos gráficos de una escena. |
| [`ChartStreamer`](../include/enc/streaming.h) | Lectura por región y caché CPU. | Copia el catálogo y administra su trabajador; aplica resultados a `Viewer` mediante `poll()`. |
| [`ownship.h`](../include/enc/ownship.h) | Instalación, referencias de sensores, navegación y predicción. | Tipos por valor y funciones CPU sin estado global. |
| [`contacts.h`](../include/enc/contacts.h) | Informes y evaluación de tráfico. | Los informes se copian al entregarlos al visor. |
| [`military.h`](../include/enc/military.h) | Clasificación naval APP-6(D)/MIL-STD-2525D, catálogo, resolución y SIDC. | Tipos y funciones CPU por valor; [contratos y límites](simbologia-militar.md). |
| [`portrayal.h`](../include/enc/portrayal.h), [`symbols.h`](../include/enc/symbols.h) | Reglas y descripción de símbolos/atributos. | Configuración y resultados públicos sin tipos GDAL u OpenGL. |

`Viewer` no se copia; admite movimiento. La mayoría de las consultas devuelve
copias, por lo que el llamador puede conservar sus resultados. La excepción
relevante es `Catalog::cells()`, que devuelve una referencia al índice interno y
queda invalidada al sustituirlo. Mantener una copia no prolonga la validez de los
identificadores que contiene.

## Coordenadas y unidades

| Dato | Convención |
| --- | --- |
| `GeoPoint` | WGS84, `lon` antes que `lat`, en grados. |
| `Bounds` | `west`, `south`, `east`, `north` y `valid`; `west > east` representa cruce del antimeridiano. |
| Coordenadas de mapa | Píxeles lógicos, origen superior izquierdo; excluyen los paneles de la aplicación. |
| `RenderTarget` | Píxeles físicos del framebuffer activo, origen inferior izquierdo. |
| HDG y COG | Grados verdaderos en `[0, 360)`; no son intercambiables. |
| SOG | Nudos; 1 kn = 1852 m/h. |
| ROT | Grados/minuto, positivo a estribor. |
| Dimensiones, profundidades y brazos | Metros. |
| Alcance radar, distancia y CPA | Millas náuticas. |
| Relojes y funciones de propagación | Segundos. Los horizontes de presentación y TCPA usan minutos. |

Los campos opcionales ausentes significan dato desconocido. Un HDG, COG o SOG
igual a cero es un dato válido y no debe utilizarse para representar ausencia.
El [glosario](glosario.md) desarrolla estas referencias y abreviaturas.

## Errores y diagnósticos

`Status` contiene `code`, `message` y una lista de `Diagnostic`. Su conversión a
`bool` es verdadera sólo cuando `code == ErrorCode::None`. `Result<T>` contiene
`value` y `status`; se debe comprobar antes de usar el valor.

```cpp
const auto result = viewer.addGeoTiff("imagen.tif");
if (!result) {
    // Registrar result.status.code, message y diagnostics; no usar result.value.
} else {
    const enc::OverlayId imageId = result.value;
    // Conservar imageId para gestionar la capa.
}
```

| Código | Interpretación |
| --- | --- |
| `None` | Operación completada. Puede incluir advertencias o diagnósticos por archivo. |
| `InvalidArgument` | Parámetros, configuración o combinación de datos inválidos. |
| `Io` | Error de acceso a archivos o directorios. |
| `Decode` | Datos que no se pudieron interpretar o convertir. |
| `Unsupported` | Función, referencia o entorno no soportados para la operación. |
| `Cancelled` | Cancelación solicitada mediante el mecanismo de la operación. |
| `Graphics` | Error del contexto o de recursos gráficos. |
| `NotFound` | Identificador o recurso inexistente. |

Comprobar también `diagnostics` cuando la operación tiene éxito: una carga parcial
puede informar celdas descartadas. Cada diagnóstico incluye severidad, ruta y
mensaje. Las condiciones operativas se comunican mediante estos tipos;
las excepciones estándar, por ejemplo por falta de memoria, siguen siendo posibles.
El constructor de `ChartStreamer` lanza `std::invalid_argument` ante opciones inválidas.

## Hilos y contexto gráfico

Serializar todas las llamadas a una misma instancia de `Viewer`. Carga, consultas
y configuración funcionan sin contexto gráfico, pero no pueden ejecutarse
simultáneamente con otras operaciones de esa instancia. Los callbacks de progreso
son síncronos en el hilo llamador y no deben reentrar al objeto.

`render()`, `renderSymbolCatalogue()` y `releaseGraphicsResources()` requieren
el contexto gráfico correspondiente activo en su hilo. El SDK valida disponibilidad,
compatibilidad e hilo de uso; la aplicación garantiza que sea el mismo contexto
que posee los recursos. No se ofrece una comprobación portable de identidad.

`ChartStreamer` mantiene su propio trabajador y nunca accede desde él a `Viewer`
ni a OpenGL. Serializar sus métodos públicos y llamar a `poll(viewer)` desde el
hilo que utiliza el visor. Su destructor espera la lectura GDAL en curso.

<a id="tiempo-y-actualizacion"></a>

## Tiempo y actualización

El SDK no tiene un reloj automático. La aplicación decide cuándo y cuánto avanza:

| Operación | Efecto |
| --- | --- |
| `advance(dt)` | Avanza contactos y, si está visible y no pausado, el radar. |
| `advanceContacts(dt)` | Avanza sólo el reloj de contactos, incluida edad, pérdida y parpadeo. |
| `advanceRadar(dt)` | Avanza sólo el reloj visual del radar, sujeto a visibilidad y pausa. |
| `render(target)` | Dibuja el estado actual; no avanza relojes ni posiciones. |

Los intervalos deben ser finitos y no negativos. Se utiliza el intervalo completo;
no hay un recorte implícito a la duración de un cuadro. Usar `advance()` **o** los
dos métodos específicos para cada intervalo, evitando contabilizarlo dos veces.

Avanzar el reloj no integra SOG ni extrapola contactos o buque propio. La aplicación
entrega nuevas posiciones con `upsertContacts()` y `setOwnShipReport()` o
`setOwnShip()`. Las funciones `propagateOwnShip()` y `predictOwnShip()` calculan
resultados por valor sin modificar el estado del visor.

`Contact::timestampSeconds` pertenece al reloj local `contactTime()`, no a UTC.
Los adaptadores deben convertir sus marcas temporales. Los informes propios y
los ecos radar no incorporan un contrato de caducidad automática: su vigencia
permanece bajo control de la aplicación.

## Catálogo

| Operación | Contrato |
| --- | --- |
| `scan(source, options)` | Prepara y sustituye el índice de una carpeta o base `.000`. El recorrido recursivo está activado por defecto. |
| `refresh(options)` | Repite el escaneo de la fuente anterior; no recarga `Viewer`. |
| `cells()` | Referencia a los metadatos de la instantánea actual. |
| `query(bounds)` | Copias de las celdas cuya envolvente intersecta la región WGS84. |
| `saveInventory(path)` | Exporta rutas, edición, actualización, escala, tamaño y cobertura a JSON. |

No se siguen enlaces simbólicos de directorios. Las bases se deduplican por ruta
canónica; dos bases homónimas de carpetas diferentes siguen siendo distintas.
Las actualizaciones se buscan junto a cada base y se ordenan por número.
`CATALOG.031` no se interpreta como celda ni como actualización.

Con `inspectMetadata=true`, GDAL inspecciona DSID y cobertura. Un escaneo exitoso
puede contener entradas ilegibles, señaladas con `readable=false` y diagnósticos.
Con `inspectMetadata=false`, sólo se descubren archivos: `readable=false` y límites
inválidos significan que los metadatos no fueron inspeccionados. `loadFolder()`
utiliza esta modalidad para evitar una doble lectura.

`modifiedTicks` es una marca opaca del reloj de archivos del toolchain para
comparaciones en el mismo entorno, no una fecha UTC portable. El inventario JSON
es informativo; no almacena geometrías ni puede restaurarse como caché.

## Carga y estado de la escena

| Operación | Efecto |
| --- | --- |
| `loadFolder()` | Descubre y carga todas las bases de una carpeta, o una base individual. |
| `loadCatalog()` | Carga las rutas de la instantánea entregada. No retiene una referencia al catálogo. |
| `loadCells()` | Carga las rutas elegidas y deduplica repeticiones. |
| `clearCharts()` | Retira ENC y su selección; conserva cámara, imágenes, sensores y preferencias. |
| `sceneInfo()`, `layers()` | Devuelven estadísticas y copias de las capas de la colección actual. |
| `setLayerVisible()`, `setChartsVisible()` | Modifican la visibilidad sin descargar datos. |

Las cargas directas son síncronas y transaccionales. Con `allowPartial=false`,
valor predeterminado, un fallo conserva la colección anterior. Con `true` se
pueden aceptar celdas válidas con diagnósticos de las restantes. Una selección
sin geometría utilizable no se confirma. `fitView=true` encuadra la colección;
`false` conserva la cámara, sujeto a los automatismos de navegación configurados.

`ProgressCallback` recibe `completed`, `total` y ruta; la notificación final puede
tener una ruta vacía. Devolver `false` cancela entre celdas o antes de la confirmación
final. No se interrumpe GDAL en mitad de una celda.

Sustituir cartas conserva presentación, imágenes, contactos, buque propio y radar,
incluidos los ecos WGS84 recibidos. La carga por región de
[`ChartStreamer`](carga-progresiva.md) conserva también la cámara y permite aplicar
una selección vacía como escena ENC vacía.

## Identificadores y consultas

| Identificador | Validez |
| --- | --- |
| `FeatureId` | Incluye la generación ENC. Caduca al cargar, limpiar o aplicar otra colección, incluso desde `ChartStreamer`. |
| Índice de capa (`LayerInfo::id`) | Pertenece a la colección actual. Renovar después de cada sustitución. |
| `OverlayId` | Persiste hasta retirar la imagen. No se recicla durante la vida del visor. |
| `ContactId` | Cadena estable elegida por la aplicación; independiente de las cartas. |
| `SensorMount::id` | Identifica una instalación dentro de la configuración propia; debe ser único. |

`queryFeatures(region, class, limit)` consulta objetos aunque sus capas estén
ocultas; una región inválida o clase vacía omite ese filtro. El límite inicial es
1000. `pick()` y `pickAll()` consultan lo visible y respetan mosaico, huecos y
filtros. `select()` y `selected()` mantienen una selección ENC independiente de
la selección de contactos.

`FeatureInfo` contiene atributos originales, descripciones interpretadas, símbolo
y evaluación básica de peligro. `position` y `depth` corresponden al primer anclaje
puntual disponible; no representan todas las sondas de un objeto multipunto.
`featureGeometry(id)` devuelve una copia de la geometría horizontal WGS84:

- `points`: puntos.
- `lines`: secuencias de vértices por línea.
- `polygons`: polígonos, cada uno con sus anillos y vértices; el exterior precede a los interiores.

La geometría pública no incluye coordenadas Z. Un ID caducado devuelve `nullopt`
en `feature()` y `featureGeometry()`.

## Cámara y presentación

`resize()` define el tamaño lógico. Cero en una dimensión suspende el renderizado;
los tamaños negativos se rechazan. `Camera` contiene centro, latitud de referencia,
píxeles por grado longitudinal proyectado, proyección y giro horario.
`screenToGeo()` y `geoToScreen()` utilizan ese estado y el tamaño lógico actual.

`fitCharts()`, `fitWorld()`, `fitBounds()` y `fitFeatures()` ajustan la vista.
`viewBounds(marginPixels)` devuelve su envolvente geográfica. `zoomAt()` mantiene
el punto bajo el cursor y `panBy()` utiliza deltas lógicos. El historial, de hasta
100 vistas, se agrupa explícitamente con `rememberView()` al comenzar cada gesto.

`setPresentation()` valida la configuración completa: umbrales de profundidad,
categorías, filtros de escala, símbolos, texto y calibración física. El modo inicial
es `DisplayMode::All`. `setPortrayalRules()` parte de las reglas predeterminadas
en cada llamada; un lote inválido no modifica las anteriores. Ver
[visualización](visualizacion.md) para los parámetros y la evaluación de profundidad.

`describeSymbol()`, `symbolExamples()` y `renderSymbolCatalogue()` permiten inspeccionar
el subconjunto de símbolos. Las funciones descriptivas usan los diccionarios de
GDAL y pueden devolver textos en inglés.

<a id="imagenes-geotiff"></a>

## Imágenes GeoTIFF

`addGeoTiff()` carga una imagen en CPU y devuelve su `OverlayId`. El fallo no
retira otras capas. Se admiten RGB, RGBA, grises, paletas, alfa, máscaras y valores
sin datos. Las bandas no byte se ajustan al rango válido muestreado. Las imágenes
proyectadas, rotadas o con GCP se reproyectan a WGS84 y se reducen a un máximo de
2048 píxeles por lado.

`RasterOptions::manualExtent` aporta cuatro esquinas, desde la superior izquierda
en sentido horario, para una imagen sin georreferencia. Si no hay georreferencia
ni extensión manual se utiliza una región de la vista actual; dimensionar y ubicar
la cámara antes de cargar en ese caso.

`rasters()` devuelve el orden inferior-superior. `setRasterVisible()`,
`setRasterOpacity()`, `moveRaster()`, `scaleRasterAt()` y `resetRaster()` modifican
la presentación en memoria, sin reescribir el archivo. `moveRasterToTop()` cambia
el orden entre imágenes; radar y tráfico siguen encima. `fitRaster()` encuadra su
huella. `removeRaster()` retira la capa y difiere la eliminación GPU.
`addDemoGeoTiff()` es una utilidad que genera, carga y elimina un archivo temporal.

## Datos de navegación y radar

Los contratos especializados se desarrollan en sus guías:

| Módulo | Configuración y entrada | Consultas |
| --- | --- | --- |
| [Buque propio](buque-propio.md) | `configureOwnShip()`, `setOwnShipReport()`, `setOwnShip()` | `ownShipInfo()`, `ownShip()` |
| [Navegación](buque-propio.md#orientacion-y-movimiento) | `configureNavigation()`, `resumeNavigation()` | `navigationInfo()` |
| [Contactos](contactos.md) | `configureContacts()`, `upsertContacts()`, `removeContact()`, `clearContacts()` | `contacts()`, `contact()`, `contactLayerInfo()`, `pickContacts()` |
| [Radar](radar.md) | `configureRadar()`, `setRadarEchoes()`, `enableRadar()` | `radarInfo()` |

Los lotes de contactos y ecos se validan antes de modificar el estado. Un lote de
contactos actualiza los IDs presentes y conserva los demás; un lote radar sustituye
el conjunto completo de ecos. Esta diferencia es relevante al diseñar adaptadores.

## Estado OpenGL y recursos

El renderizador requiere OpenGL de escritorio con compatibilidad. Conserva viewport,
scissor, habilitaciones, colores, mezcla, matrices de proyección/modelo/textura,
programa shader, unidades de textura, sampler 0 cuando está disponible y parámetros
de almacenamiento de píxeles, incluida la PBO de subida. No cambia el framebuffer
enlazado ni intercambia buffers.

La aplicación entrega un framebuffer completo, una región válida y un contexto
sin errores pendientes. No se debe invocar el SDK dentro de una primitiva abierta,
una lista de dibujo o una operación de transform feedback de la aplicación.

Las texturas se crean de forma diferida al dibujar. Retirar una imagen no requiere
contexto: su textura queda pendiente hasta el siguiente renderizado o liberación.
`releaseGraphicsResources()` es idempotente, requiere el contexto propietario activo
y conserva datos CPU. El destructor no llama OpenGL. Ver el
[ciclo de cierre](integracion.md#6-liberar-recursos-y-cerrar).

## Versión

`enc::version()` y las macros `ENC_VERSION_MAJOR`, `ENC_VERSION_MINOR`,
`ENC_VERSION_PATCH` y `ENC_VERSION_STRING` proceden de la versión CMake.
`<enc/version.h>` se genera durante la configuración y se instala con las demás
cabeceras. La [política de compatibilidad](mantenimiento.md#version-y-compatibilidad)
define la selección de paquetes y sus límites de ABI.
