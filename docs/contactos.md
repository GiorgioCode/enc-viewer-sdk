# Contactos AIS y radar

El módulo de contactos presenta informes ya procesados por la aplicación. Mantiene
identificadores, estados, selección e historial, y calcula magnitudes relativas
al buque propio. Su estado es independiente de las cartas ENC y de los ecos PPI.
Los tipos se declaran en [`contacts.h`](../include/enc/contacts.h); las operaciones
se realizan mediante `Viewer`.

La presentación inicial es náutica. También se pueden seleccionar perfiles
navales APP-6(D) o MIL-STD-2525D, con clasificación por contacto y conversión SIDC.
Consultar [simbología militar](simbologia-militar.md) y su
[catálogo visual detallado](catalogo-militar.md). La afiliación militar es
independiente del origen AIS/radar y del peligro CPA/TCPA.

![Contactos AIS, radar y asociados](images/contacts-demo.png)

## Identidad, fuente y estado

Cada `Contact` necesita un `id` estable, no vacío y de hasta 128 bytes. Conviene
incluir el origen en la clave, por ejemplo `ais:366000001` o `radar:18`, para evitar
colisiones entre adaptadores. `mmsi`, `name` y `associatedId` son metadatos; no
identifican ni fusionan registros automáticamente.

| Fuente | Estados aceptados | Significado |
| --- | --- | --- |
| `AIS` | `Sleeping`, `Activated`, `Lost` | Informe AIS con presentación dormida, activada o perdida. |
| `Radar` | `Acquiring`, `Activated`, `Lost` | Blanco adquirido o seguido por el sistema externo. |
| `Associated` | `Activated`, `Lost` | Asociación AIS/radar ya resuelta por la aplicación. |

Seleccionar un AIS dormido, o evaluarlo como peligroso, lo presenta activado sin
reescribir el informe original. El SDK no decodifica AIS/NMEA, no adquiere blancos
a partir del PPI y no correlaciona sensores.

## Informes y unidades

| Campo | Contrato |
| --- | --- |
| `position` | WGS84, longitud/latitud en grados. |
| `heading`, `courseOverGround` | Grados verdaderos en `[0, 360)`. HDG orienta el símbolo; COG se usa como alternativa visual si falta HDG. |
| `speedOverGround` | 0–200 nudos. |
| `rateOfTurn` | Grados/minuto, positivo a estribor, hasta ±720; indicador de giro. |
| `dimensions` | Distancias no negativas hacia proa, popa, babor y estribor desde la posición reportada, en metros. |
| `timestampSeconds` | Tiempo local de `contactTime()`. Si se omite se toma el tiempo actual. |
| `dangerous` | Evaluación externa, combinada con la automática cuando está habilitada. |
| `military` | Clasificación opcional de dominio, entidad, afiliación y estado; se conserva también en modo náutico. |

Los datos opcionales desconocidos deben omitirse. No reemplazar HDG o velocidad
ausentes por cero. Las dimensiones de contactos se refieren a su posición reportada;
no utilizan el sistema desde popa de la instalación del [buque propio](buque-propio.md).

Con `viewer` creado, este fragmento entrega un contacto y configura su presentación:

```cpp
enc::Contact contact;
contact.id = "ais:366000001";
contact.source = enc::ContactSource::AIS;
contact.state = enc::ContactState::Activated;
contact.mmsi = "366000001";
contact.name = "Águila";
contact.position = {-71.03, 42.36};
contact.heading = 210;
contact.courseOverGround = 205;
contact.speedOverGround = 6;
contact.dimensions = enc::ContactDimensions{65, 15, 7, 7};
const auto accepted = viewer.upsertContacts({contact});

// Comprobar accepted antes de continuar.
auto settings = viewer.contactSettings();
settings.vectorMinutes = 6;
settings.automaticDanger = true;
settings.cpaLimitNm = 0.5;
settings.tcpaLimitMinutes = 12;
const auto configured = viewer.configureContacts(settings);
```

`upsertContacts()` valida el lote completo antes de aplicarlo. Rechaza IDs repetidos,
estados incompatibles, números inválidos, marcas futuras o anteriores al último
informe del mismo ID y capacidad excedida. Los IDs ausentes del lote permanecen
registrados. `removeContact()` y `clearContacts()` son las operaciones de retirada.

## Reloj, pérdida y reconocimiento

La aplicación avanza el tiempo con `advanceContacts(dt)` o con `advance(dt)`, que
actualiza también radar. No utilizar ambos para el mismo intervalo. El reloj
continúa con la capa oculta; `render()` no avanza el tiempo ni extrapola posiciones.

`timestampSeconds` debe pertenecer a ese reloj, estar entre cero y el tiempo actual
y no retroceder respecto del informe anterior. Un adaptador que recibe UTC u otro
reloj debe hacer la conversión. Omitir la marca equivale a fechar el informe en el
momento de entrega, lo que puede ocultar latencia de recepción.

Al superar `lostAfterSeconds`, inicialmente 180 s, el estado evaluado pasa a `Lost`.
Un informe posterior vigente puede recuperarlo. Peligro, pérdida y adquisición
automática tienen indicaciones visuales; `acknowledgeContact(id)` reconoce las
condiciones presentes:

- Reconocer peligro no elimina la condición peligrosa.
- Reconocer pérdida oculta el contacto, pero conserva sus datos hasta retirarlo.
- Una condición que desaparece y vuelve a producirse requiere un reconocimiento nuevo.

