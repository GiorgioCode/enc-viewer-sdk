# Registro de cambios

## Sin publicar

- Perfiles de contactos `APP6D` y `MILSTD2525D`, conservando `Nautical` como valor inicial.
- Clasificación naval independiente del sensor y del peligro de navegación; afiliación,
  dominio, entidad y estado presente/previsto. Anillo de peligro externo sin recolorear identidad.
- Catálogo público de 51 entidades, SIDC numérico v10, validación transaccional y
  respaldo genérico explícito para entidades no incorporadas.
- Atlas incorporado derivado de milsymbol 2.2.0 (MIT), con fuente fijada y generación
  compartida de recursos y catálogo visual detallado de las 1.428 combinaciones soportadas.
- Opciones `--app6`/`--mil2525` y tecla F7 en los ejemplos; pruebas de CPU,
  representación, ciclo GPU e integración del paquete instalado.
- Las estructuras públicas se amplían: recompilar biblioteca y consumidores.

## 0.3.0 — 2026-11-28

### Buque propio y simulador

- Casco a escala por eslora/manga, CCRP y montaje de fuentes GPS/AIS/radar.
- Compensación de posición y velocidad por brazo y giro; vectores y siluetas futuras opcionales.
- Norte/proa arriba, seguimiento y movimiento verdadero con reencuadre.
- Gobierno gráfico con rosa arrastrable, palanca de velocidad, detener y órdenes de giro.
- Movimiento a escala real: 10 kn corresponden a 51,44 m en 10 s de simulación.
- Barrido radar independiente de la pausa de navegación, con mejor contraste HiDPI.

### Frontera SDK / sensores y migración

- El SDK recibe ecos WGS84; todos los generadores de costa, ruido, mar y lluvia se trasladan a los ejemplos.
- `RadarMode::ExternalEchoes` es el modo predeterminado; `Simulation` devuelve `Unsupported`.
- `advanceRadar()` permite un reloj de barrido independiente de contactos.
- `featureGeometry()` expone geometría horizontal ENC sin dependencias de simulación.
- Paquetes y consumidores requieren `find_package(EncSDK 0.3 REQUIRED CONFIG)`.
- Recompilar consumidores; no se garantiza compatibilidad ABI con 0.2.
- Dear ImGui 1.93.1 se incluye únicamente en el ejemplo; el SDK no depende de GLFW ni ImGui.
- Pruebas de geometría, sensores, reloj, movimiento y mandos gráficos; documentación de migración.

### Documentación

- Nuevo índice por tareas, recorrido completo de integración y referencia de contratos revisada contra la implementación.
- Guías de radar, diagnóstico y glosario; reorganización de buque propio, contactos, presentación y carga progresiva.
- Diagramas de arquitectura, ciclo de actualización, carga y recursos; esquema de referencias físicas de sensores.
- Comprobación de enlaces a secciones para detectar referencias rotas al reorganizar las guías.

## 0.2.0 — en preparación

### Visualización y lectura

- Mosaico automático por cobertura S-57 y escala, recorte de solapamientos y
  consulta de las celdas candidatas.
- SCAMIN/SCAMAX, categorías, reglas configurables, escala gráfica y sobreescala.
- Contorno de seguridad por celda y presentación básica de sondas y peligros.
- Texto UTF-8 con atlas incorporado, tamaño/densidad, prioridad y nombres nacionales.
- Cámara Mercator/local, giro, antimeridiano, historial y encuadre de objetos.
- Consulta de múltiples objetos y diccionarios descriptivos de clases/atributos.
- `ChartStreamer`: lectura CPU por región, revisiones y caché LRU en RAM estimada.

### Contactos y ejemplos

- Contactos múltiples AIS, radar rastreado y asociados, independientes de las ENC.
- Estados, selección, pérdida por tiempo, reconocimiento, filtros, vectores e historial.
- Buque propio y evaluación CPA/TCPA local de velocidad constante.
- Presentación parcial referenciada a OMI, con tabla de trazabilidad y límites explícitos.
- Consumidor `enc-showcase` y opciones `--contacts`/`--streaming` del visor completo.
- Guías específicas de visualización, carga progresiva y contactos, diagramas y capturas.
- Pruebas de navegación, presentación, carga progresiva y contactos; avisos del atlas.

La API y las estructuras públicas se amplían: recompilar consumidores y solicitar
`find_package(EncSDK 0.2 REQUIRED CONFIG)`. No se promete compatibilidad binaria con 0.1.

## 0.1.0 — en preparación

Versión inicial de la biblioteca y sus ejemplos de integración.

### Biblioteca

- API C++17 `enc::viewer`, sin dependencia de GLFW.
- Índice recursivo, metadatos y actualizaciones S-57, consultas e inventario JSON.
- Carga transaccional con progreso, cancelación y modo parcial explícito.
- Mapa mundial incorporado, cámara, selección y atributos de objetos.
- Catálogo vectorial por atributos, variantes de rocas y sectores luminosos.
- Presentación día/noche y parámetros de profundidad y simbología.
- Varias capas GeoTIFF y PPI simulado o alimentado por ecos externos.
- Integración en framebuffer ajeno y gestión explícita de recursos GPU.

### Integración y mantenimiento

- Configuración predeterminada que compila sólo la biblioteca.
- Target instalable `enc::viewer`, paquete `EncSDK` relocatable y versión generada desde CMake.
- Ejemplos de lectura, ventana mínima y visor completo.
- Presets de biblioteca, desarrollo, CI y pruebas sin EGL.
- GitHub Actions para GCC/Clang, validación de formato, enlaces y empaquetado.
- Guías de integración, contribución, mantenimiento, diagramas y capturas reales.
- Licencia MIT para el código propio y avisos separados de datos y dependencias.
