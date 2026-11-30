# Contactos con simbología APP-6 y MIL-STD-2525

El SDK permite elegir la presentación náutica habitual o un perfil militar naval.
La clasificación la entrega la aplicación; la biblioteca representa sus símbolos,
mantiene las consultas y conserva el seguimiento e historial de contactos.
El [catálogo detallado y visual](catalogo-militar.md) muestra **cada entidad
incorporada**, su uso y sus 28 variantes de afiliación, estado y perfil.

## Perfiles y alcance

| `ContactSymbology` | Alcance |
| --- | --- |
| `Nautical` | Presentación AIS/radar existente; valor inicial. |
| `APP6D` | Subconjunto naval APP-6(D), código numérico SIDC v10. |
| `MILSTD2525D` | Subconjunto naval MIL-STD-2525D, código numérico SIDC v10. |

Son 51 entidades de superficie marítima y subsuperficie, siete afiliaciones y dos
estados: 1.428 combinaciones entre ambos perfiles. Ambos catálogos incluyen las
mismas entidades; muchos dibujos coinciden y comparten su recurso. La selección
del perfil se conserva explícitamente para resolverlos e identificar la presentación.

No se implementan catálogos completos, ediciones E, dominios aéreo/terrestre/espacial,
gráficos multipunto, modificadores de función/propulsión, amplificadores, contextos
de ejercicio/simulación ni SIDC alfanuméricos antiguos. El motor de contactos
conserva su modelo horizontal WGS84 y sus límites de velocidad; elegir un icono
subsuperficial no añade profundidad ni un modelo de seguimiento tridimensional.

## Clasificación y significado

Los tipos públicos se encuentran en [`military.h`](../include/enc/military.h).

| Campo de `MilitarySymbol` | Valores o contrato |
| --- | --- |
| `domain` | `SeaSurface` (conjunto 30) o `SeaSubsurface` (35). |
| `entityCode` | Seis dígitos ASCII; consultar códigos y usos en el catálogo. `000000` es genérico. |
| `affiliation` | `Pending`, `Unknown`, `AssumedFriend`, `Friend`, `Neutral`, `Suspect`, `Hostile`. |
| `status` | `Present` o `Planned`; ubicación presente o prevista. |

La identidad se expresa mediante marco y color: familias amarillas para
pendiente/desconocido, azules para amigo/presunto amigo, verdes para neutral y
rojas para sospechoso/hostil. La forma del marco depende del dominio.
Los marcos discontinuos pueden representar identidad pendiente/presunta/sospechosa
o estado previsto; no indican por sí solos pérdida del seguimiento.
Las entidades civiles pueden usar relleno magenta según el perfil del generador;
el marco sigue expresando su afiliación. No interpretar el relleno magenta como
una afiliación adicional. Las láminas muestran estos casos para cada entidad.

`Contact::source` sigue identificando AIS, radar o asociación. `Contact::state`
sigue identificando seguimiento dormido/activo/en adquisición/perdido.
`Contact::dangerous` y CPA/TCPA expresan peligro de navegación. Ninguno de esos
campos asigna afiliación militar. Un buque amigo puede resultar peligroso por
aproximación y un contacto hostil puede no presentar peligro de colisión.

## Integración

Fragmento con un `enc::Viewer viewer` creado por la aplicación:

```cpp
auto settings = viewer.contactSettings();
settings.symbology = enc::ContactSymbology::APP6D;
const auto configured = viewer.configureContacts(settings);
if (!configured) {
    // Registrar configured.message y no continuar con esta configuración.
    return;
}

enc::Contact contact;
contact.id = "radar:fragata-01";
contact.source = enc::ContactSource::Radar;
contact.state = enc::ContactState::Activated;
contact.position = {-71.03, 42.36};
contact.courseOverGround = 210;
contact.speedOverGround = 12;
contact.military = enc::MilitarySymbol{
    enc::MilitaryDomain::SeaSurface, "120204",
    enc::MilitaryAffiliation::Friend, enc::MilitaryStatus::Present};
const auto accepted = viewer.upsertContacts({contact});
// Comprobar accepted antes de continuar.
```

Para cambiar a MIL-STD-2525D, configurar `settings.symbology` con `MILSTD2525D`.
El perfil se aplica a toda la capa; no hay un perfil diferente por contacto.
Volver a `Nautical` conserva la clasificación almacenada.

`upsertContacts()` valida la clasificación incluso en modo náutico. Un enum
inválido o un código mal formado rechaza **todo el lote**, sin modificar registros.
Un código decimal de entidad no incorporado se acepta con respaldo genérico.
La ausencia de `Contact::military` produce un contacto de superficie genérico
desconocido; no se infiere una plataforma civil por el origen AIS.

## SIDC, catálogo y respaldo

```cpp
const auto decoded = enc::militarySymbolFromSidc(
    enc::ContactSymbology::MILSTD2525D, "10033000001202040000");
if (decoded) {
    contact.military = decoded.value; // Fragata amiga, presente, superficie.
    const auto resolved = enc::resolveMilitarySymbol(
        enc::ContactSymbology::APP6D, decoded.value);
    // Comprobar resolved antes de utilizar su valor.
}
const auto catalogue = enc::militarySymbolCatalogue(enc::ContactSymbology::APP6D);
```

