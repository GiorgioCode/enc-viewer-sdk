# Guía de integración

Esta guía lleva desde el enlace de la biblioteca hasta el primer cuadro y define
cómo incorporar el SDK al bucle de una aplicación. Se asume que el proyecto
consumidor dispone de un framework de ventana y puede crear un contexto OpenGL
de compatibilidad. Para probar ese ciclo sin desarrollar una interfaz, usar la
[ventana mínima con GLFW](../examples/minimal/opengl.cpp).

## Dependencias

| Dependencia | Uso |
| --- | --- |
| Compilador C++17 | Biblioteca y consumidor. |
| CMake ≥ 3.16 | Compilación e instalación; presets a partir de 3.21. |
| GDAL ≥ 3.0 con S57 y GEOS | Lectura cartográfica, cobertura y reproyección de imágenes. |
| OpenGL de escritorio y GLU | Renderizado y teselación de polígonos. |
| GLFW ≥ 3.3 | Sólo si se compilan los ejemplos de ventana. |
| EGL/Mesa | Sólo para las pruebas gráficas automatizadas en Linux. |

En Ubuntu/Debian, las dependencias de la biblioteca se instalan con:

```sh
sudo apt install build-essential cmake libgdal-dev libgl1-mesa-dev libglu1-mesa-dev
```

En macOS se utilizan las herramientas de desarrollo de Xcode, GDAL y los frameworks
OpenGL/GLU del sistema. Con Homebrew se pueden instalar `cmake` y `gdal`; añadir
`glfw` para los ejemplos. Solicitar un contexto OpenGL **2.1**: los contextos core
3.2/4.1 de macOS no proporcionan las funciones de compatibilidad usadas por el SDK.
Consultar el estado de plataformas en [alcance](alcance.md).

## 1. Enlazar el SDK

### Desde un prefijo instalado

Compilar e instalar la biblioteca desde la raíz del repositorio:

```sh
cmake -S . -B build/library -DCMAKE_BUILD_TYPE=Release
cmake --build build/library --parallel 2
cmake --install build/library --prefix "$PWD/install"
```

En el `CMakeLists.txt` del consumidor:

```cmake
cmake_minimum_required(VERSION 3.16)
project(mi_aplicacion LANGUAGES CXX)

find_package(EncSDK 0.3 REQUIRED CONFIG)
add_executable(mi_aplicacion main.cpp)
target_link_libraries(mi_aplicacion PRIVATE enc::viewer)
```

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH=/ruta/al/prefijo
cmake --build build --parallel 2
```

`enc::viewer` propaga el requisito de C++17 y resuelve las dependencias de enlace
de la biblioteca estática. El consumidor no necesita acceder a `src/` ni compilar
archivos internos. Si utiliza OpenGL directamente, debe declarar también su propia
dependencia gráfica, como hace el [ejemplo mínimo](../CMakeLists.txt).

### Desde el árbol de fuentes

Como alternativa al paquete instalado:

```cmake
cmake_minimum_required(VERSION 3.16)
project(mi_aplicacion LANGUAGES CXX)

set(ENC_BUILD_EXAMPLES OFF CACHE BOOL "")
set(ENC_BUILD_TOOLS OFF CACHE BOOL "")
set(ENC_BUILD_TESTS OFF CACHE BOOL "")
add_subdirectory(external/enc-viewer-sdk)

add_executable(mi_aplicacion main.cpp)
target_link_libraries(mi_aplicacion PRIVATE enc::viewer)
```

Las tres opciones están desactivadas por defecto. El SDK se compila como biblioteca
estática en ambas modalidades. No descarga dependencias durante la configuración.
El mapa mundial y el atlas de texto se incorporan al binario; los archivos ENC y
GeoTIFF siguen siendo entradas externas. GDAL y los datos que necesite para las
transformaciones deben estar disponibles en el entorno de ejecución.

## 2. Crear la escena y cargar cartas

La carga utiliza CPU y no requiere un contexto gráfico. El siguiente fragmento
se ejecuta durante la inicialización; `viewer` debe conservarse durante la vida
de la escena:

```cpp
#include <enc/enc.h>
#include <stdexcept>

// Política de error del ejemplo; la aplicación puede usar registro o UI en su lugar.
void require(const enc::Status& status) {
    if (!status) {
        throw std::runtime_error(status.message);
    }
}

