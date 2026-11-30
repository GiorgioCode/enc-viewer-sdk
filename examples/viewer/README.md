# Visor de escritorio

El visor permite inspeccionar cartas, atributos, imágenes, radar y contactos.
Utiliza exclusivamente la API pública y el target `enc::viewer`; la ventana,
los controles y las fuentes de demostración pertenecen a la aplicación. Es una
referencia de organización de un consumidor con interfaz de escritorio.

## Ejecución

Desde la raíz del repositorio, después de compilar los ejemplos con el preset `dev`:

```sh
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --contacts --streaming --radar --demo-tiff
./build/dev/examples/viewer/enc-viewer-demo /datos/enc /datos/ortofoto.tif --day
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --app6
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --mil2525 --night
```

`--contacts` incorpora nueve contactos sintéticos: AIS dormido, activo, peligroso,
perdido y sin orientación; radar seguido, en adquisición y peligroso; y un
contacto asociado AIS/radar. El ejemplo suministra también datos del buque propio.
`--app6` y `--mil2525` activan ese escenario con clasificaciones militares explícitas
y seleccionan APP-6(D) o MIL-STD-2525D. Consultar el
[catálogo visual detallado](../../docs/catalogo-militar.md).
`--streaming` utiliza carga por región con caché RAM; sin ese indicador, la carga
es síncrona. Ambas opciones son independientes. `--night` selecciona el tema nocturno inicial.

Se pueden abrir varias imágenes y elegir la activa con **ANT/SIG**.
**Subir al tope** cambia el orden entre imágenes; radar, contactos y buque propio
se dibujan después de ellas.

## Controles

| Entrada | Acción |
| --- | --- |
| Rueda sobre mapa | Zoom alrededor del cursor. |
| Arrastre izquierdo | Desplazar la cámara. |
| Clic sobre objeto | Seleccionar e inspeccionar atributos. |
| Ctrl+clic | Recorrer los objetos ENC visibles bajo el mismo punto. |
| Clic sobre contacto | Seleccionar y consultar estado, fuente, edad y datos relativos disponibles. |
| `Q` / `E` | Girar el mapa 15° a izquierda/derecha. |
| `M` | Alternar proyección local/Mercator. |
| `H` / `Y` | Vista anterior / siguiente. |
| `D` | Cambiar categoría de presentación. |
| `F6` | Preferir nombres nacionales de la carta. |
| `F7` | Alternar contactos náuticos, APP-6(D) y MIL-STD-2525D. |
| `F8` / `F9` | Reducir/aumentar tamaño de etiquetas. |
| `O` | Introducir carpeta ENC o base `.000`. |
| `F` / `W` | Encuadrar cartas / mundo. |
| `V` | Mostrar u ocultar todas las ENC. |
| `N` | Día/noche en carta, radar e interfaz. |
| `L` | Abrir/cerrar catálogo visual de símbolos. |
| `R` / `P` | Mostrar radar / pausar. |
| `B` | Mostrar/ocultar la capa de contactos. |
| `S` | Mostrar/ocultar AIS dormidos. |
| `U` | Alternar vectores verdaderos/relativos. |
| `A` | Alternar símbolo AIS/radar para contactos asociados. |
| `G` | Reconocer el contacto seleccionado. |
| `C`, clic en mapa | Colocar origen del PPI. |
| `[` / `]` | Reducir/aumentar alcance radar. |
| `T` | Introducir ruta TIFF. |
| `I`, `,`, `.` | Visibilidad / opacidad de imagen activa. |
| `J` / `K` | Restaurar / encuadrar imagen activa. |
| Shift + arrastre / rueda | Mover / escalar imagen activa. |
| Rueda sobre listas | Desplazar capas o atributos. |
| `F5` | Volver a indexar y cargar la colección. |
| `Esc` | Cerrar diálogo/catálogo o salir. |

Los diálogos admiten rutas UTF-8 y Ctrl+V. Arrastrar carpetas/celdas carga primero
las cartas; los TIFF se incorporan después. Los controles laterales permiten
cambiar ganancia/alfa radar y gestionar imágenes sin recordar atajos.

La escala, la sobreescala y el contorno de seguridad se calculan en el SDK según
la configuración de [presentación](../../docs/visualizacion.md). La selección ENC
y la de contactos son independientes. La [guía de contactos](../../docs/contactos.md)
delimita los símbolos y estados implementados; la interfaz no añade conformidad normativa.

<a id="compilar-como-proyecto-receptor-independiente"></a>

## Compilar con el SDK instalado

Después de instalar el SDK:

```sh
cmake -S /ruta/enc-viewer-sdk/examples/viewer -B build-consumer -DCMAKE_PREFIX_PATH=/ruta/al/paquete
cmake --build build-consumer --parallel
./build-consumer/enc-viewer-demo /ruta/enc-viewer-sdk/sample-charts --contacts --streaming --radar --demo-tiff
```

Esta compilación utiliza el paquete instalado sin cabeceras privadas. Al trasladar
el ejemplo, conservar su directorio hermano `common`, que contiene los generadores
compartidos. GLFW es una dependencia de los ejecutables de ejemplo, no del paquete SDK.

## Recorrido del código

| Archivo | Responsabilidad |
| --- | --- |
| `main.cpp` | Contexto, dimensiones físicas y bucle de ejecución. |
| `app.cpp` | Estado de aplicación y traducción de acciones a llamadas públicas. |
| `input.cpp` | Eventos GLFW, navegación y selección. |
| `interface.cpp`, `drawing.cpp` | Paneles y dibujo de controles. |
| `contacts_demo.cpp` | Integración del escenario sintético de contactos. |
| `../common/radar_scenario.cpp` | Generación de retornos de demostración. |

Los generadores no se enlazan al SDK instalable. Para integrar equipos reales,
sustituirlos por adaptadores que produzcan `Contact` y `RadarEcho` con referencias
y tiempo coherentes.

## Captura automática

Desde el directorio que contiene el ejecutable:

```sh
./enc-viewer-demo /datos/enc --radar --demo-tiff --smoke-frames 4 --screenshot vista.ppm
```

El [ejemplo avanzado](../advanced/README.md) concentra las mismas funciones en un
consumidor más pequeño. El [simulador](../simulator/README.md) añade mandos de buque
propio. Los contratos del PPI se detallan en [radar](../../docs/radar.md).
