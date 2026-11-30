# Ejemplo avanzado: enc-showcase

`enc-showcase` combina carga progresiva, mosaico, proyecciones, reglas, imágenes,
radar y contactos en un consumidor compacto de la API pública. La integración se
concentra en [main.cpp](main.cpp). Es un ejemplo de programación con controles de
teclado; para explorar buque propio con mandos gráficos, usar el
[simulador](../simulator/README.md).

## Compilar y ejecutar

Con las dependencias del SDK y GLFW instaladas, desde la raíz:

```sh
cmake --preset dev
cmake --build --preset dev
./build/dev/examples/advanced/enc-showcase ./sample-charts
```

En macOS, añadir `-DENC_BUILD_RENDER_TESTS=OFF` al configurar `dev`. El programa
acepta una carpeta o una base `.000`; sin argumento busca `sample-charts` en el
directorio de trabajo. No necesita conexiones de sensores: imágenes de demostración,
tráfico y ecos se generan localmente.

## Recorrido del código

| Área | API utilizada | Aspecto de integración |
| --- | --- | --- |
| Catálogo y región | `Catalog`, `ChartStreamer::requestView()`, `poll()` | Solicitar datos y aplicar revisiones sin compartir el visor con el trabajador. |
| Presentación | `Presentation`, `setPortrayalRules()` | Configurar detalle y regla de ejemplo para `COALNE`. |
| Cámara y consulta | `Camera`, `pickAll()`, historial | Traducir entrada y consultar objetos superpuestos. |
| Capas | `addDemoGeoTiff()`, `configureRadar()`, `setRadarEchoes()` | Componer imágenes y datos radar externos. |
| Tráfico | `upsertContacts()`, selección y reconocimiento | Entregar informes, consultar estados y configurar vectores. |
| Cierre | Destructor del cargador, `releaseGraphicsResources()` | Esperar al trabajador y liberar GPU con contexto activo. |

Al aplicar otra colección se renuevan los IDs ENC. Los contactos y ecos son
independientes y permanecen disponibles. Los generadores compartidos
[`contact_scenario.cpp`](../common/contact_scenario.cpp) y
[`radar_scenario.cpp`](../common/radar_scenario.cpp) pertenecen al ejecutable;
no amplían la biblioteca con fuentes de sensores.

## Controles

| Entrada | Acción |
| --- | --- |
| Arrastre izquierdo / rueda | Desplazar / zoom alrededor del cursor. |
| Clic / Ctrl+clic | Seleccionar contacto u objeto / recorrer objetos ENC superpuestos. |
| `Q` / `E` | Girar el mapa. |
| `M` | Alternar Mercator y proyección local. |
| `H` / `Y` | Vista anterior / siguiente. |
| `D` | Recorrer categorías Base, Standard y All. |
| `N` | Alternar día/noche. |
| `F6` | Preferir nombres nacionales. |
| `F7` | Alternar contactos náuticos, APP-6(D) y MIL-STD-2525D. |
| `F8` / `F9` | Reducir/aumentar el tamaño de etiquetas. |
| `B` / `S` | Visibilidad de contactos / de AIS dormidos. |
| `U` | Alternar vectores verdaderos/relativos. |
| `A` | Elegir presentación AIS/radar de asociados. |
| `G` | Reconocer el contacto seleccionado. |
| `I` / `R` | Visibilidad de imagen / PPI. |
| `F` | Encuadrar las cartas; con escena vacía, utilizar la primera celda del catálogo. |
| `Esc` | Cerrar. |

## Verificación y consumo independiente

Para ejecutar unos cuadros y guardar una captura:

```sh
./build/dev/examples/advanced/enc-showcase ./sample-charts \
  --smoke-frames 4 --screenshot ./build/dev/showcase.ppm
```

Para compilar con el paquete instalado, sin enlazar fuentes privadas del SDK:

```sh
cmake -S examples/advanced -B build/showcase-consumer \
  -DCMAKE_PREFIX_PATH=/ruta/al/prefijo
cmake --build build/showcase-consumer --parallel 2
./build/showcase-consumer/enc-showcase ./sample-charts
```

Conservar el directorio hermano `examples/common` si se traslada este ejemplo.
Los contratos se desarrollan en [carga progresiva](../../docs/carga-progresiva.md),
[presentación](../../docs/visualizacion.md), [radar](../../docs/radar.md) y
[contactos](../../docs/contactos.md). El [visor](../viewer/README.md) muestra una
organización de aplicación con paneles y módulos separados.
