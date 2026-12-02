"""Fetch only pinned upstream LVGL source/license; never trust archive paths."""
import hashlib
import json
import tarfile
import urllib.request
from pathlib import Path, PurePosixPath

ROOT = Path(__file__).resolve().parents[1]
LOCK = json.loads((ROOT / 'tools/lvgl.lock.json').read_text())


def prepare():
    cache = ROOT / 'out/deps'
    cache.mkdir(parents=True, exist_ok=True)
    archive = cache / 'lvgl-74d0a81.tar.gz'
    if not archive.exists():
        temporary = archive.with_suffix('.download')
        urllib.request.urlretrieve(LOCK['url'], temporary)
        if hashlib.sha256(temporary.read_bytes()).hexdigest() != LOCK['sha256']:
            raise ValueError('LVGL download SHA256 mismatch')
        temporary.replace(archive)
    return extract(archive, cache / 'lvgl')


def extract(archive, destination):
    if hashlib.sha256(Path(archive).read_bytes()).hexdigest() != LOCK['sha256']:
        raise ValueError('LVGL archive SHA256 mismatch')
    destination = Path(destination)
    sources = []
    prefix = 'lvgl-' + LOCK['commit']
    with tarfile.open(archive, 'r:gz') as tar:
        for member in tar:
            path = PurePosixPath(member.name)
            if path.is_absolute() or '..' in path.parts or path.parts[0] != prefix:
                raise ValueError('unsafe LVGL archive path')
            relative = path.relative_to(prefix)
            if not member.isfile():
                if member.issym() or member.islnk():
                    raise ValueError('LVGL archive links are not allowed')
                continue
            if not (relative.parts[0] == 'src' or str(relative) in ('lvgl.h', 'LICENCE.txt')):
                continue
            target = destination.joinpath(*relative.parts)
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(tar.extractfile(member).read())
            if relative.suffix == '.c':
                sources.append(target)
    if not (destination / 'LICENCE.txt').exists() or not sources:
        raise ValueError('incomplete LVGL source archive')
    return destination, sorted(sources)


if __name__ == '__main__':
    path, sources = prepare()
    print(f'LVGL {LOCK["version"]} {LOCK["commit"]}: {len(sources)} sources in {path}')