La aplicación sigue siendo responsable de notificaciones, alertas sonoras y
registro de eventos. El módulo no implementa gestión de alertas de puente.

## Vectores e historial

Los vectores representan COG/SOG sobre el fondo. El modo inicial es `True`; el
modo `Relative` resta la velocidad propia y exige COG/SOG del buque propio. Debe
entregarse una solución propia válida antes de habilitarlo. Mientras permanezca
activo, una actualización que retire esa velocidad propia será rechazada.
La leyenda indica modo, horizonte y referencia `GROUND`.

Las posiciones pasadas se obtienen por muestreo temporal e interpolación entre
informes recibidos. No son mediciones adicionales del sensor. Por defecto se
conservan 32 puntos a intervalos de 30 s. Cambiar el intervalo o recuperar un
contacto perdido reinicia su historial para no unir tramos sin continuidad.

La silueta real requiere dimensiones y HDG y aparece cuando su longitud supera
24 píxeles en pantalla. Es un criterio distinto del umbral físico configurable
del buque propio. Los colores semánticos de tráfico se conservan de día y de noche;
la paleta roja nocturna del PPI corresponde a otra capa.

## Evaluación CPA/TCPA

Con posición propia se calculan distancia y demora. Para CPA/TCPA hacen falta
COG/SOG de ambos buques. La evaluación utiliza un plano local y velocidad constante;
no incorpora ROT ni maniobras futuras.

- CPA se expresa en millas náuticas y TCPA en minutos.
- Un TCPA negativo indica que el mínimo calculado pertenece al pasado.
- Con velocidad relativa nula se utiliza la distancia actual como CPA y TCPA igual a cero.
- `automaticDanger=true` activa peligro cuando CPA y TCPA cumplen ambos umbrales
  en el horizonte futuro configurado. No se aplica a contactos perdidos.
- `Contact::dangerous` permite añadir una evaluación externa; el reconocimiento no la desactiva.

Esta aproximación no constituye un sistema anticolisión validado. El cálculo de
CPA/TCPA y la [predicción del buque propio](buque-propio.md#prediccion) son modelos
distintos; una curva propia visible no modifica automáticamente el CPA de contactos.

## Configuración, consultas y selección

| Parámetro | Valor inicial | Observación |
| --- | --- | --- |
| `capacity` | 1000 | Configurable entre 1 y 10000, sin bajar del número ya registrado. |
| `vectorMinutes` | 6 | Horizonte entre 0 y 60 minutos. |
| `lostAfterSeconds` | 180 | Debe ser positivo. |
| `historyIntervalSeconds`, `historyPoints` | 30, 32 | Intervalo positivo; hasta 256 puntos. |
| `automaticDanger` | `false` | CPA/TCPA puede consultarse sin activar peligro automático. |
| `cpaLimitNm`, `tcpaLimitMinutes` | 0.5, 12 | Umbrales no negativos. |
| `showSleeping`, `sleepingRangeNm` | `true`, 0 | Cero desactiva el filtro por distancia. |
| `symbology` | `Nautical` | También admite `APP6D` y `MILSTD2525D`; un perfil para toda la capa. |

`contactLayerInfo()` informa cantidades, capacidad y proximidad al límite (90 %).
La capacidad máxima aceptada no garantiza una frecuencia de cuadro determinada.

`contacts()` y `contact(id)` devuelven copias del informe y estado evaluado: edad,
visibilidad, reconocimiento, magnitudes relativas e historial. `pickContacts()`
consulta contactos visibles dentro de una tolerancia lógica respecto de su punto
de referencia y los ordena por distancia al cursor, incluso durante la fase apagada
del parpadeo. `selectContact()` no afecta a la selección de objetos ENC.

Los filtros de AIS dormidos no ocultan contactos seleccionados o peligrosos.
Ocultar toda la capa conserva datos y reloj. Cargar o descargar cartas conserva
contactos e identificadores. La capa de buque propio tiene visibilidad independiente.

<a id="presentacion-y-trazabilidad"></a>

## Presentación y trazabilidad

La referencia visual es el anexo 1 de
[OMI SN.1/Circ.243/Rev.2 y Corr.1](https://wwwcdn.imo.org/localresources/en/OurWork/Safety/Documents/IMO%20Documents%20related%20to/SN.1-Circ.243-Rev.2%20%2B%20Corr.1.pdf).
La tabla delimita la implementación del repositorio; no acredita conformidad normativa.

| Referencia | Subconjunto representado | No implementado por este módulo |
| --- | --- | --- |
| Tabla 1, buque propio | Doble círculo, casco, CCRP, antena, líneas y predicción. | Traza histórica propia y dinámica del buque. |
| Tabla 2, radar | Blanco seguido, adquisición, peligro, pérdida, selección y vector. | Adquisición y seguimiento desde vídeo. |
| Tabla 3, AIS | Dormido/activo, orientación, ausencia de HDG, giro, peligro y pérdida. | AIS AtoN, AIS-SART y presentación SAR específica. |
| Tabla 4, asociados | Presentación AIS o radar con indicación de asociación. | Correlación automática de fuentes. |
| Historial y prueba | Puntos temporales y marca `testTarget`. | Autocomprobación del equipo y reconstrucción de datos no recibidos. |

Los trazos y colores son propios, sin calibración fotométrica normativa. La
presentación cartográfica se describe por separado en [visualización](visualizacion.md).
El [ejemplo avanzado](../examples/advanced/README.md) y el
[visor](../examples/viewer/README.md) permiten inspeccionar estados con informes
sintéticos, sin una conexión AIS o radar.
