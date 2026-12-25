"""Bundle the same catalog, credited reference photos and character art for offline sharing."""
from base64 import b64encode
from hashlib import sha256
import json
from pathlib import Path

root = Path(__file__).resolve().parent
guide = root / 'guide'
page = (guide / 'index.html').read_text(encoding='utf-8')
catalog = (guide / 'catalog.js').read_text(encoding='utf-8')
rows = json.loads(catalog.split('=', 1)[1].strip().rstrip(';'))
script = (guide / 'guide.js').read_text(encoding='utf-8')


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('Unexpected guide template: ' + old)
    return text.replace(old, new)


def inline(directory, suffix, mime):
    items = []
    for n, row in enumerate(rows):
        if row['id'] != n or not all(row[x] for x in ('artist', 'license', 'original', 'licenseUrl')):
            raise ValueError('Missing credits or unexpected index at ' + str(n))
        image = (guide / directory / f'{n}.{suffix}').read_bytes()
        items.append('data:image/' + mime + ';base64,' + b64encode(image).decode('ascii'))
    return json.dumps(items)


script = replace_once(script, "'marks/'+now+'.png'", 'marks[now]')
script = replace_once(script, "'marks/'+a.id+'.png'", 'marks[a.id]')
script = replace_once(script, "'photos/'+now+'.jpg'", 'photos[now]')
code = "\n".join([catalog, 'const marks=' + inline('marks', 'png', 'png') + ';',
                  'const photos=' + inline('photos', 'jpg', 'jpeg') + ';', script])
if '</script' in code.lower():
    raise ValueError('Unexpected inline script closing tag')
digest = b64encode(sha256(code.encode('utf-8')).digest()).decode('ascii')
page = replace_once(page, "img-src 'self' file:; script-src 'self' file:",
                    "img-src data:; script-src 'sha256-" + digest + "'")
page = replace_once(page, '<script src="catalog.js"></script><script src="guide.js"></script>',
                    '<script>' + code + '</script>')
out = root / 'build' / 'SeaWindow-Guide.html'
out.parent.mkdir(exist_ok=True)
out.write_bytes(page.encode('utf-8'))
print(f'{len(rows)} species, offline guide saved to {out.name}')
