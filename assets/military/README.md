# Recursos de simbología militar naval

`atlas.rle` contiene las imágenes RGBA incorporadas al SDK. `catalogue.json` es
la lista mantenida de entidades, nombres y usos en español. El catálogo implementa
un subconjunto naval de **APP-6(D)** y **MIL-STD-2525D**, con siete afiliaciones y
estados presente/previsto. No incluye los catálogos completos ni ediciones E.

Los iconos se generan mediante **milsymbol, paquete npm 2.2.0**, de Måns Beckman
y colaboradores, con licencia MIT. Se conserva el generador publicado sin cambios
en `tools/third_party/milsymbol/milsymbol.js`; su propiedad interna `version`
declara 2.0.0, mientras que el paquete publicado declara 2.2.0. La regeneración
verifica el SHA-256 del archivo, no esa propiedad interna.

- Paquete: https://registry.npmjs.org/milsymbol/-/milsymbol-2.2.0.tgz
- Fuente: https://github.com/spatialillusions/milsymbol/tree/v2.2.0
- SHA-256 de `milsymbol.js`: `1db10b819adca096cbd7391eaf6f978829670c86f2dcf896086019b8296a2ed1`.
- Licencia original: `tools/third_party/milsymbol/LICENSE.txt`; instalada como `MILSYMBOL-LICENSE.txt`.

Las letras internas se convierten a trazados usando la copia original de
**DejaVu Sans Bold** incluida junto al generador, con SHA-256
`b184b89e3c1075f22f6b71575b6fc20d4972b3cfd3b23322ca6fd596dcaef167`.
Se conserva el aviso Bitstream/DejaVu en `assets/FONT-LICENSE.txt`, incluido
también en el paquete instalado. Las láminas SVG y el atlas usan esos mismos
trazados, sin sustituciones de fuentes en sus iconos. El TTF y JavaScript sólo
se distribuyen en el paquete fuente; no se instalan ni ejecutan en el consumidor.

## Regenerar

Se necesitan Node.js, Python con Pillow y fontTools, y `rsvg-convert` de librsvg.
Las versiones usadas inicialmente son Node 22.12.0, Pillow 11.2.1,
fontTools 4.61.1 y librsvg 2.62.3. Diferencias en el rasterizador pueden cambiar
los píxeles de borde; revisar los cambios generados al actualizarlo.

```sh
python3 tools/generate_military_catalogue.py
python3 tools/generate_military_catalogue.py --check
```

No se descarga nada durante la regeneración. El script produce conjuntamente
`src/detail/military_catalogue.inc`, `atlas.rle`, `docs/catalogo-militar.md` y
las 51 láminas SVG de `docs/images/military/`. No editar esos resultados a mano.
La representación se comparte entre perfiles cuando sus iconos coinciden.

El formato RLE contiene ancho y alto como enteros little-endian de 32 bits,
seguidos por registros de cinco bytes: longitud de repetición (1–255), R, G, B, A.
Las teselas son de 64×64 píxeles, en 32 columnas; la asignación está en el `.inc`.
El atlas se decodifica en CPU y se sube a GPU sólo al dibujar contactos militares.

La adopción del generador y estas pruebas no constituyen certificación normativa.
Consultar [contratos y alcance](../../docs/simbologia-militar.md).