void initializeScene(enc::Viewer& viewer, const std::filesystem::path& source) {
    require(viewer.resize(1024, 768));
    const auto loaded = viewer.loadFolder(source);
    // Registrar también loaded.diagnostics, incluso si loaded indica éxito.
    require(loaded);
    viewer.setTheme(enc::Theme::Day);
}
```

`loadFolder()` admite una carpeta o una base `.000`. Por defecto carga todas las
bases descubiertas y encuadra la colección. Conservar las actualizaciones `.001`,
`.002`, etc., junto a su base y con el mismo nombre: GDAL las aplica al abrirla.

La carga es transaccional: si falla una celda o se cancela, se conserva la colección
anterior. `LoadOptions::allowPartial=true` permite aceptar sólo las celdas válidas;
los descartes se informan en `diagnostics`. Con `fitView=false` se conserva la cámara.
La [referencia de carga](api.md#carga-y-estado-de-la-escena) explica los demás contratos.

Para seleccionar celdas antes de cargarlas, usar un catálogo:

```cpp
void loadRegion(enc::Viewer& viewer, const std::filesystem::path& source) {
    enc::Catalog catalog;
    require(catalog.scan(source));
    const enc::Bounds region{-72, 42, -70, 43, true};
    const auto cells = catalog.query(region);
    std::vector<std::filesystem::path> paths;
    for (const auto& cell : cells) {
        paths.push_back(cell.path);
    }
    require(viewer.loadCells(paths));
}
```

El catálogo no tiene que permanecer vivo después de `loadCells()` o `loadCatalog()`.
Para colecciones extensas, sustituir la carga directa por
[`ChartStreamer`](carga-progresiva.md). Su trabajador prepara celdas en segundo plano;
la aplicación aplica el resultado mediante `poll(viewer)` antes de renderizar.

## 3. Incorporar el ciclo de renderizado

![Actualización y renderizado desde la aplicación](diagrams/integration-loop.svg)

Con el contexto y el framebuffer ya activos, la aplicación actualiza el tamaño,
entrega los datos pendientes, avanza los relojes y dibuja. Esta función muestra
la parte del ciclo que corresponde al SDK:

```cpp
enc::Status drawMap(enc::Viewer& viewer, int logicalWidth, int logicalHeight,
                    const enc::RenderTarget& target, double elapsedSeconds) {
    if (auto status = viewer.resize(logicalWidth, logicalHeight); !status) {
        return status;
    }
    if (auto status = viewer.advance(elapsedSeconds); !status) {
        return status;
    }
    return viewer.render(target);
}
```

`elapsedSeconds` es un intervalo finito, no negativo, obtenido de un reloj
monotónico. `advance()` actualiza los relojes de contactos y radar; no desplaza
los informes de navegación. El buque sólo cambia de posición al recibir un nuevo
informe. Para relojes independientes, usar `advanceContacts()` y `advanceRadar()`
en lugar de `advance()`; ver [tiempo y actualización](api.md#tiempo-y-actualizacion).

El SDK dibuja en el framebuffer enlazado, incluido un FBO, y conserva el estado
OpenGL cubierto por su contrato. No crea el contexto, no cambia el framebuffer,
no llama a `glClear` ni intercambia buffers. La aplicación configura un destino
completo, dibuja su interfaz y presenta el cuadro. `render()` devuelve un `Status`
que debe comprobarse en cada ciclo; los fallos de contexto no se resuelven repitiendo
la llamada sin corregir su causa.

## 4. Traducir coordenadas y entrada

El mapa tiene un tamaño lógico propio, independiente de paneles y barras. Las
operaciones interactivas utilizan ese sistema; `RenderTarget` utiliza el framebuffer:

| Sistema | Origen | Unidad |
| --- | --- | --- |
| `GeoPoint` | WGS84, orden longitud/latitud | Grados |
| `ScreenPoint`, `resize`, `panBy`, tolerancias | Esquina superior izquierda del mapa | Píxeles lógicos |
| `RenderTarget` | Esquina inferior izquierda del framebuffer | Píxeles físicos |

Ejemplo: una ventana lógica de 1200×800 tiene un panel izquierdo de 300 píxeles y
una barra superior de 40. El mapa mide **900×760**. Con escala HiDPI 2×:

```cpp
require(viewer.resize(900, 760));
const enc::RenderTarget target{600, 0, 1800, 1520};
const enc::ScreenPoint cursor{mouseX - 300, mouseY - 40};
```

`mouseX` y `mouseY` son coordenadas lógicas de la ventana con origen superior
izquierdo. En este ejemplo el mapa llega al borde inferior, por lo que el origen
físico `y` es cero. Para otra disposición, calcularlo como
`framebufferHeight - (mapTop + mapHeight) * scaleY`. Usar la relación real entre
tamaños físico y lógico; no asumir que toda pantalla utiliza escala 2×.

Sólo enviar los eventos que correspondan al mapa:

```cpp
// Al comenzar el gesto, una sola vez:
viewer.rememberView();
require(viewer.zoomAt(cursor, 1.2)); // Factor > 1: acercar.
require(viewer.panBy(deltaX, deltaY));

