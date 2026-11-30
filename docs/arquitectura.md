# Arquitectura

El SDK concentra datos y presentación en una biblioteca estática. La aplicación
conserva la propiedad de su interfaz, contexto y fuentes de navegación. Esta
separación permite utilizar la misma API en un visor, un simulador o una aplicación
con adaptadores de equipos reales.

## Límites y dependencias

![Aplicación, SDK y dependencias nativas](diagrams/architecture.svg)

`enc::viewer` contiene lectura, consultas, cámara, reglas de presentación,
compensación de referencias y renderizado. No contiene ventana, eventos de
framework, transporte de sensores ni generadores de mediciones. Sus cabeceras
públicas utilizan tipos C++ sin exponer GDAL, OpenGL o interfaces privadas.
`Viewer::Impl` mantiene ocultas las estructuras internas.

La dependencia de GLU no implica que la lectura requiera un contexto: la
teselación de polígonos se realiza en CPU. OpenGL se utiliza al renderizar y
administrar texturas. `initialize()` registra los controladores GDAL una vez por
proceso y no destruye el registro global al finalizar una instancia.

## Flujo de datos cartográficos

![Catálogo y carga transaccional](diagrams/loading.svg)

`Catalog` mantiene un índice de archivos y metadatos. `Viewer` mantiene la colección
decodificada que se representa. Sus ciclos de vida son independientes: se puede
indexar una carpeta completa y cargar sólo una selección de sus rutas.

Durante la lectura, GDAL conserva la propiedad de sus objetos; el SDK copia las
geometrías, atributos y profundidades. La preparación incluye teselación GLU,
coberturas, asociación de ayudas e índices de consulta. Los polígonos conservan
anillos y huecos para dibujo y selección.

La carga directa prepara una colección candidata y sólo sustituye la anterior al
completar la operación según su política estricta o parcial. Cancelar no publica
una colección a medio leer. La sustitución renueva la generación de identificadores
ENC y conserva las capas e informes independientes.

## Carga por región

![Trabajador, revisiones y caché](diagrams/streaming.svg)

`ChartStreamer` copia el catálogo y prepara celdas en su trabajador CPU. La caché
LRU reutiliza celdas decodificadas cuya firma de archivos sigue vigente. Cada
solicitud tiene una revisión; los trabajos superados no se aplican a la escena.

`poll(viewer)` se llama desde el hilo de la aplicación y aplica la revisión vigente.
El trabajador nunca muta `Viewer`. Esto evita compartir acceso al visor con el
renderizado, pero no convierte sus métodos en una API concurrente. La aplicación
sigue serializando llamadas. Ver [carga progresiva](carga-progresiva.md).

## Navegación y fuentes externas

Los informes entran por tres contratos: `setOwnShipReport()`, `upsertContacts()`
y `setRadarEchoes()`. La resolución propia transforma referencias de antena a CCRP;
la evaluación de contactos utiliza ese estado resuelto para magnitudes relativas.
Las consultas devuelven copias para construir la interfaz sin acceder a estructuras privadas.

Los relojes de contactos y radar son explícitos y pueden avanzar por separado.
Los informes no se trasladan durante el renderizado. Un adaptador real entrega
nuevas posiciones; el simulador integra su modelo y entrega informes equivalentes.
Los generadores de `examples/common` no se compilan en el target de biblioteca.

## Composición gráfica

![Etapas de un cuadro](diagrams/rendering.svg)

El orden es **mundo → ENC → imágenes, de inferior a superior → radar → contactos →
buque propio**. La interfaz se dibuja desde la aplicación después del mapa.
Ocultar ENC no elimina las otras capas. La geometría geográfica se conserva en
WGS84 y la cámara aplica proyección, giro y normalización del antimeridiano.

El mosaico decide qué cobertura y escala predominan. Reglas, categorías,
SCAMIN/SCAMAX y evaluación básica de profundidad se comparten entre dibujo y
consulta visible. La distribución de texto reserva símbolos y asigna posiciones
a las etiquetas; el atlas UTF-8 se incorpora al binario.

