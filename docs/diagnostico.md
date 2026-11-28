# Diagnóstico de integración

Esta guía relaciona síntomas frecuentes con el estado que conviene inspeccionar.
Antes de investigar un fallo visual, registrar el `Status` de la operación y todos
sus diagnósticos. Una captura aislada no permite distinguir un error de datos de
una decisión de presentación.

## Compilación e instalación

| Síntoma | Comprobación | Acción |
| --- | --- | --- |
| CMake no encuentra `EncSDK` | Prefijo pasado a `CMAKE_PREFIX_PATH` y existencia de `lib/cmake/EncSDK`. | Instalar primero la biblioteca o apuntar al prefijo extraído. No usar una ruta a `src/`. |
| CMake encuentra el SDK pero falla al resolver GDAL/OpenGL | Dependencias de desarrollo del consumidor. | Instalar las dependencias nativas del paquete; el archivo distribuido no las incluye. |
| Error por `enc/version.h` ausente | Forma de integración y rutas generadas. | Usar `enc::viewer` desde CMake o las cabeceras instaladas; la versión se genera al configurar. |
| Falta GLFW | Opciones de ejemplos. | Instalar GLFW para los ejemplos o desactivar `ENC_BUILD_EXAMPLES` para compilar sólo el SDK. |
| Falta EGL en macOS o entorno sin Mesa | `ENC_BUILD_RENDER_TESTS`. | Configurar con `-DENC_BUILD_RENDER_TESTS=OFF`, o usar el preset `cpu`. |
| Referencias de enlace incompatibles | Arquitectura, compilador, biblioteca estándar y GDAL del paquete. | Recompilar biblioteca y consumidor con un entorno compatible. |

## Cartas y consultas

| Síntoma | Comprobación | Acción |
| --- | --- | --- |
| `scan()` termina bien pero una celda no carga | `CellInfo::readable`, metadatos inspeccionados y diagnósticos por ruta. | No equiparar descubrimiento de archivo con lectura válida. Probar la base individual. |
| Se rechaza toda la nueva colección | Política `allowPartial` y celda que falló. | Corregir la entrada o habilitar carga parcial conscientemente; la colección anterior se conserva. |
| No se aplican actualizaciones | Nombres, ubicación y secuencia `.001`, `.002`, etc. | Mantener cada actualización junto a su `.000` y revisar mensajes de GDAL. |
| Faltan clases, atributos o descripciones S-57 | Controlador S57 y archivos de datos de GDAL. | Verificar `s57objectclasses.csv` y `s57attributes.csv`; revisar la distribución GDAL utilizada. |
| Un objeto está cargado pero no aparece | `chartsVisible()`, capa, categoría, SCAMIN/SCAMAX, mosaico y escala. | Comparar `queryFeatures()` con `pickAll()`: la primera consulta incluye objetos ocultos. |
| `feature(id)` devuelve `nullopt` | Última sustitución o limpieza de ENC. | Renovar los IDs después de carga directa o de `ChartStreamer::poll()`. |
| El inventario JSON no restaura una escena | Función del inventario. | Volver a escanear/cargar. El JSON no contiene geometrías ni actúa como caché. |

