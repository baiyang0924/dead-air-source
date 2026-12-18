from pathlib import Path
import hashlib,json,struct
def parse(f):
    data=f.read_bytes();l=struct.unpack_from('<I',data,12)[0]
    return json.loads(data[20:20+l])
def source():
    p=Path('Art');index=json.loads((p/'tree.json').read_bytes())
    items={}
    for item in index['tree']:
        k=item['path'].removeprefix("public/assets/")
        if not (k.endswith('.glb') and k.startswith(('models/characters/','models/fp/','models/weapons/optics','ambience/models/uh60/'))):continue
        f=p/k
        if not f.is_file() or item['size']!=f.stat().st_size or hashlib.sha1(b'blob %d\0'%f.stat().st_size+f.read_bytes()).hexdigest()!=item['sha']:
            raise ValueError(f'Unexpected GLB or missing source: {k}')
        items[f.stem]=f
    for f in p.glob('*.glb'):items[f.stem]=f
    return items
if __name__=='__main__':
    for k,f in source().items():
        a=parse(f)
        print(k,len(a['nodes']),len(a.get('meshes',[])),a.get('extensionsUsed'),[(t.get('name'),len(t['joints'])) for t in a.get('skins',[])])
        if k in ('m4a1','soldier','soldier_tac','abrams','apc-8x8','mrap-4x4','uh60','optics','p226'):
            print('  clips',[t.get('name','') for t in a.get('animations',[])])
            print('  meshes',[(t.get('name',''),len(t['primitives'])) for t in a['meshes']][:24])
            print('  nodes',[(i,t.get('name',''),t.get('mesh')) for i,t in enumerate(a['nodes']) if 'mesh' in t or 'Rotor' in t.get('name','')][:30])
            print('  mats',[t.get('name') for t in a['materials']][:30])
            print('  images',[t.get('uri',t.get('mimeType')) for t in a.get('images',[])][:24])


