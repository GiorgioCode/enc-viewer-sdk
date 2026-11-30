# Validación

El repositorio separa pruebas de datos y algoritmos, pruebas de renderizado y
comprobaciones de aplicaciones consumidoras. Esta guía permite reproducirlas y
entender qué evidencia aporta cada una. Ejecutar los comandos desde la raíz.

## Elegir el entorno

| Entorno | Configuración | Cobertura |
| --- | --- | --- |
| Linux con dependencias completas | `cmake --preset dev` | CPU, integración y renderizado EGL/Mesa; ejemplos GLFW compilados. |
| macOS con GLFW | `cmake --preset dev -DENC_BUILD_RENDER_TESTS=OFF` | CPU e integración; ejemplos nativos para inspección y recorrido de UI. |
| Sin GLFW ni EGL | `cmake --preset cpu` | Datos, algoritmos, cabeceras y consumidores; sin pruebas gráficas. |

Después de configurar `dev`:

```sh
cmake --build --preset dev
ctest --preset dev
python3 tools/check_repository.py
python3 tools/format_cpp.py --check --executable clang-format-18
```

Para el entorno CPU, usar `cmake --build --preset cpu` y `ctest --preset cpu`.
Los presets requieren CMake ≥ 3.21. Con CMake ≥ 3.16 se pueden establecer las mismas
opciones directamente, por ejemplo:

```sh
cmake -S . -B build/check -DENC_BUILD_TESTS=ON -DENC_BUILD_RENDER_TESTS=OFF
cmake --build build/check --parallel 2
cmake -E chdir build/check ctest --output-on-failure
```

