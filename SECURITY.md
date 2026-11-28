# Reportar vulnerabilidades

El SDK procesa archivos ENC y GeoTIFF mediante GDAL y utiliza un contexto OpenGL
proporcionado por la aplicación. Al analizar una vulnerabilidad, identificar qué
parte pertenece al SDK, a una dependencia o al consumidor.

## Canal de reporte

Utilizar el reporte privado de la pestaña **Security** del repositorio si está
habilitado. Si no está disponible, abrir una incidencia solicitando un canal privado,
sin adjuntar archivos maliciosos ni detalles de explotación en público.

Incluir versión o commit del SDK, versión de GDAL, sistema, componente afectado,
impacto y reproducción mínima que pueda compartirse de forma segura. El proyecto
no establece un plazo de respuesta garantizado. La serie actual es 0.3; no se
declara una política de soporte prolongado para versiones anteriores.

Los fallos identificados en GDAL o el controlador gráfico deben comunicarse también
a sus proyectos cuando corresponda. Para errores funcionales sin impacto de
seguridad, seguir la [guía de diagnóstico](docs/diagnostico.md).