El SIDC admitido tiene 20 dígitos y esta estructura:

| Posiciones, desde 1 | Campo admitido |
| --- | --- |
| 1–2 | Versión `10`. |
| 3 | Contexto real `0`. |
| 4 | Afiliación `0`–`6`, en el orden del enum. |
| 5–6 | Conjunto `30` o `35`. |
| 7 | Estado `0` presente o `1` previsto. |
| 8–10 | Sin indicadores/amplificadores: `000`. |
| 11–16 | Código de entidad. |
| 17–20 | Sin modificadores: `0000`. |

La cadena no basta para elegir APP-6(D) frente a MIL-STD-2525D: conservar también
el perfil. Una longitud o carácter inválido devuelve `InvalidArgument`; campos
bien formados fuera del perfil devuelven `Unsupported`. No se eliminan modificadores
para aparentar que se admite un símbolo distinto.

`militarySymbolSidc()` codifica la **clasificación solicitada**, incluso si la
entidad aún no tiene icono. `resolveMilitarySymbol()` devuelve:

- `requested`: clasificación original, sin pérdida de datos.
- `rendered`: clasificación efectiva, con `entityCode="000000"` si hay respaldo.
- `sidc`: código efectivo del dibujo.
- `entry`: nombre, dominio, código y explicación del dibujo.
- `fallback`: indica si la entidad solicitada no está incorporada.

El respaldo conserva dominio, afiliación y estado; no cambia a un buque de otra
clase ni a otra identidad. `ContactInfo::militarySymbol` expone esa misma resolución
en modo militar y permanece vacío en modo náutico. Todas estas funciones y consultas
son de CPU y no necesitan OpenGL. `militarySymbolCatalogue(Nautical)` devuelve
una colección vacía; las conversiones y resolución con ese perfil devuelven `Unsupported`.

## Presentación y seguimiento

- Los símbolos militares permanecen orientados con la pantalla para mantener
  legibles sus iconos; los vectores siguen mostrando el movimiento geográfico.
- El peligro de aproximación usa un anillo rojo externo. La afiliación conserva
  su marco y color, incluso durante el parpadeo del aviso.
- La pérdida usa una cruz superpuesta; su reconocimiento conserva las reglas
  de retirada visual descritas en [contactos](contactos.md#reloj-pérdida-y-reconocimiento).
- Las etiquetas `AIS`, `RAD` y `ASSOC` indican la fuente; `ACQ` indica adquisición
  y `?` indica una entidad reemplazada por el marco genérico.
- Se conservan filtros, selección, nombres, historial y vectores. La silueta real
  de contactos sólo se dibuja en modo náutico. El modo militar usa el mismo tamaño
  para contactos dormidos y activos y respeta su visibilidad.
- Los colores de identidad se conservan de día y de noche. El dibujo no gira con
  HDG/COG y no cambia los informes, la asociación ni CPA/TCPA.

Las teselas incorporadas de 64×64 se dibujan en 40 píxeles lógicos multiplicados
por `symbolScale`. No son vectores infinitamente escalables: grandes ampliaciones
o densidades altas pueden suavizar bordes. El atlas 2048×1472 ocupa unos 11,5 MiB
de RGBA en CPU y una textura equivalente por instancia que lo utilice; se carga
de forma diferida. `releaseGraphicsResources()` libera la textura y permite
reconstruirla desde CPU, como las demás capas. No se requieren archivos externos,
fuentes, JavaScript, Node ni conexión de red en ejecución.

## Ejemplos y validación

```sh
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --app6
./build/dev/examples/viewer/enc-viewer-demo ./sample-charts --mil2525 --night
```

Ambas opciones activan el escenario de contactos con clasificaciones sintéticas
explícitas. **F7** alterna náutico → APP-6(D) → MIL-STD-2525D en el visor y en
`enc-showcase`. El catálogo visual se consulta en esta documentación; la tecla L
continúa mostrando el catálogo náutico existente.

Las pruebas verifican conversiones de las 1.428 combinaciones, códigos conocidos,
respaldo, rechazo de campos no soportados, transacciones y separación entre
afiliación, origen y peligro. La validación gráfica comprueba color, anclaje,
variación de iconos, día/noche, selección y reconstrucción de recursos.

Los iconos se derivan de milsymbol 2.2.0 (MIT); consultar
[procedencia y regeneración](../assets/military/README.md). Las referencias son
[APP-6 en el repositorio NATO](https://coi.nato.int/EWCOI/EW%20COI%20Shared%20Documents/WGs/NEWWG/EW%20Info%20Exchange%20Requirements%20Panel%20%28IERP%29/01_Governing%20Documents/Publications/APP-06%20NATO%20Symbology/APP-06%20EDE%20V1%20E.pdf)
para el marco general y [MIL-STD-2525 en ASSIST](https://quicksearch.dla.mil/qsDocDetails.aspx?ident_number=114934)
para su historial de ediciones. Implementar este subconjunto no declara conformidad
completa con los estándares ni certificación ECDIS/WECDIS.
