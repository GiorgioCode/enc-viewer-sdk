# Integración del paquete instalado

ENC Viewer SDK 0.3 se distribuye como biblioteca estática C++17 con cabeceras
públicas y configuración CMake. Esta guía acompaña el paquete y permite consumirlo
sin disponer del árbol de fuentes.

## Requisitos del consumidor

Se requieren CMake ≥ 3.16, un compilador C++17 compatible con el binario, GDAL ≥ 3.0
con controlador S57 y soporte GEOS, OpenGL de escritorio y GLU. Para renderizar,
la aplicación proporciona un contexto OpenGL ≥ 2.1 con funcionalidad de compatibilidad.
OpenGL ES y los perfiles core no están soportados.

El paquete no incluye ni instala esas dependencias nativas. GLFW, ImGui y EGL no
son dependencias del SDK instalado. El mapa mundial y el atlas de etiquetas están
incorporados en la biblioteca; las cartas y los GeoTIFF se proporcionan mediante rutas.
GDAL y sus datos auxiliares deben estar disponibles en ejecución.

## Configurar CMake

Crear un proyecto consumidor con este `CMakeLists.txt`:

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

El prefijo contiene `include/enc`, la biblioteca y `lib/cmake/EncSDK` o su directorio
equivalente de instalación. El target exportado propaga C++17 y las dependencias
de enlace. No agregar rutas privadas ni archivos de implementación al consumidor.
Si la aplicación invoca OpenGL directamente, debe declarar su propia dependencia
gráfica además de `enc::viewer`.

## Integrar el ciclo de vida

Incluir `<enc/enc.h>` y conservar una instancia `enc::Viewer` por escena:

1. Dimensionar el mapa en píxeles lógicos con `resize()` y cargar una carpeta o
   base `.000` con `loadFolder()`. La lectura no necesita contexto gráfico.
2. En el hilo de renderizado, activar el contexto y framebuffer propios, entregar
   datos pendientes y avanzar los relojes mediante `advance(dt)`.
3. Llamar a `render({x, y, width, height})` con una región en píxeles físicos y origen
   inferior izquierdo. El SDK no limpia ni presenta los buffers.
4. Antes de destruir o reemplazar el contexto, ejecutar `releaseGraphicsResources()`
   con el contexto propietario activo. El destructor del visor no llama OpenGL.

Comprobar cada `Status` o `Result<T>` y registrar sus diagnósticos. Serializar las
llamadas a una misma instancia. El avance de reloj no extrapola posiciones: los
adaptadores entregan nuevos informes propios, contactos y ecos.

## Datos de navegación

`configureOwnShip()` define geometría, CCRP e instalación de sensores;
`setOwnShipReport()` recibe referencias explícitas de posición y velocidad.
`upsertContacts()` actualiza contactos por IDs estables y `setRadarEchoes()` sustituye
el conjunto radar WGS84. El SDK no recibe protocolos ni genera mediciones.

`ChartStreamer` ofrece lectura por región con caché RAM. Su trabajador no toca el
visor: la aplicación llama a `poll(viewer)` desde su propio hilo. Cada sustitución
ENC invalida IDs de objetos y capas; conserva imágenes y datos de navegación.

## Documentación y redistribución

El [repositorio de ENC Viewer SDK](https://github.com/GiorgioCode/enc-viewer-sdk)
contiene la guía de integración, referencia de API, diagnóstico y ejemplos completos.
La documentación de cada distribución debe corresponder a su versión del SDK.

La selección CMake acepta versiones de la misma serie menor; no garantiza ABI
entre toolchains o dependencias. Verificar sistema, arquitectura y compilador antes
de utilizar un binario precompilado.

El código propio usa MIT. Este directorio conserva `LICENSE`,
`THIRD_PARTY_NOTICES.md`, `WORLD-PROVENANCE.md`, `FONT-LICENSE.txt`,
`MILSYMBOL-LICENSE.txt` y `MILITARY-PROVENANCE.md`. Mantener esos
avisos al redistribuir los recursos incorporados. La presentación náutica es un
subconjunto propio y no constituye una certificación ECDIS.
