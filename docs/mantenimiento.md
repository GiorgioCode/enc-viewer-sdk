# Mantenimiento y distribución

Esta guía describe la configuración de desarrollo, la política de versiones y
la preparación de paquetes. Para consumir una distribución, usar la
[guía de integración](integracion.md) o la [guía instalada](paquete-instalado.md).

## Opciones y perfiles

| Opción CMake | Inicial | Efecto |
| --- | --- | --- |
| `ENC_BUILD_EXAMPLES` | `OFF` | Compila aplicaciones GLFW, incluido el simulador con ImGui. |
| `ENC_BUILD_TOOLS` | `OFF` | Compila el indexador de línea de comandos `enc-index`. |
| `ENC_BUILD_TESTS` | `OFF` | Habilita pruebas de datos, algoritmos e integración. |
| `ENC_BUILD_RENDER_TESTS` | `ON` | Añade pruebas EGL cuando `ENC_BUILD_TESTS` está activo. |

La configuración predeterminada construye sólo la biblioteca, también al incluirla
con `add_subdirectory`. Las dependencias se resuelven desde el sistema; CMake no
las descarga.

| Preset | Configuración | Uso |
| --- | --- | --- |
| `library` | Release, sin ejemplos ni pruebas | Instalación y paquete binario. |
| `dev` | Debug, ejemplos, herramientas y pruebas EGL | Desarrollo con dependencias completas. |
| `ci` | Release con las funciones de `dev` | Validación automatizada Linux. |
| `cpu` | Release, herramientas y pruebas sin GLFW/EGL | Verificación sin sesión gráfica ni pruebas de renderizado. |

Los presets requieren CMake ≥ 3.21 y usan directorios separados bajo `build/`.
Con CMake 3.16–3.20, configurar las opciones directamente con `cmake -S . -B ...`.
Las preferencias locales se pueden guardar en `CMakeUserPresets.json`, ignorado por Git.
En macOS, el preset de desarrollo se configura con `-DENC_BUILD_RENDER_TESTS=OFF`.

## Validación de cambios

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
python3 tools/check_repository.py
python3 tools/format_cpp.py --check --executable clang-format-18
```

Elegir la verificación según el área modificada y completar la matriz pertinente
antes de distribuir. La [guía de validación](validacion.md) enumera contratos,
pruebas gráficas y consumidores independientes. Los cambios de documentación
requieren revisar enlaces, fragmentos y diagramas; una modificación de formato
no exige por sí sola repetir todas las pruebas del motor.

La [CI](../.github/workflows/ci.yml) contiene trabajos GCC/Clang con Mesa, ejemplos
GLFW sobre Xvfb, recorrido de interfaz del simulador y empaquetado. Otro trabajo
compila únicamente la biblioteca. El workflow define la comprobación; sus resultados
por commit son la evidencia de ejecución.

<a id="version-y-compatibilidad"></a>

## Versión y compatibilidad

`project(... VERSION ...)` en [CMakeLists.txt](../CMakeLists.txt) es la fuente única
de versión. De ella proceden `<enc/version.h>`, `enc::version()` y los paquetes.
Mantener sincronizados el [registro de cambios](../CHANGELOG.md), las instrucciones
de consumo y la guía de migración cuando cambie un contrato.

El paquete usa `SameMinorVersion`: `find_package(EncSDK 0.3 REQUIRED CONFIG)`
acepta versiones compatibles de la misma serie menor, por ejemplo 0.3.1, y rechaza
0.4.0. Esta selección CMake no garantiza ABI entre compiladores, bibliotecas estándar,
dependencias o versiones. Distribuir binarios con sistema, arquitectura, toolchain
y configuración identificados; recompilar los consumidores cuando corresponda.

La API 0.x puede evolucionar entre versiones menores. Los cambios incompatibles
deben describir el comportamiento anterior, el nuevo y la acción que necesita el
consumidor. La [migración a 0.3](version-0.3.md) sirve como referencia.

## Empaquetado

Desde la raíz del repositorio:

```sh
cmake --preset library
cmake --build --preset library
cpack --config build/library/CPackConfig.cmake -B build/library/dist
cpack --config build/library/CPackSourceConfig.cmake -B build/library/dist
```

CPack produce `.tar.gz` y archivos `.sha256` en `build/library/dist`:

| Distribución | Contenido | Exclusiones |
| --- | --- | --- |
| Binaria | Biblioteca estática, API pública, configuración CMake, guía de consumo y avisos. | Cartas de prueba, ejemplos, ImGui y dependencias nativas. |
| Fuentes | Código, pruebas, ejemplos, documentos, diagramas, recursos y cartas con sus avisos. | Historial Git y directorios locales de compilación/instalación. |

El binario no es una distribución autónoma: el consumidor debe disponer de GDAL,
OpenGL/GLU y un entorno compatible. El mapa mundial y los atlas de texto y símbolos militares quedan
incorporados al SDK.

Antes de publicar un paquete:

1. Validar versión, cambios y licencias de recursos/componentes.
2. Ejecutar las comprobaciones del entorno que se declara soportado.
3. Instalar el SDK y compilar un consumidor desde otro directorio, usando sólo el prefijo.
4. Extraer el paquete de fuentes en un directorio limpio y compilarlo.
5. Comprobar contenidos y sumas SHA-256 de los archivos finales.

La CI conserva artefactos de validación, pero no crea automáticamente etiquetas ni
publicaciones. El mantenedor debe asociar el paquete con el commit y el entorno
con los que se produjo.

## Recursos y documentación

El mapa y el atlas se convierten en cabeceras privadas durante la configuración.
La aplicación no necesita rutas al repositorio. La [procedencia de recursos](../assets/README.md)
explica cómo regenerarlos; la generación del atlas usa Pillow/FreeType y la fuente
original, sin añadir esas dependencias a la ejecución. Conservar siempre la licencia
del atlas.

El atlas naval y las láminas de su catálogo se regeneran conjuntamente con
`tools/generate_military_catalogue.py`; consultar [procedencia y versiones](../assets/military/README.md).
El generador milsymbol y su fuente conservan licencia y huellas en `tools/third_party`;
ninguna de esas herramientas es una dependencia de compilación o ejecución del SDK.

Editar los diagramas PlantUML y regenerar sus SVG; el esquema de instalación del
buque se mantiene como SVG editable. Consultar [arquitectura](arquitectura.md#diagramas-editables).
Las fuentes de `examples/third_party` conservan formato y avisos originales y se
excluyen del formateador del proyecto.

Al modificar contratos, actualizar su guía y las verificaciones correspondientes.
La tabla de trazabilidad de [contactos](contactos.md#presentacion-y-trazabilidad)
debe reflejar comportamiento comprobado; la semejanza de una captura no demuestra
conformidad normativa.
