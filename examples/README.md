# Ejemplos

Los ejemplos son consumidores de las cabeceras públicas y del target `enc::viewer`.
Permiten estudiar la integración por etapas y probar funciones sin desarrollar
primero una aplicación completa. Ejecutar los comandos desde la raíz del repositorio.

## Elegir un punto de partida

| Ejemplo | Cuándo utilizarlo | Ejecución con el preset `dev` |
| --- | --- | --- |
| [Indexador](minimal/index.cpp) | Leer catálogo, inventario y geometría sin ventana. | `./build/dev/enc-index ./sample-charts ./build/dev/inventory.json` |
| [Ventana mínima](minimal/opengl.cpp) | Integrar contexto, tamaño, reloj, renderizado y cierre. | `./build/dev/enc-minimal ./sample-charts` |
| [Integración avanzada](advanced/README.md) | Combinar carga progresiva, cámara, reglas y tráfico en un consumidor compacto. | `./build/dev/examples/advanced/enc-showcase ./sample-charts` |
| [Visor](viewer/README.md) | Inspeccionar atributos, capas, imágenes y presentación desde una interfaz. | `./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --contacts --streaming --radar --demo-tiff` |
| [Simulador](simulator/README.md) | Explorar instalación, gobierno, modos de movimiento y predicción. | `./build/dev/examples/simulator/enc-simulator ./sample-charts --run` |

Para incorporar el SDK a un producto, comenzar por la ventana mínima y la
[guía de integración](../docs/integracion.md). El visor y el simulador muestran
políticas de aplicación, como paneles, controles y escenarios; no es necesario
adoptarlas para utilizar la biblioteca.

## Compilación

El indexador requiere `ENC_BUILD_TOOLS=ON`. Las aplicaciones gráficas requieren
`ENC_BUILD_EXAMPLES=ON` y GLFW. El preset `dev` activa ambos, además de pruebas;
en macOS configurarlo con `-DENC_BUILD_RENDER_TESTS=OFF` para omitir EGL.

```sh
cmake --preset dev
cmake --build --preset dev
```

Avanzado, visor y simulador admiten compilación independiente con el paquete
instalado; sus guías incluyen los comandos. Conservar los directorios hermanos
que utiliza cada ejemplo, especialmente `common` y, para el simulador, `third_party/imgui`.

## Datos sintéticos y dependencias

`common/contact_scenario` genera tráfico de demostración y `common/radar_scenario`
genera ecos de costa y ruido a partir de consultas públicas. El simulador añade
su modelo cinemático y fuentes GPS/AIS. Estos archivos se compilan en los ejecutables,
no en la biblioteca instalable.

GLFW administra las ventanas; ImGui se utiliza sólo en el simulador. Ninguno forma
parte de las dependencias exportadas del SDK. Para datos reales, reemplazar los
generadores por adaptadores que entreguen los mismos contratos públicos.
