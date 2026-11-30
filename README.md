# ENC Viewer SDK

[![CI](https://github.com/GiorgioCode/enc-viewer-sdk/actions/workflows/ci.yml/badge.svg)](https://github.com/GiorgioCode/enc-viewer-sdk/actions/workflows/ci.yml)
[![Licencia: MIT](https://img.shields.io/badge/Licencia-MIT-blue.svg)](LICENSE)

Biblioteca C++17 para incorporar cartas náuticas **ENC S-57**, imágenes GeoTIFF,
ecos radar, contactos AIS/radar y buque propio a una aplicación con OpenGL.
Se integra mediante el target CMake **`enc::viewer`** y la cabecera **`<enc/enc.h>`**.

La aplicación controla la ventana, el contexto gráfico, los eventos y las fuentes
de datos. El SDK resuelve la lectura cartográfica, las consultas espaciales, la
presentación y la composición de capas. La API pública no expone tipos de GDAL,
OpenGL, GLFW ni ImGui.

**Versión actual: 0.3.0.** La API se encuentra en desarrollo; las condiciones de
compatibilidad y las limitaciones técnicas se detallan en [alcance](docs/alcance.md).
La presentación implementa un subconjunto propio de simbología náutica. El SDK
no es un ECDIS certificado ni una implementación completa de IHO S-52.

## Empezar

1. Revisar [requisitos y alcance](docs/alcance.md).
2. Seguir la [guía de integración](docs/integracion.md) para compilar, cargar una
   carta y dibujar el primer cuadro.
3. Consultar los [contratos de la API](docs/api.md) antes de integrar datos en vivo,
   tareas en segundo plano o varios contextos gráficos.

El [índice de documentación](docs/README.md) organiza las guías por tarea. Para
actualizar una integración existente, consultar [migración a 0.3](docs/version-0.3.md).

## Capacidades

| Área | Funciones |
| --- | --- |
| Cartografía | Índice de celdas `.000`, metadatos y cobertura; aplicación de actualizaciones mediante GDAL; carga transaccional y consultas de atributos y geometrías. |
| Presentación | Mosaico por cobertura y escala, categorías, SCAMIN/SCAMAX, reglas por clase, profundidades, etiquetas UTF-8 y temas día/noche. |
| Cámara | Proyección local o Mercator, giro, antimeridiano, zoom al cursor, historial y consultas bajo el cursor. |
| Colecciones grandes | Carga por región en un trabajador CPU y caché LRU de celdas decodificadas. |
| Capas | Imágenes GeoTIFF con transparencia y ajuste de colocación; PPI con ecos WGS84 aportados por la aplicación. |
| Tráfico | Contactos AIS/radar/asociados, estados, selección, vectores, historial y evaluación local de CPA/TCPA. |
| Simbología militar | Perfiles navales APP-6(D) y MIL-STD-2525D, clasificación independiente del sensor, SIDC y [catálogo visual de 51 entidades](docs/catalogo-militar.md). |
| Buque propio | Eslora y manga, CCRP, compensación de sensores, norte/proa arriba, seguimiento, movimiento verdadero y predicción cinemática. |
| Integración gráfica | Renderizado en una región del framebuffer de la aplicación, HiDPI, conservación del estado OpenGL y liberación explícita de recursos. |

| Cartografía diurna | Cartografía nocturna |
| --- | --- |
| ![Carta diurna](docs/images/day-charts.png) | ![Carta nocturna](docs/images/night-charts.png) |

## Compilar la biblioteca

Se requieren C++17, CMake ≥ 3.16, GDAL ≥ 3.0 con S57 y GEOS, OpenGL de escritorio
y GLU. Para renderizar, la aplicación debe proporcionar un contexto OpenGL ≥ 2.1
con funcionalidad de compatibilidad. GLFW y EGL son dependencias opcionales de
los ejemplos y las pruebas, respectivamente.

En Ubuntu/Debian:

```sh
sudo apt install build-essential cmake libgdal-dev libgl1-mesa-dev libglu1-mesa-dev
git clone https://github.com/GiorgioCode/enc-viewer-sdk.git
cd enc-viewer-sdk
cmake -S . -B build/library -DCMAKE_BUILD_TYPE=Release
cmake --build build/library --parallel 2
cmake --install build/library --prefix "$PWD/install"
```

En macOS, instalar las herramientas de desarrollo de Xcode y GDAL; los ejemplos
requieren además GLFW. La [guía de integración](docs/integracion.md#dependencias)
explica las diferencias entre plataformas.

En el proyecto consumidor:

```cmake
cmake_minimum_required(VERSION 3.16)
project(mi_aplicacion LANGUAGES CXX)

find_package(EncSDK 0.3 REQUIRED CONFIG)
add_executable(mi_aplicacion main.cpp)
target_link_libraries(mi_aplicacion PRIVATE enc::viewer)
```

Configurar con `-DCMAKE_PREFIX_PATH=/ruta/al/prefijo`. También se admite
`add_subdirectory`; ambas alternativas se describen en la
[guía de integración](docs/integracion.md). El mapa mundial y los atlas de texto y simbología militar
se incorporan al binario. Las cartas y las imágenes se suministran como archivos externos.

## Ejemplos

Los ejemplos son aplicaciones consumidoras de la API pública. Incluyen desde un
indexador sin ventana hasta un simulador con controles gráficos. Sus generadores
de sensores se compilan en los ejecutables y quedan fuera del SDK instalable.

Con CMake ≥ 3.21 y las dependencias de desarrollo:

```sh
# Ubuntu/Debian: dependencias adicionales para ejemplos y pruebas gráficas.
sudo apt install libglfw3-dev libegl1-mesa-dev python3
cmake --preset dev
cmake --build --preset dev

# En macOS, configurar dev con -DENC_BUILD_RENDER_TESTS=OFF para omitir EGL.
```

| Ejemplo | Ejecutable desde la raíz del repositorio | Propósito |
| --- | --- | --- |
| [Indexador](examples/minimal/index.cpp) | `./build/dev/enc-index ./sample-charts ./build/dev/inventory.json` | Consultar y cargar celdas sin contexto gráfico. |
| [Ventana mínima](examples/minimal/opengl.cpp) | `./build/dev/enc-minimal ./sample-charts` | Estudiar el ciclo de vida de una integración gráfica. |
| [Integración avanzada](examples/advanced/README.md) | `./build/dev/examples/advanced/enc-showcase ./sample-charts` | Combinar carga progresiva, presentación y tráfico en un consumidor compacto. |
| [Visor](examples/viewer/README.md) | `./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --contacts --streaming --radar --demo-tiff` | Inspeccionar cartas, atributos y capas desde una interfaz de escritorio. |
| [Simulador](examples/simulator/README.md) | `./build/dev/examples/simulator/enc-simulator ./sample-charts --run` | Explorar gobierno, sensores, movimiento y predicción del buque propio. |

![Simulador: controles de gobierno y movimiento verdadero](docs/images/simulator-controls.png)

## Arquitectura

![Límites entre aplicación, API e implementación](docs/diagrams/architecture.svg)

| Componente | Responsabilidad |
| --- | --- |
| `enc::Catalog` | Descubrir celdas, inspeccionar metadatos y consultar cobertura. |
| `enc::Viewer` | Mantener la escena, gestionar cámara y capas, consultar objetos y renderizar. |
| `enc::ChartStreamer` | Preparar celdas por región en segundo plano y aplicar el resultado desde el hilo de la aplicación. |
| Aplicación | Gestionar contexto, interfaz, reloj, transporte de sensores y entrega de informes. |

La biblioteca recibe posiciones y ecos; la adquisición, el seguimiento de blancos,
la asociación de fuentes y la simulación pertenecen a la aplicación. La
[arquitectura](docs/arquitectura.md) explica las dependencias y el ciclo de datos.

## Desarrollo y distribución

```sh
ctest --preset dev
python3 tools/check_repository.py
python3 tools/format_cpp.py --check --executable clang-format-18
```

El perfil `cpu` permite validar sin GLFW ni EGL. La
[guía de validación](docs/validacion.md) distingue las pruebas de CPU, las gráficas
con EGL/Mesa y los recorridos de interfaz. La [CI](.github/workflows/ci.yml)
contiene la matriz Linux con GCC y Clang; consultar sus resultados para cada commit.

- [Contribuir](CONTRIBUTING.md): convenciones y revisión de cambios.
- [Mantenimiento](docs/mantenimiento.md): perfiles, compatibilidad y paquetes.
- [Registro de cambios](CHANGELOG.md) y [seguridad](SECURITY.md).

## Licencia y datos

El código y la documentación propios se distribuyen bajo [MIT](LICENSE).
Los recursos y componentes de terceros conservan sus licencias y avisos:
[mapa mundial y atlas](assets/README.md), [cartas de ejemplo](sample-charts/README.md)
y [avisos de terceros](THIRD_PARTY_NOTICES.md).
