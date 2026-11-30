// generate_military_symbols.js — Exporta las variantes navales del generador fijado.
// No se ejecuta al compilar ni durante el uso del SDK.
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const root = path.resolve(__dirname, '..');
const source = path.join(__dirname, 'third_party/milsymbol/milsymbol.js');
const digest = crypto.createHash('sha256').update(fs.readFileSync(source)).digest('hex');
if (digest !== '1db10b819adca096cbd7391eaf6f978829670c86f2dcf896086019b8296a2ed1')
  throw new Error('La versión del generador no coincide con milsymbol npm 2.2.0.');
const ms = require(source);
const entries = JSON.parse(fs.readFileSync(path.join(root, 'assets/military/catalogue.json')));
const variants = [];
for (const standard of ['APP6', '2525']) {
  ms.setStandard(standard);
  for (const entry of entries)
    for (let affiliation = 0; affiliation < 7; ++affiliation)
      for (let status = 0; status < 2; ++status) {
        const sidc = `100${affiliation}${entry.set}${status}000${entry.code}0000`;
        const symbol = new ms.Symbol(sidc, {size: 40});
        if (!symbol.validIcon) throw new Error(`Símbolo sin icono: ${sidc}`);
        // El anclaje geográfico queda siempre en el centro de la tesela, incluso
        // cuando el marco subsuperficial es asimétrico. Margen transparente >=2 px.
        const anchor = symbol.getAnchor();
        const extent = Math.max(anchor.x, symbol.width-anchor.x, anchor.y, symbol.height-anchor.y);
        const scale = Math.min(1, 29 / extent);
        const svg = symbol.asSVG().replace('<svg ', `<svg x="${32-anchor.x*scale}" y="${32-anchor.y*scale}" `)
          .replace(/width="[^"]+"/, `width="${symbol.width*scale}"`)
          .replace(/height="[^"]+"/, `height="${symbol.height*scale}"`);
        variants.push({standard, set: entry.set, code: entry.code, affiliation, status, sidc, svg});
      }
}
process.stdout.write(JSON.stringify(variants));