La disponibilidad en ejecución de los archivos auxiliares S-57 se describe en
el [controlador GDAL](https://gdal.org/en/stable/drivers/vector/s57.html).
Según la instalación puede ser necesario configurar su búsqueda, por ejemplo
mediante `S57_CSV`. Revisar también los datos de proyección de GDAL/PROJ si fallan
GeoTIFF con sistemas de referencia distintos de WGS84.

## Renderizado y entrada

| Síntoma | Comprobación | Acción |
| --- | --- | --- |
| `render()` falla por contexto | Contexto activo, perfil e hilo. | Usar OpenGL de escritorio con compatibilidad; en macOS solicitar 2.1. |
| Mapa vacío sin error de carga | Tamaño lógico, destino físico, framebuffer y cámara. | Consultar `sceneInfo()`, llamar a `fitCharts()` y verificar dimensiones no nulas. |
| El mapa aparece en otra región | Origen inferior izquierdo de `RenderTarget`. | Convertir la posición del panel desde el sistema de ventana al de framebuffer. |
| El clic o zoom no coincide con el objeto | Coordenadas locales y relación HiDPI. | Restar paneles/barras; usar píxeles lógicos para entrada y físicos sólo para el destino. |
| El mapa local se deforma al moverlo de latitud | `Camera::referenceLatitude`. | Ajustarla a la región o usar un encuadre; consultar `scaleInfo()` para la escala local. |
| Faltan caracteres o etiquetas | Repertorio del atlas, densidad y colisiones. | Distinguir glifo ausente de etiqueta omitida; no se admite todo Unicode ni composición compleja. |
| Quedan texturas al cerrar o cambiar contexto | Orden de liberación y contexto propietario. | Ejecutar `releaseGraphicsResources()` antes de destruir el contexto anterior. |

La [guía de integración](integracion.md#4-traducir-coordenadas-y-entrada) contiene
un ejemplo numérico de mapa, panel e HiDPI. Para incidencias de coexistencia gráfica,
registrar también framebuffer, viewport, perfil y estado OpenGL previo a la llamada.

## Buque, radar y contactos

| Síntoma | Comprobación | Acción |
| --- | --- | --- |
| El buque tiene SOG pero permanece inmóvil | Frecuencia y posiciones de informes propios. | Entregar posiciones actualizadas; `advance()` no integra movimiento. |
| El buque salta al cambiar de GPS | Origen de instalación y referencias del informe. | Medir sensores desde popa/crujía; evitar introducir brazos relativos como coordenadas o compensar dos veces. |
| Se rechaza un informe referido a antena | HDG, `sensorId` y geometría. | Configurar una fuente de posición y aportar HDG para un brazo no nulo. |
| Falta el vector tras compensar una antena | ROT y `ownShipInfo().indication`. | Entregar ROT válido, incluido cero cuando sea conocido, o declarar velocidad ya referida al CCRP si el equipo la aporta así. |
| Proa arriba aparece como norte arriba | `navigationInfo().effectiveOrientation` e `indication`. | Recuperar HDG válido; COG no lo sustituye. |
| La cámara dejó de seguir al buque | `navigationInfo().suspended`. | Llamar a `resumeNavigation()` después de la exploración manual. |
| Se ve PPI pero no ecos | Paquete entregado y `radarInfo().echoCount`. | Configurar `ExternalEchoes` y enviar datos; el SDK no genera retornos. |
| El radar vinculado no aparece | Instalación, solución propia y `radarInfo().available`. | Comprobar ID de antena, HDG e indicación; distinguir configuración válida de referencia disponible. |
| El barrido no gira | Tiempo, visibilidad y `paused`. | Llamar a `advanceRadar(dt)` o `advance(dt)`; `render()` no avanza el reloj. |
| El tiempo corre demasiado rápido | Métodos de avance utilizados en el ciclo. | Evitar combinar `advance(dt)` con los avances específicos para el mismo intervalo. |
| Un contacto se pierde demasiado pronto o se rechaza por fecha | Conversión del reloj del adaptador. | Usar segundos de `contactTime()`, sin UTC implícito ni marcas futuras. |
| No hay CPA/TCPA o se rechazan vectores relativos | COG/SOG de contacto y buque propio. | Aportar las velocidades necesarias; una posición sola no basta. |
| Un perdido reconocido desaparece | Estado evaluado y reconocimiento. | Es el comportamiento previsto; sigue consultable hasta su retirada. |

## Carga progresiva y rendimiento

Si la escena nunca se actualiza, comprobar que se llama a `poll()` y que la aplicación
no crea una revisión nueva en cada cuadro. Si `poll()` devuelve `false`, consultar
`StreamInfo::loading` y `lastResult`: el retorno por sí solo no distingue espera,
cancelación o error.

Si la RAM supera `cacheBudgetBytes`, medir escena, temporales y recursos además
de caché. Ese presupuesto no es un límite del proceso. Si el cierre demora, una
lectura GDAL en curso debe terminar antes de destruir el trabajador.

Para analizar rendimiento, registrar región, número de celdas/objetos, estado de
caché, capas visibles, tamaño físico y tiempo de carga frente a tiempo de cuadro.
Reducir una variable a la vez y reproducir con el ejemplo más pequeño que conserve
el problema. No hay una frecuencia de renderizado garantizada para una capacidad
o volumen de datos determinados.

<a id="informacion-para-un-reporte-reproducible"></a>

## Información para un reporte reproducible

Incluir versión del SDK, sistema/arquitectura, compilador y biblioteca estándar,
versiones de GDAL y OpenGL, perfil de contexto y framework utilizado. Añadir la
operación fallida con `code`, `message`, diagnósticos y una secuencia mínima.
Para un fallo gráfico, aportar tamaños lógico/físico, cámara y captura; para un
fallo de datos, identificar la celda base y sus actualizaciones cuando puedan
compartirse. Los reportes de seguridad siguen [SECURITY.md](../SECURITY.md).
