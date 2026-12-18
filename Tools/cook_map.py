"""Build immutable collision cells directly from the render source. No placement is authored here."""
from campus import *
import ctypes as ct, re, hashlib, collections
from pathlib import Path
out=Path("Game/Content/FieldData")
core=ct.CDLL(str(Path('.work/core/Release/atlas.dll').absolute()))
P,I=ct.c_void_p,ct.c_int
core.stamp.argtypes=[P,P,P,I,P,I,I,I]
core.writeAtlas.argtypes=[ct.c_char_p,ct.c_char_p,I]
labels=['其他构件']
render=[]
summary=collections.defaultdict(set)
def name_id(tag):
    if tag not in labels:labels.append(tag)
    return labels.index(tag)
def building(m,ix,x,z):
    g=m['group'].split()[0];k=m['name']
    def nearest(key,names):
        ds=[(p[0]-x)**2+(p[1]-z)**2 for p in meshes[key]['placements']]
        return str(names[int(np.argmin(ds))])+' 号楼'
    if k.startswith('Gate_'):return '南门'
    if g=='02':return '钟楼' if k.startswith(('Tower_','Clock_')) else '图文信息楼'
    if g=='03':return nearest('Teaching_Masonry',[5,4,3,2,9,8,7,6])
    if g in ('03B','03D'): return '10 号楼' if x<194 else '42 号楼'
    if g=='03C':return '37 号楼' if z<110 else '39 号楼'
    if g.startswith('04'):return '图书馆 35'
    if k.startswith('Stadium'):return '田径场看台'
    if g.startswith('06'):return '体育馆与游泳馆 36'
    if g=='07':
        if k.startswith(('Tower25','Hall_25')):return '25 号楼'
        return nearest('Dormitory_Riverside',list(range(14,25)))
    if g=='08':
        return nearest('Residence_North_Stonework',[48,47]) if x<160 else nearest('Residence_East_Stonework',[41,43,44,45,46])
    if k.startswith(('Exchange','Refectory26')):return '国际交流中心 26'
    if k.startswith('Refectory13'):return '第一食堂 13'
    if k.startswith(('Market','District')):return '西区商业 28' if z>132 else '西区商业 29'
    if g=='08D':return '临湖楼 55'
    if g in ('08E','08G'):return '悦活广场 40'
    if k.startswith('Waterway_Bridge'):return '桥 '+k[-2:]
    if k.startswith('Entrance'):return k
    if k.startswith('NorthGarden'):return '北园露台'
    if g=='16B':return '边界外景'
    return labels[0]
def mat(s):
    if re.search(r'Pane(?!l)|Glaz|Crystal|Azure|Clear|Glass|Window',s):return 2
    if re.search('Brick|DustRose|RoofSlate|Ceramic',s):return 0
    if re.search('Chair|Wood|Oak|Birch|Slats|Pine',s):return 3
    if re.search('Iron|Railing|Steel|Frame|Beam|Copper|Silver|Chrome|Bronze|Zinc|Alum|Metal|Paint|Tyre|Bolt',s):return 4
    if re.search('Cloth|Banner|Felt|FlagRed',s):return 6
    if re.search('Marble|Basalt|Granite|Stone|Travertine|Ashlar',s):return 1
    if re.search('Plaster|Paper|Trim|Screen|Plank',s):return 5
    return 8
def ground(k):
    if 'Hydro' in k:return 7
    if re.search('Grass|Beds|Earth|Mowed|Bank',k):return 0
    if re.search('Asphalt|Street',k):return 1
    if k.startswith(('Athletics','Courts')):return 3
    return 2
def ptr(*a):return [v.ctypes.data for v in a]
def main():
    trees=[]
    for m in cat['meshes']:
        k=m['name'];g=m['group'].split()[0];ps=m['placements']
        if not ps or g in ('00','16','16C','13','13C','13D','14F') or k.startswith(('Lake_Lotus','Library_Hydrangea')):continue
        if g.startswith('12'):
            if k.endswith(('_Branch','_Trunk','_Boughs','_Limbs')):
                for p in ps:
                    x,z,h,a,sx,sy,sz=p
                    if not(-415<x<478 and -63<z<575):continue
                    r=.15*min(sx,sy) if 'Avenue' in k else .125*min(sx,sy)
                    trees.append([x-32,h+1.85*sz,z-256,r,1.85*sz,r])
            continue
        terrain=g=='09' or k in ('Athletics_Infield','Courts_Surface')
        if k=='Horizon_Ground':continue
        v,faces,slots=geometry(m)
        f=np.ascontiguousarray(faces);s=np.ascontiguousarray(slots);materials=np.int32([mat(i) for i in m['slots']])
        if not terrain:render.append(k)
        for ix,p in enumerate(ps):
            if g=='16B' and not(-443<p[0]<506 and -88<p[1]<599):continue
            w=np.ascontiguousarray(transformed(v,p),dtype='f4')
            a=w.min(0);b=w.max(0);center=(a+b)/2
            if b[0]<-418 or b[1]<-64 or a[0]>482 or a[1]>576:continue
            label=building(m,ix,center[0],center[1]) if not terrain else labels[0]
            summary[label].add(k)
            gr=ground(k) if terrain else -1
            detail=bool(re.search('Step|Landing|Pylon|Stadium_Stand|Library_|Dining40_Court|Refectory13$|Lecture10_Hall|Waterway_Bridge|Lakeside55|Gym_Floor|Forum_Loggia|NorthGarden|Plaza40|Arts_Arcade|Gym_Natatorium',k))
            flags=int(m.get('solid',True))|(int(detail)<<1)|(int(g=='16B')<<2)
            core.stamp(*ptr(w,f,s),len(s),*ptr(materials),name_id(label),flags,gr)
    txt=b''.join(label.encode('utf8').ljust(56,b'\0') for label in labels)
    assert len(txt)==len(labels)*56
    path=out/'atlas.tfq'
    count=core.writeAtlas(bytes(path.as_posix(),'ascii'),txt,len(labels))
    assert count>0
    np.float32(trees).tofile(out/'grove.tfq')
    (out/'mask.list').write_text('\n'.join(sorted(render)),'utf8')
    (out/'groups.list').write_text('\n'.join(labels),'utf8')
    data=path.read_bytes()
    magic,num,d,n=struct.unpack_from('<4I',data)
    cells=np.frombuffer(data,'u2',count=num*8,offset=16+56*n+1793*1281*3).reshape((-1,8))
    bins=np.bincount(cells[:,5])
    report=[dict(id=i,name=l,cells=int(bins[i]),meshes=sorted(summary[l])) for i,l in enumerate(labels)]
    Path('Runs').mkdir(exist_ok=True)
    (Path('Runs')/'coverage.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),'utf8')
    print('cells',num,'details',d,'trees',len(trees),'labels',n,'size',len(data),'sha256',hashlib.sha256(data).hexdigest())
    print([(l,int(bins[i])) for i,l in enumerate(labels)])
if __name__=='__main__':main()