El comando con `cmake -E chdir` evita depender de `ctest --test-dir`, disponible
a partir de CMake 3.20; ver el [manual de CTest](https://cmake.org/cmake/help/latest/manual/ctest.1.html).

Desactivar EGL excluye las pruebas de renderizado; un resultado satisfactorio en
ese entorno no implica que se hayan ejecutado. Los ejemplos GLFW necesitan una
sesión gráfica o Xvfb y se comprueban por separado de CTest.

## Contratos comprobados

| Prueba | Área principal |
| --- | --- |
| `enc-cpu` | Catálogo, metadatos, actualizaciones, inventario, cancelación, carga estricta/parcial, cámara, consulta, IDs, geometría pública e imágenes sin contexto. |
| `enc-advanced` | Proyección, giro, antimeridiano, historial, presentación, reglas y carga progresiva: revisiones, caché, cancelación y regiones vacías. |
| `enc-navigation` | Selección con giro, antimeridiano y símbolos ampliados; encuadre de imágenes próximas a ±180°. |
| `enc-geometry` | Teselación, área y conservación de huecos sin contexto gráfico. |
| `enc-contacts` | Validación de lotes, estados, reloj, CPA/TCPA, reconocimiento, filtros, historial y pérdida/recuperación. |
| `enc-military` | Las 1.428 combinaciones navales, SIDC, respaldo, validación y separación de afiliación, fuente y peligro. |
| `enc-military-render` | Representación de las 1.428 combinaciones, colores, anclaje, iconos, avisos, noche y reconstrucción GPU; requiere EGL. |
| `enc-ownship` | Instalación, resolución al CCRP, componente angular, predicción y modos de navegación. |
| `enc-simulator-clock` | Desplazamiento de 51.44 m en 10 s a 10 kn, movimiento en pantalla, relojes independientes y ruido externo al SDK. |
| `enc-render` | Capas, formatos y reproyección TIFF, alfa, tema, radar con ecos suministrados e HiDPI; requiere EGL. |
| `enc-presentation` | Mosaico, cobertura y huecos, reglas, texto, símbolos, estados de tráfico y reconstrucción del atlas; requiere EGL. |
| `enc-package` | Instalación, traslado del prefijo y consumidor compilado con `find_package(EncSDK)`. |
| `enc-subproject` | Consumidor con `add_subdirectory` y configuración predeterminada de biblioteca. |
| `enc-headers` | Compilación individual de cabeceras públicas sin rutas privadas de GDAL/OpenGL/GLFW. |
| `enc-repository` | Enlaces de documentos, encabezados y separación de dependencias entre API, SDK y ejemplos. |

Las comprobaciones `enc-headers` y `enc-repository` se registran cuando hay Python 3
y el compilador no es MSVC. El número total de pruebas depende de las opciones y
herramientas disponibles; consultar `ctest --test-dir build/dev -N` para la configuración actual.

## Pruebas gráficas

EGL permite ejecutar las pruebas del renderizador sin una sesión de escritorio.
CTest configura `LIBGL_ALWAYS_SOFTWARE=1` para usar Mesa por software. No sustituye
la validación del controlador y contexto reales de una aplicación consumidora.

Además de imágenes, las pruebas comprueban coexistencia con un FBO, viewport,
scissor, máscaras de color, mezcla, shader, matrices/unidades de textura, PBO y
parámetros de subida. Verifican restauración de estado y recorte al destino.
Cuando el controlador permite crear un contexto core 3.3, se verifica su rechazo
antes de invocar funciones incompatibles.

Las comparaciones de cuadros admiten hasta 0.02 % de píxeles distintos por la
rasterización de bordes. Otras propiedades, como cámara, reloj, color de referencia
y estado OpenGL, se comprueban directamente. Las capturas no son ensayos de
conformidad OMI/IHO.

## Verificar aplicaciones consumidoras

En macOS, con ejemplos y pruebas compilados pero EGL desactivado, se construye
también una variante manual de la prueba gráfica naval que usa GLFW:

```sh
./build/dev/tests/enc-military-render-test ./build/dev/tests/military-captures
```

Requiere una sesión gráfica. Verifica los mismos símbolos y contratos; no se
añade automáticamente a CTest cuando se desactiva `ENC_BUILD_RENDER_TESTS`.
Para comprobar catálogo y atlas contra sus fuentes, con las herramientas de
regeneración indicadas en [procedencia](../assets/military/README.md):

```sh
python3 tools/generate_military_catalogue.py --check
```

Las láminas de [cada símbolo naval](catalogo-militar.md) se generan junto al atlas.

Con una sesión gráfica, ejecutar comprobaciones de pocos cuadros:

```sh
./build/dev/examples/advanced/enc-showcase ./sample-charts \
  --smoke-frames 4 --screenshot ./build/dev/showcase.ppm
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts \
  --contacts --streaming --radar --demo-tiff --night \
  --smoke-frames 4 --screenshot ./build/dev/viewer.ppm
./build/dev/examples/simulator/enc-simulator ./sample-charts \
  --ui-test --screenshot ./build/dev/simulator-ui.ppm
```

`--ui-test` entrega eventos de mouse a los controles reales de ImGui y comprueba
el estado resultante. Recorre gobierno, fuentes de posición, antenas, ruido,
visibilidad, modos de navegación y predicción. No requiere hardware de sensores.
En Linux sin escritorio, anteponer `xvfb-run -a` a cada ejecutable.

Para verificar un consumidor independiente:

```sh
cmake --install build/dev --prefix "$PWD/install"
cmake -S examples/simulator -B build/simulator-consumer \
  -DCMAKE_PREFIX_PATH="$PWD/install"
cmake --build build/simulator-consumer --parallel 2
./build/simulator-consumer/enc-simulator "$PWD/sample-charts"
```

La [CI](../.github/workflows/ci.yml) define estas comprobaciones con GCC y Clang
y conserva capturas, paquetes e informes. Consultar la ejecución del commit que
se va a distribuir; la existencia del workflow no demuestra su resultado.

## Capturas del renderizador

Las pruebas EGL escriben PPM en `build/dev/tests/captures`. Las imágenes versionadas
ilustran el comportamiento visual y no son una garantía de identidad entre GPUs.
Las capturas de tráfico y simulador usan datos sintéticos generados por los ejemplos.

| Carta diurna | Carta nocturna |
| --- | --- |
| ![Carta diurna](images/day-charts.png) | ![Carta nocturna](images/night-charts.png) |

| PPI diurno | PPI nocturno |
| --- | --- |
| ![Radar diurno](images/day-radar.png) | ![Radar nocturno](images/night-radar.png) |

| GeoTIFF | Catálogo de símbolos |
| --- | --- |
| ![GeoTIFF](images/geotiff.png) | ![Símbolos](images/symbols.png) |

| Contactos diurnos | Contactos nocturnos |
| --- | --- |
| ![Contactos](images/contacts-demo.png) | ![Contactos nocturnos](images/contacts-night.png) |

![Visor con interfaz y capas](images/viewer-night.png)

![Simulador: gobierno y movimiento verdadero](images/simulator-controls.png)

![Simulador: radar y predicción](images/simulator-radar.png)

## Criterios para una distribución

Las pruebas del SDK deben complementarse con la validación del consumidor:
contexto real, HiDPI, carga representativa, política de datos obsoletos y cierre.
Los datos TIFF de prueba se generan localmente; las cartas de muestra incluyen
sus actualizaciones y avisos. Para paquetes, comprobar también extracción limpia,
consumo del prefijo y contenidos según [mantenimiento](mantenimiento.md#empaquetado).
