# Documentación de ENC Viewer SDK

Esta documentación está dirigida a desarrolladores que integran el SDK en una
aplicación C++ y a equipos que mantienen o distribuyen la biblioteca. Describe
la API 0.3, sus contratos y las limitaciones de la implementación.

## Primera integración

| Paso | Documento | Resultado esperado |
| --- | --- | --- |
| 1. Evaluar | [Alcance y requisitos](alcance.md) | Confirmar formatos, plataforma, contexto gráfico y límites funcionales. |
| 2. Integrar | [Guía de integración](integracion.md) | Enlazar `enc::viewer`, cargar cartas y renderizar en el framebuffer de la aplicación. |
| 3. Revisar contratos | [API y modelo de ejecución](api.md) | Entender unidades, errores, concurrencia, identificadores y recursos. |
| 4. Verificar | [Diagnóstico de integración](diagnostico.md) | Identificar fallos de carga, contexto, coordenadas o datos de navegación. |

Si se dispone de una distribución binaria, comenzar por la
[guía del paquete instalado](paquete-instalado.md). Para una referencia ejecutable,
usar la [ventana mínima](../examples/minimal/opengl.cpp). Los fragmentos de las guías
se integran en el contexto indicado; los ejemplos del repositorio son programas completos.

## Guías por función

| Necesidad | Guía |
| --- | --- |
| Presentación de cartas, escala, profundidad, reglas y etiquetas | [Visualización S-57](visualizacion.md) |
| Carga de colecciones por región, revisiones y presupuesto de memoria | [Carga progresiva](carga-progresiva.md) |
| Instalación del buque, CCRP, compensación y modos de navegación | [Buque propio y sensores](buque-propio.md) |
| Entrega de ecos, referencia radar y reloj de barrido | [Superposición radar](radar.md) |
| Informes AIS/radar, estados, historial y CPA/TCPA | [Contactos](contactos.md) |
| Clasificación de contactos, perfiles APP-6(D)/MIL-STD-2525D y SIDC | [Simbología militar](simbologia-militar.md) |
| Iconos, afiliaciones, estados y uso de cada entidad naval incorporada | [Catálogo militar visual](catalogo-militar.md) |
| Terminología geográfica, náutica y gráfica | [Glosario](glosario.md) |

## Referencia y mantenimiento

- [Cabeceras públicas](../include/enc/enc.h): declaraciones y valores iniciales.
- [Arquitectura](arquitectura.md): módulos, flujos de datos y diagramas editables.
- [Validación](validacion.md): pruebas reproducibles y alcance de las comprobaciones.
- [Mantenimiento y distribución](mantenimiento.md): CMake, versiones y empaquetado.
- [Migración a 0.3](version-0.3.md): cambios para consumidores de 0.2.
- [Ejemplos](../examples/README.md): qué aplicación estudiar según la función.

Las guías describen el comportamiento del código del repositorio. Las referencias
OMI/IHO permiten identificar las convenciones visuales adoptadas; no constituyen
una declaración de conformidad. El estado funcional se delimita en [alcance](alcance.md).