const auto hit = viewer.pick(cursor);
require(viewer.select(hit ? std::optional<enc::FeatureId>(hit->id) : std::nullopt));
```

`pickAll()` permite recorrer objetos superpuestos. `pickContacts()` consulta
contactos, con identificadores independientes. En seguimiento o movimiento
verdadero, `panBy()` suspende el traslado automático hasta `resumeNavigation()`.

## 5. Añadir datos y capas

Incorporar cada fuente mediante su contrato público:

| Datos | Entrada al SDK | Guía |
| --- | --- | --- |
| Imagen | `addGeoTiff(path, options)` | [Imágenes y recursos](api.md#imagenes-geotiff) |
| Posición propia ya referida al CCRP | `setOwnShip(ship)` | [Buque propio](buque-propio.md) |
| Posición o velocidad medidas en una antena | `configureOwnShip()` y `setOwnShipReport()` | [Compensación](buque-propio.md#compensacion-de-sensores) |
| Contactos AIS/radar seguidos | `upsertContacts(reports)` | [Contactos](contactos.md) |
| Ecos radar georreferenciados | `configureRadar()` y `setRadarEchoes()` | [Radar](radar.md) |

El orden de composición es **mundo → ENC → GeoTIFF → radar → contactos → buque propio**.
Los controles de interfaz se dibujan desde la aplicación. Cargar otras cartas no
elimina las imágenes ni los informes de sensores.

Los adaptadores de equipos pueden recibir datos en otros hilos, pero deben
encolarlos para su aplicación serializada a `Viewer`. El SDK no implementa sockets,
NMEA, decodificación AIS, seguimiento radar ni fusión de sensores. Los generadores
de `examples/common` son sustitutos de esos adaptadores para las demostraciones.

## 6. Liberar recursos y cerrar

![Propiedad de datos y recursos gráficos](diagrams/lifecycle.svg)

Cada `Viewer` que haya renderizado utiliza un contexto gráfico a la vez. Sus
llamadas no son concurrentes. El orden de cierre recomendado es:

1. Detener la entrega de datos y destruir `ChartStreamer`, si existe. Su destructor
   espera a que termine la lectura GDAL en curso.
2. Activar el contexto que posee los recursos del visor.
3. Llamar a `releaseGraphicsResources()` y comprobar su resultado.
4. Destruir el visor y después la ventana/contexto, o conservar el visor sólo con datos CPU.

El destructor de `Viewer` no ejecuta OpenGL. La liberación explícita retira también
texturas pendientes de imágenes ya eliminadas y el atlas de etiquetas. Conserva
los datos CPU para reconstruir los recursos en un contexto nuevo. Antes de cambiar
de contexto se debe liberar en el anterior; el SDK no comprueba de forma portable
la identidad del contexto.

## Criterios de aceptación de la integración

Antes de añadir funcionalidad de aplicación, comprobar que el consumidor:

- Compila con cabeceras públicas y `enc::viewer`, sin rutas privadas.
- Carga una base y sus actualizaciones, y registra los diagnósticos.
- Mantiene alineados mapa, mouse y framebuffer al redimensionar y cambiar de escala HiDPI.
- Aplica datos y avanza cada reloj una sola vez por intervalo.
- Libera recursos con el contexto correcto antes de destruirlo.

La [guía de diagnóstico](diagnostico.md) relaciona los síntomas habituales con
comprobaciones concretas. La [referencia de API](api.md) completa los contratos
de propiedad, invalidación y errores.
