# Cartas NOAA de ejemplo

Este directorio contiene tres paquetes oficiales NOAA ENC S-57, descargados el
26 de noviembre de 2026 y conservados con sus bases `.000`, actualizaciones y
avisos originales. Se utilizan como datos de prueba para lectura, consultas y
renderizado; no forman parte del paquete binario del SDK.

| Celda | Región | Paquete de origen |
| --- | --- | --- |
| `US5BOSCC` | Boston Inner Harbor, Charles River y entrada de Neponset River a Old Harbor. | [NOAA US5BOSCC](https://www.charts.noaa.gov/ENCs/US5BOSCC.zip) |
| `US5BOSCD` | President Roads a Boston Inner Harbor. | [NOAA US5BOSCD](https://www.charts.noaa.gov/ENCs/US5BOSCD.zip) |
| `US5BOSDC` | Boston Inner Harbor a Mystic River y Chelsea River. | [NOAA US5BOSDC](https://www.charts.noaa.gov/ENCs/US5BOSDC.zip) |

Conservar cada actualización junto a su base para reproducir las pruebas. La
aplicación decide cuándo indexar este directorio; la biblioteca no realiza un
escaneo automático al iniciar.

La [página de descargas NOAA](https://charts.noaa.gov/ENCs/ENCs.shtml) identifica
la fuente. Los archivos locales son muestras históricas para desarrollo y no se
mantienen al día como producto cartográfico operativo. Sus avisos `README.TXT` y
`USERAGREEMENT.TXT` se conservan sin modificaciones.
