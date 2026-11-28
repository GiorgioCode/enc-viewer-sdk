# Simulador de navegación

`enc-simulator` permite explorar el buque propio, la instalación de sensores, la
cámara y la predicción mediante controles gráficos. Es una aplicación consumidora
de `enc::viewer`: el modelo cinemático, las fuentes sintéticas y la interfaz están
fuera de la biblioteca. No se necesitan atajos de teclado para operarlo.

## Compilar y ejecutar

Con GDAL, OpenGL/GLU y GLFW instalados, desde la raíz:

```sh
cmake --preset dev -DENC_BUILD_RENDER_TESTS=OFF
cmake --build --preset dev --target enc-simulator
./build/dev/examples/simulator/enc-simulator ./sample-charts
```

La opción de pruebas omite EGL y permite la misma configuración en macOS.
La interfaz usa Dear ImGui v1.93.1 con GLFW y OpenGL 2.1; sus fuentes y licencia
están incluidas en `examples/third_party/imgui`. La compilación no las descarga.

También puede compilarse con el SDK instalado:

```sh
cmake -S examples/simulator -B build/simulator-consumer \
  -DCMAKE_PREFIX_PATH=/ruta/al/prefijo
cmake --build build/simulator-consumer --parallel 2
./build/simulator-consumer/enc-simulator ./sample-charts
```

Si se traslada el ejemplo, conservar los directorios hermanos `common` y
`third_party/imgui`.

## Primer recorrido

![Consola de gobierno y movimiento verdadero](../../docs/images/simulator-controls.png)

El escenario comienza con navegación pausada, un casco de 150×24 m y velocidad
configurada de 10 kn. Está seleccionado movimiento verdadero. Pulsar **Navegar**
para iniciar el avance, o ejecutar con `--run` para comenzar en marcha.

1. Arrastrar la rosa para fijar HDG. Esto cancela la tasa de giro anterior.
2. Ajustar la palanca vertical de velocidad. **Babor** y **Estribor** ordenan giro
   continuo; **Mantener proa** lo lleva a cero. **Detener** pone a cero velocidad y giro.
3. Comparar norte arriba y proa arriba desde la barra superior.
4. Alternar movimiento verdadero y seguimiento: en el primero se desplaza el buque
   sobre la carta; en el segundo la cámara mantiene su referencia de pantalla.
5. Activar el predictor y las siluetas futuras desde **Vista**.

Arrastrar el mapa suspende el traslado automático; el control de recuperación lo
reanuda. La rueda aplica zoom al cursor. La barra inferior informa modo efectivo,
escala y mensajes.

## Paneles

| Panel | Contenido |
| --- | --- |
| Buque | Proa, velocidad, giro, parada y ajustes numéricos; geometría de casco en una sección desplegable. |
| Sensores | Fuentes GPS1/GPS2/AIS, CCRP, posiciones longitudinales/transversales y esquema de instalación. |
| Vista | Vector, predictor, siluetas futuras, horizonte, marcas, margen de reencuadre, proyección y escala. |
| Radar | Antena, visibilidad, pausa, alcance, ganancia, opacidad, RPM, ruido y retornos de mar/lluvia. |
| Cartas | Apertura de colección, colocación del CCRP, encuadre, etiquetas y sondas. |

Hay perfiles de casco de 20×5, 150×24 y 300×48 m; las dimensiones son editables.
Cambiar una fuente de posición coherente conserva el CCRP porque cada informe
sintético incluye la ubicación de su antena. Las siluetas futuras comienzan desactivadas.

## Tiempo y modelo de movimiento

La navegación usa pasos fijos de 0.05 s. A 10 kn se recorren **51.44 m en 10 s de
simulación**, reflejados en el indicador de distancia. La barra superior ofrece
pasos de 1/10 s y escalas temporales de 1×, 2×, 5× y 10×.

| Control | Efecto |
| --- | --- |
| Navegar / Pausar marcha | Avanza o detiene buque y contactos. |
| Paso de 1/10 s | Integra ese intervalo de navegación. |
| Escala temporal | Modifica la velocidad del tiempo de navegación. |
| Pausar barrido | Congela el radar; es independiente de la marcha. |

El barrido utiliza tiempo real y mantiene sus RPM con navegación pausada o SOG
cero. Los pasos y la escala temporal no lo aceleran. Reiniciar el escenario no
hace retroceder el reloj monotónico de informes del SDK.

Los mandos cambian HDG, SOG o ROT del modelo; no simulan timón, propulsión, inercia
ni fuerzas hidrodinámicas. La [guía de buque propio](../../docs/buque-propio.md)
explica referencias y supuestos de la predicción.

## Radar sintético

El generador produce ecos de costa y tráfico, ruido de receptor y retornos de
mar y lluvia (*clutter*). El mar se concentra cerca del buque; la lluvia forma
manchas. Los retornos se renuevan al paso del barrido y su intensidad decae para
imitar persistencia de pantalla. Hay controles separados y ajustes predefinidos
**Ruido suave** y **Mar agitado**.

La ganancia multiplica la intensidad presentada. El ruido se genera en la
aplicación y se entrega como ecos; no se añade a datos radar externos desde el SDK.
Ver [contrato radar](../../docs/radar.md).

![Radar y predicción nocturnos](../../docs/images/simulator-radar.png)

## Organización del código

`main.cpp` posee ventana, contexto y bucle; `interface.cpp` implementa los mandos;
`simulator.cpp` mantiene movimiento, reloj y fuentes GPS/AIS. El generador radar
reside en `../common/radar_scenario.cpp`. Ninguno se compila en el target instalable.
El SDK recibe informes públicos, resuelve CCRP y presenta la escena.

## Verificación gráfica

```sh
./build/dev/examples/simulator/enc-simulator ./sample-charts \
  --ui-test --screenshot ./build/dev/simulator-ui.ppm
./build/dev/examples/simulator/enc-simulator ./sample-charts \
  --night --head-up --future --scale 12000 \
  --smoke-frames 4 --screenshot ./build/dev/simulator-night.ppm
```

`--ui-test` inyecta eventos de mouse en los controles ImGui y comprueba el estado
resultante. Las demás opciones permiten repetir capturas. Son mecanismos de
validación de la aplicación; la presentación visual no constituye certificación ECDIS.
