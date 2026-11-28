#!/usr/bin/env python3
"""Comprueba enlaces y secciones locales, encabezados y separación entre API, motor y ejemplos."""
import json
from pathlib import Path
import re
import sys
import unicodedata
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[1]


def markdown_anchors(text):
    """Identificadores explícitos y slugs de encabezados según las reglas de GitHub."""
    prose = re.sub(r'```.*?```', '', text, flags=re.S)
    anchors = set(re.findall(r'<a\s+id=[\"\']([^\"\']+)[\"\']', prose))
    counts = {}
    for heading in re.findall(r'^#{1,6}\s+(.+?)\s*#*$', prose, flags=re.M):
        slug = ''.join(char for char in heading.lower().replace(' ', '-')
                       if unicodedata.category(char)[0] in 'LN' or char in '_-')
        count = counts.get(slug, 0)
        counts[slug] = count + 1
        anchors.add(slug if not count else f'{slug}-{count}')
    return anchors


def main():
    errors = []
    # Sólo se recorren directorios fuente: una compilación o instalación local no forma documentación.
    files = [p for p in ROOT.iterdir() if p.is_file() and p.suffix == '.md']
    files += [p for folder in ('docs', 'examples', 'assets', 'sample-charts')
              for p in (ROOT / folder).rglob('*.md')]
    for path in files:
        text = path.read_text(encoding='utf-8')
        prose = re.sub(r'```.*?```', '', text, flags=re.S)
        for match in re.finditer(r'!?\[[^\]]*\]\(([^\s)]+)(?:\s+"[^"]*")?\)', prose):
            link = unquote(match.group(1).strip('<>'))
            parsed = urlsplit(link)
            if parsed.scheme or parsed.netloc:
                continue
            target = path.parent / parsed.path if parsed.path else path
            if not target.exists():
                errors.append(f'{path.relative_to(ROOT)}: enlace inexistente: {link}')
            elif parsed.fragment and target.suffix == '.md':
                if parsed.fragment not in markdown_anchors(target.read_text(encoding='utf-8')):
                    errors.append(f'{path.relative_to(ROOT)}: sección inexistente: {link}')
        if re.search(r'/home/[^\s`]+', text):
            errors.append(f'{path.relative_to(ROOT)}: referencia externa al repositorio')
    for folder in ('src', 'include', 'tests', 'examples'):
        for path in (ROOT / folder).rglob('*'):
            if path.suffix not in ('.cpp', '.h'):
                continue
            text = path.read_text(encoding='utf-8')
            if not text.lstrip().startswith(('//', '/*')):
                errors.append(f'{path.relative_to(ROOT)}: falta encabezado explicativo')
            includes = re.findall(r'^\s*#include\s*[<"]([^">]+)', text, re.M)
            if folder in ('src', 'include') and any(re.search(r'GLFW|imgui|examples/|(?:contact|radar)_scenario', name, re.I) for name in includes):
                errors.append(f'{path.relative_to(ROOT)}: el motor depende de interfaz o generadores de ejemplos')
            if folder == 'include' and any(
                    re.search(r'^(?:GL/|EGL/|gdal|ogr|cpl_)|(?:^|/)detail/', name, re.I)
                    for name in includes):
                errors.append(f'{path.relative_to(ROOT)}: dependencia privada en API pública')
            if folder == 'examples' and any('detail/' in name for name in includes):
                errors.append(f'{path.relative_to(ROOT)}: ejemplo dependiente de cabecera privada')
    cmake = (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8')
    sdk_sources = re.search(r'add_library\(enc-viewer\s+STATIC(.*?)\)', cmake, re.S)
    if sdk_sources and re.search(r'examples/|imgui|(?:radar|contact)_scenario', sdk_sources.group(1), re.I):
        errors.append('CMakeLists.txt: el target SDK compila interfaz o generadores de sensores')
    try:
        json.loads((ROOT / 'CMakePresets.json').read_text(encoding='utf-8'))
    except (ValueError, OSError) as error:
        errors.append(str(error))
    for error in errors:
        print(error, file=sys.stderr)
    if not errors:
        print(f'Enlaces y secciones de {len(files)} documentos, encabezados y fronteras de módulos correctos.')
    return bool(errors)


if __name__ == '__main__':
    sys.exit(main())
