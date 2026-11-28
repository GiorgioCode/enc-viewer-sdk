# Carga progresiva y caché de celdas

`enc::ChartStreamer` prepara una colección ENC a partir de una región geográfica
sin bloquear el hilo de interfaz durante la lectura GDAL. Mantiene una caché de
celdas decodificadas y aplica la colección mediante `poll(viewer)` desde el hilo
que utiliza el visor. Es adecuado para colecciones mayores que la región visible.

La lectura es progresiva por celdas, pero el resultado de cada solicitud se aplica
como una colección. No se incorporan objetos al visor mientras una celda está
siendo decodificada.

![Solicitud, lectura y aplicación de una revisión](diagrams/streaming.svg)

## Inicialización

El catálogo debe representar la colección disponible. Con metadatos de cobertura,
el cargador puede seleccionar celdas antes de leer geometrías:

```cpp
enc::Catalog catalog;
const auto scanned = catalog.scan("/datos/enc");
if (!scanned) {
    // Registrar scanned y detener esta inicialización.
    return;
}
enc::StreamOptions options;
options.cacheBudgetBytes = 128 * 1024 * 1024;
options.maxCells = 256;
enc::ChartStreamer streamer(catalog, options);
```

El constructor copia la instantánea del catálogo. Un presupuesto de cero o
`maxCells=0` lanza `std::invalid_argument`. El catálogo original puede destruirse,
pero un `refresh()` posterior no se refleja en el cargador: crear otro para adoptar
el índice actualizado.

Si el catálogo se creó sin inspeccionar metadatos, las celdas con extensión
desconocida se incluyen de forma conservadora y se filtran después de leerlas.
Esto puede aumentar el trabajo y alcanzar antes el límite `maxCells`.

## Solicitar la vista y aplicar el resultado

Dimensionar el visor y ubicar la cámara antes de la primera solicitud. Los
siguientes fragmentos pertenecen al bucle de la aplicación:

```cpp
// Al cambiar la región de interés:
const auto requested = streamer.requestView(
    viewer.viewBounds(64), viewer.scaleInfo().denominator);
// Comprobar requested: informa errores de solicitud, no el resultado de la lectura.

// En cada ciclo, antes de renderizar:
if (streamer.poll(viewer)) {
    // Renovar selección ENC, listas de capas y FeatureId almacenados.
}
const auto progress = streamer.info();
if (!progress.loading && !progress.lastResult) {
    // Registrar lastResult y sus diagnósticos; la colección anterior sigue disponible.
}
```

No emitir una solicitud nueva incondicionalmente en cada cuadro. Comparar cámara
y región, agrupar los cambios de un gesto o esperar a que la vista se estabilice.
Una nueva solicitud crea otra revisión y puede volver obsoleto el trabajo en curso.
El margen en `viewBounds(64)` amortigua desplazamientos pequeños, pero no sustituye
la política de solicitudes de la aplicación.

`requestView(bounds, denominator)` elige celdas que intersectan la región. Un
denominador positivo prioriza escalas próximas a la vista; no elimina por sí solo
otras celdas intersectantes. El mosaico decide después qué información presentar.
Una región inválida o una selección mayor que `maxCells` se rechaza completa.

## Revisiones y errores

Cada solicitud válida recibe una revisión. Si llega otra mientras GDAL lee una
celda, sólo se conserva la solicitud más reciente. La comprobación de cancelación
ocurre entre celdas; no interrumpe la lectura actual. Un resultado obsoleto nunca
sustituye la colección visible.

`poll()` no espera al trabajador y devuelve `true` sólo cuando aplica una revisión
vigente. `false` puede significar que no hay resultado, que todavía se está leyendo
o que la revisión falló o fue cancelada; consultar `info()` para distinguirlo.
La aplicación de una escena y algunos cálculos asociados ocurren en el hilo
llamador y pueden consumir tiempo aunque la lectura se haya hecho en segundo plano.

| Situación | Resultado |
| --- | --- |
| Solicitud válida y lectura correcta | Sustituye las ENC y conserva cámara, presentación, imágenes, radar, contactos y buque propio. |
| Fallo con `allowPartial=false` | Conserva la colección anterior. |
| Fallo parcial con `allowPartial=true` | Aplica las celdas válidas e informa descartes; una selección no vacía completamente ilegible falla. |
| Región sin celdas | Puede aplicar una colección ENC vacía; el fondo mundial permanece. |
| Revisión cancelada u obsoleta | No sustituye la escena. |

Cada sustitución invalida `FeatureId`, índices de capa y selección ENC. Los IDs de
imágenes y contactos son independientes y permanecen vigentes.

## Memoria y vigencia de la caché

La caché guarda celdas decodificadas en RAM y expulsa primero las menos utilizadas
recientemente (LRU). La firma de entrada incluye ruta, tamaño y modificación de
la base y sus actualizaciones. Si cambia la firma, se vuelve a leer la celda.
Esto no descubre bases nuevas fuera de la instantánea del catálogo.

`cacheBudgetBytes`, inicialmente **128 MiB**, limita una estimación de las entradas
de caché. No limita la memoria total: la escena visible, el resultado pendiente,
copias temporales, GDAL y recursos GPU ocupan memoria adicional. Una celda que
supera el presupuesto puede cargarse sin permanecer en caché.

`StreamInfo` expone revisión, progreso, entradas, bytes estimados, aciertos y
fallos de caché. `clearCache()` elimina entradas reutilizables sin descargar la
escena; el trabajo en curso puede poblarla de nuevo. No hay caché persistente,
descarga de cartas ni servidor de teselas.

## Concurrencia y cierre

Serializar los métodos públicos del cargador en el hilo de la aplicación. Su
sincronización interna protege al trabajador, pero no autoriza llamadas simultáneas
arbitrarias a la API. El trabajador nunca utiliza `Viewer` ni OpenGL.

`cancel()` invalida el resultado pendiente sin esperar GDAL. El destructor cancela
y espera la lectura actual, por lo que el cierre puede demorarse una celda.
Destruir el cargador antes de cerrar el visor y liberar después los recursos gráficos
con el contexto activo. Ver [integración](integracion.md#6-liberar-recursos-y-cerrar).
