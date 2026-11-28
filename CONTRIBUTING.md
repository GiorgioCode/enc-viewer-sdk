# Contribuir a ENC Viewer SDK

El proyecto mantiene una biblioteca reutilizable y aplicaciones de ejemplo que
la consumen mediante la API pública. Las contribuciones deben conservar esa
separación y documentar los contratos que cambien. Código propio y documentación
se mantienen en español; las fuentes de terceros conservan sus textos originales.

## Preparar el entorno

Instalar las dependencias del [README](README.md) y configurar con CMake ≥ 3.21:

```sh
cmake --preset dev
cmake --build --preset dev
ctest --preset dev
```

En macOS añadir `-DENC_BUILD_RENDER_TESTS=OFF` al configurar. Para verificar sin
GLFW ni EGL, usar el preset `cpu`. La [guía de validación](docs/validacion.md)
explica las diferencias de cobertura y las comprobaciones gráficas.

## Criterios de implementación

- Exponer la funcionalidad mediante `include/enc`; mantener tipos GDAL, OpenGL,
  frameworks de interfaz y estructuras privadas fuera de las cabeceras públicas.
- Conservar ventana, contexto, reloj y fuentes de sensores bajo control de la
  aplicación. El destructor de `Viewer` no debe ejecutar OpenGL.
- Mantener transportes y generadores de datos fuera del target `enc::viewer`.
- Especificar unidades, referencias, propiedad, errores e invalidación cuando se
  añada o modifique un contrato.
- Verificar cambios de algoritmos y comportamiento con pruebas pertinentes;
  los ejemplos deben seguir compilando como consumidores independientes.

La [arquitectura](docs/arquitectura.md) localiza los módulos. Una ampliación de
simbología debe incluir un ejemplo consultable y una comprobación de atributos y
representación; no basta con una captura visual.

## Formato y documentación

```sh
python3 tools/format_cpp.py --check --executable clang-format-18
python3 tools/check_repository.py
```

El formato utiliza clang-format 18. Para aplicarlo, omitir `--check`.
`examples/third_party` se excluye para conservar el formato upstream; una actualización
debe mantener versión, licencia y procedencia.

La documentación se organiza por tarea en [docs/README.md](docs/README.md).
Usar nombres de API exactos, separar ejemplos completos de fragmentos y explicar
las condiciones de error relevantes. Actualizar enlaces al reorganizar secciones.
Los diagramas PlantUML y sus SVG deben permanecer sincronizados; el esquema del
buque es un SVG editable. Ver [regeneración](docs/arquitectura.md#diagramas-editables).

## Preparar una pull request

Describir el problema y el comportamiento final, con la validación realizada y
sus límites. Si cambia la API, actualizar la guía correspondiente y el registro
de cambios. Si rompe un contrato existente, explicar la migración del consumidor.

Para reportar un fallo, incluir entorno, versiones, diagnóstico y reproducción
mínima según [diagnóstico](docs/diagnostico.md#informacion-para-un-reporte-reproducible).
Las vulnerabilidades se comunican mediante [SECURITY.md](SECURITY.md).

Las contribuciones propias se incorporan bajo [MIT](LICENSE). Los datos y componentes
externos deben conservar sus condiciones y avisos de distribución.
