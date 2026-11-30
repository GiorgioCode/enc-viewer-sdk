#!/usr/bin/env python3
"""Genera atlas, metadatos C++ y catálogo visual desde una única fuente naval.

Requiere Node.js, rsvg-convert y Pillow sólo para regeneración, nunca al consumir
el SDK. No descarga recursos. Usar --check para verificar los archivos generados.
"""
import argparse
import hashlib
import html
import io
import itertools
import json
from pathlib import Path
import shutil
import struct
import subprocess
import re
import xml.etree.ElementTree as ET
from functools import lru_cache

from PIL import Image
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen

ROOT = Path(__file__).resolve().parents[1]
AFFILIATIONS = ['Pendiente', 'Desconocido', 'Presunto amigo', 'Amigo', 'Neutral', 'Sospechoso', 'Hostil']


def generate(node, rasterizer):
    entries = json.loads((ROOT / 'assets/military/catalogue.json').read_text())
    variants = json.loads(subprocess.check_output([node, str(ROOT / 'tools/generate_military_symbols.js')]))
    font_path = ROOT / 'tools/third_party/milsymbol/DejaVuSans-Bold.ttf'
    if hashlib.sha256(font_path.read_bytes()).hexdigest() != 'b184b89e3c1075f22f6b71575b6fc20d4972b3cfd3b23322ca6fd596dcaef167':
        raise ValueError('La fuente fijada no coincide con DejaVu Sans Bold.')
    font = TTFont(font_path)
    glyphs, cmap = font.getGlyphSet(), font.getBestCmap()

    @lru_cache(maxsize=None)
    def outline_text(match_text):
        text = ET.fromstring(match_text)
        scale = float(text.attrib['font-size']) / font['head'].unitsPerEm
        names = [cmap[ord(char)] for char in text.text]
        advance = sum(font['hmtx'][name][0] for name in names)
        x = float(text.attrib['x']) - advance * scale / 2
        y = float(text.attrib['y'])
        pen = SVGPathPen(glyphs)
        for name in names:
            glyphs[name].draw(TransformPen(pen, (scale, 0, 0, -scale, x, y)))
            x += font['hmtx'][name][0] * scale
        return (f'<path d="{pen.getCommands()}" fill="{text.attrib["fill"]}" '
                f'stroke="{text.attrib["stroke"]}" stroke-width="{text.attrib["stroke-width"]}"/>')

    for variant in variants:
        variant['svg'] = re.sub(r'<text\b[^>]*>.*?</text>', lambda m: outline_text(m.group()), variant['svg'])
    unique, indices, tiles = {}, [], []
    for variant in variants:
        svg = variant['svg']
        if svg not in unique:
            unique[svg] = len(tiles)
            tiles.append(svg)
        indices.append(unique[svg])
    if len(tiles) > 1024:
        raise ValueError('El catálogo excede el atlas 2048x2048; dividir en páginas antes de ampliarlo.')
    width, height = 2048, ((len(tiles) + 31) // 32) * 64
    sheet = ''.join(f'<g transform="translate({i % 32 * 64},{i // 32 * 64})">{svg}</g>'
                    for i, svg in enumerate(tiles))
    atlas_svg = f'<svg xmlns="http://www.w3.org/2000/svg" width="{width}" height="{height}">{sheet}</svg>'
    # Las letras internas ya son trazados de la fuente fijada: ningún sistema
    # sustituye Arial o cambia los iconos según las fuentes instaladas.
    png = subprocess.check_output([rasterizer], input=atlas_svg.encode())
    rgba = Image.open(io.BytesIO(png)).convert('RGBA')
    pixels = list(rgba.getdata())
    encoded = bytearray(struct.pack('<II', width, height))
    for pixel, group in itertools.groupby(pixels):
        count = sum(1 for _ in group)
        while count:
            run = min(count, 255)
            encoded.extend((run, *pixel))
            count -= run
    outputs = {'assets/military/atlas.rle': bytes(encoded)}
    cpp = '// military_catalogue.inc — Generado por tools/generate_military_catalogue.py; no editar.\n'
    cpp += 'constexpr MilitaryEntry kMilitaryEntries[] = {\n'
    for entry in entries:
        domain = 'SeaSurface' if entry['set'] == '30' else 'SeaSubsurface'
        strings = ', '.join(json.dumps(entry[key], ensure_ascii=False) for key in ['code', 'name', 'description'])
        cpp += f'    {{MilitaryDomain::{domain}, {strings}}},\n'
    cpp += '};\nconstexpr unsigned short kMilitaryTiles[] = {\n'
    for i in range(0, len(indices), 28):
        cpp += '    ' + ', '.join(map(str, indices[i:i+28])) + ',\n'
    cpp += '};\n'
    outputs['src/detail/military_catalogue.inc'] = cpp.encode()
    doc = '# Catálogo visual naval APP-6(D) y MIL-STD-2525D\n\n'
    doc += ('Este catálogo enumera **todas las entidades incorporadas al SDK**, no el catálogo completo de los estándares. '
            f'Incluye {len(entries)} entidades, siete afiliaciones y dos estados en cada perfil: '
            f'**{len(variants)} combinaciones seleccionables**. Las figuras y el atlas del renderizador se generan juntos.\n\n'
            'Consultar [integración y límites](simbologia-militar.md) antes de asignar códigos. '
            'Los perfiles comparten muchos iconos; no se introducen diferencias artificiales entre ellos.\n\n'
            'Cada lámina muestra siete columnas: pendiente, desconocido, presunto amigo, amigo, neutral, sospechoso y hostil. '
            'Las cuatro filas corresponden a APP-6(D) presente, APP-6(D) previsto, MIL-STD-2525D presente y MIL-STD-2525D previsto. '
            'El trazo discontinuo también puede expresar identidad pendiente, presunta o sospechosa; no implica pérdida del sensor.\n\n'
            '| Dominio | Entidad | Símbolo y uso |\n| --- | --- | --- |\n')
    for entry in entries:
        doc += f'| {entry["set"]} | `{entry["code"]}` | [{entry["name"]}](#simbolo-{entry["set"]}-{entry["code"]}) |\n'
    for entity_index, entry in enumerate(entries):
        key = f'{entry["set"]}-{entry["code"]}'
        pieces = ['<rect width="1050" height="360" fill="#f5f5f0"/>',
                  '<g font-family="sans-serif" fill="#172c38" font-size="13">']
        for a, name in enumerate(AFFILIATIONS):
            pieces.append(f'<text x="{260+a*112}" y="24" text-anchor="middle">{name}</text>')
        for standard in range(2):
            for status in range(2):
                row = standard * 2 + status
                label = ('APP-6(D)' if standard == 0 else 'MIL-STD-2525D') + (' / presente' if status == 0 else ' / previsto')
                y = 40 + row * 78
                pieces.append(f'<text x="16" y="{y+36}">{label}</text>')
                for affiliation in range(7):
                    index = (standard * len(entries) + entity_index) * 14 + affiliation * 2 + status
                    tile = variants[index]['svg']
                    pieces.append(f'<g transform="translate({228+affiliation*112},{y})">{tile}</g>')
        pieces.append('</g>')
        plate = '<svg xmlns="http://www.w3.org/2000/svg" width="1050" height="360" viewBox="0 0 1050 360">'
        plate += f'<title>{html.escape(entry["name"])}: afiliaciones y estados en ambos perfiles</title>'
        plate += ''.join(pieces) + '</svg>\n'
        outputs[f'docs/images/military/{key}.svg'] = plate.encode()
        doc += (f'\n<a id="simbolo-{key}"></a>\n\n## {entry["name"]}\n\n'
                f'**Dominio:** {"superficie marítima" if entry["set"] == "30" else "subsuperficie"} '
                f'(`{entry["set"]}`). **Entidad:** `{entry["code"]}`.\n\n'
                f'{entry["description"]}\n\n'
                f'![{entry["name"]}: las 28 variantes soportadas](images/military/{key}.svg)\n')
    outputs['docs/catalogo-militar.md'] = doc.encode()
    print(f'{len(entries)} entidades, {len(variants)} variantes, {len(tiles)} teselas únicas; atlas {width}x{height}.')
    return outputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--node', default=shutil.which('node'))
    parser.add_argument('--rsvg-convert', default=shutil.which('rsvg-convert'))
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    if not args.node or not args.rsvg_convert:
        parser.error('Se requieren Node.js y rsvg-convert para regenerar.')
    outputs = generate(args.node, args.rsvg_convert)
    outdated = []
    for name, data in outputs.items():
        path = ROOT / name
        if args.check:
            if not path.exists() or path.read_bytes() != data:
                outdated.append(name)
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)
    if outdated:
        raise SystemExit('Archivos desactualizados: ' + ', '.join(outdated))


if __name__ == '__main__':
    main()