El destino físico determina viewport y recorte; las operaciones interactivas
usan el mapa lógico. Un guardado de estado OpenGL permite devolver el control a
la aplicación tras cada cuadro. Los requisitos y exclusiones de ese contrato se
detallan en [API](api.md#estado-opengl-y-recursos).

## Recursos y ciclo de vida

![Datos CPU, texturas y contexto](diagrams/lifecycle.svg)

Las imágenes conservan RGBA en CPU. La primera visualización crea texturas; retirar
una capa difiere su eliminación GPU hasta un renderizado o liberación explícita.
Los atlas de texto y simbología militar comparten el mismo ciclo. `releaseGraphicsResources()` libera con el
contexto propietario activo y conserva los datos para una futura reconstrucción.
El destructor de `Viewer` no ejecuta OpenGL.

No hay ventana global ni reloj automático. El cambio de paleta durante el dibujo
es local al hilo y se restaura al terminar. La aplicación administra contexto,
framebuffer y presentación de buffers durante todo el ciclo.

<a id="organización"></a>

## Mapa del código

| Área | Archivos principales |
| --- | --- |
| API pública | `include/enc/{types,catalog,viewer,streaming,contacts,ownship,portrayal,symbols}.h` |
| Versión y paquete | `CMakeLists.txt`, `cmake/version.h.in`, `cmake/EncSDKConfig.cmake.in` |
| Índice y lectura | `src/catalog.cpp`, `src/runtime.cpp`, `src/detail/chart_reader.*` |
| Escena y consultas | `src/viewer.cpp`, `src/viewer_impl.h`, `src/detail/spatial_index.*`, `src/detail/picking.*` |
| Geometría y cámara | `src/detail/geometry.*`, `src/detail/camera.*` |
| Presentación y mosaico | `src/portrayal.cpp`, `src/navigation.cpp`, `src/detail/{mosaic,chart_style,nautical_symbols}.*` |
| Carga progresiva | `src/streaming.cpp` |
| Buque y tráfico | `src/ownship.cpp`, `src/contacts.cpp`, `src/detail/{ownship_renderer,contact_renderer,contact_state}.*` |
| Simbología militar naval | `include/enc/military.h`, `src/military.cpp`, `src/detail/military_{symbols,renderer}.*`, catálogo generado y `assets/military` |
| Imágenes y radar | `src/overlays.cpp`, `src/detail/{raster_overlay,radar_overlay,overlay_renderer}.*` |
| Composición y texto | `src/render.cpp`, `src/detail/{chart_renderer,text_renderer,display_theme,render_primitives}.*` |
| Consumidores y simulación | `examples/minimal`, `examples/advanced`, `examples/viewer`, `examples/simulator`, `examples/common` |
| Validación y recursos | `tests`, `tools`, `assets`, `sample-charts` |

## Puntos de extensión

Para modificar color, prioridad o categoría de una clase, preferir
`setPortrayalRules()`. Un símbolo nuevo requiere ampliar el decodificador/dibujante,
agregar un ejemplo consultable y comprobar interpretación y renderizado.

Para integrar otro equipo o transporte, implementar un adaptador en la aplicación.
Debe producir informes públicos con referencias y tiempo coherentes; no incorporar
protocolos o correlación de sensores al renderizador. Un framework de ventana
alternativo reemplaza GLFW conservando el ciclo de contexto, tamaño, datos,
renderizado y liberación.

Para cambiar lectura, proyección o caché, revisar los contratos de carga e
invalidación antes de modificar la implementación. La
[guía de validación](validacion.md) indica qué pruebas cubren cada área.

## Diagramas editables

Los diagramas de flujo se versionan como SVG y PlantUML en `docs/diagrams`. El
esquema de instalación del buque es un SVG editable directamente. Con PlantUML
y Graphviz instalados, regenerar desde la raíz:

```sh
JAVA_TOOL_OPTIONS=-Djava.awt.headless=true plantuml -charset UTF-8 -tsvg docs/diagrams/*.puml
```

CMake también ofrece `enc-diagrams` si detectó PlantUML durante la configuración:
`cmake --build build/dev --target enc-diagrams`. Mantener fuente y SVG sincronizados.
