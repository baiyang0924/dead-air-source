"""Build the Christmas night trail. Run with the same environment as atelier.py.
anchors.json contains only site transforms (metres, yaw degrees, XYZ scale).
The geometry and the placements of the original level are never overwritten.
"""
from sculpt import *
import argparse, importlib

rows=[]
ASSETS=ROOT/'Game/Content/Field/Models'
manifest=ROOT/'Game/Content/FieldData/village.tsv'

def row(kind,group,key,*numbers):
    assert all(isfinite(x) for x in numbers)
    rows.append('\t'.join([kind,group,key]+[str(round(float(x),5)) for x in numbers]))

def put(key,x,y,z=.083,yaw=0,s=1,reach=270,group='Park'):
    scales=[s]*3 if np.isscalar(s) else list(s)
    assert len(scales)==3 and min(scales)>0 and reach>0
    row('M',group,key,x,y,z,yaw,*scales,int(reach))

def lamp(x,y,z,power=195,reach=7,color='FFAD50',cull=134,group='Park'):
    assert len(color)==6 and int(color,16)>=0 and min(power,reach,cull)>0
    row('L',group,color,x,y,z,power,reach,cull)

def build(parts):
    BUR.mkdir(parents=True,exist_ok=True)
    for part in parts:
        module=importlib.import_module(part)
        rnd.seed(241225)
        random.seed(241225)
        np.random.seed(241225)
        module.build(put,lamp)
    keys={r.split('\t')[2] for r in rows if r.startswith('M\t')}|{'Bay'}
    missing=[k for k in keys if 'Noel_'+k not in models and not (ASSETS/('Noel_'+k+'.uasset')).exists()]
    assert not missing,missing
    marks=json.loads(Path(__file__).with_name('trail.json').read_text('utf8'))
    assert len(marks)>=12 and len({m[0] for m in marks})==len(marks)
    for title,eye,look,fov in marks:
        assert 24<=fov<=110 and len(eye)==len(look)==3 and np.linalg.norm(V(eye)-look)>.1
        rows.append('\t'.join(map(str,['T',title,*eye,*look,fov])))
    (BUR/'village.json').write_text(json.dumps(dict(models=models),indent=2),'utf8')
    manifest.write_text('\n'.join(rows)+'\n','utf-8-sig',newline='\n')
    print(len(models),'meshes',sum(r.startswith('M') for r in rows),'instances',
          sum(r.startswith('L') for r in rows),'lights',len(marks),'stops')

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--modules',nargs='+',default=['courts','halls','market','lakes'])
    build(parser.parse_args().modules)
