"""Exercise only the distributed SDK in a fresh directory, including spaces."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import subprocess
import sys
import zipfile


def validate(archive,destination):
    destination.mkdir(parents=True,exist_ok=False)
    sdk=destination/'SDK externo';sdk.mkdir()
    with zipfile.ZipFile(archive) as z:
        if z.testzip() is not None:raise ValueError('SDK ZIP CRC failed')
        for entry in z.infolist():
            rel=PurePosixPath(entry.filename);target=sdk.joinpath(*rel.parts)
            if rel.is_absolute() or '..' in rel.parts or not target.resolve().is_relative_to(sdk.resolve()):
                raise ValueError('Unsafe SDK ZIP path')
            if entry.is_dir():continue
            target.parent.mkdir(parents=True,exist_ok=True);target.write_bytes(z.read(entry))
    project=destination/'Mi primer plugin'
    commands=[['new','--id','agent-demo','--name','Agent demo','--output',str(project)],
              ['check','--project',str(project),'--target','host'],
              ['preview','--project',str(project)],
              ['check','--project',str(project),'--target','sh4'],
              ['build','--project',str(project),'--target','sh4'],
              ['package','--project',str(project)]]
    log=destination/'acceptance.log'
    for args in commands:
        result=subprocess.run([sys.executable,str(sdk/'cfw.py'),*args],capture_output=True,text=True,timeout=300)
        with log.open('a',encoding='utf-8') as f:f.write(' '.join(args)+'\n'+result.stdout+result.stderr+'\n')
        if result.returncode:raise RuntimeError('SDK command failed: '+args[0]+'; see '+str(log)+'\n'+result.stdout+result.stderr)
        print('SDK acceptance:',args[0],'OK',flush=True)
    for width in (800,1280):
        data=(project/'preview'/('%dx480.png'%width)).read_bytes()
        assert data[:8]==b'\x89PNG\r\n\x1a\n'
    package=project/'dist/agent-demo.zip'
    with zipfile.ZipFile(package) as z:
        assert z.testzip() is None
        receipt=json.loads(z.read('plugins/agent-demo/receipt.json'))
        for name,value in receipt['files'].items():
            expected=value['sha256'] if isinstance(value,dict) else value
            assert hashlib.sha256(z.read('plugins/agent-demo/'+name)).hexdigest()==expected,name
    print('Independent SDK + plugin ZIP verified:',destination,flush=True)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--sdk-zip',required=True,type=Path);p.add_argument('--output',required=True,type=Path)
    a=p.parse_args();validate(a.sdk_zip.resolve(),a.output.resolve())
