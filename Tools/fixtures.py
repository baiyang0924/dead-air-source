"""Group each original outdoor object with its visible attachments for reversible damage."""
from campus import *
from collections import Counter
# Must match atlas::FixtureType. One record per physical item, even for multi-mesh trees.
TREE, SHRUB, BOARD, RAIL, FENCE, POST, STREET, SPORT = range(8)
groups={
    'Wayfinding_Finial': BOARD,
    'Canal_IronRail': RAIL, 'Lakeside_CableRail': RAIL,
    'Garden_PicketBase': FENCE, 'Courts_Fence': FENCE,
    'Athletics_SolarLamp': POST, 'Courts_SlimFlood': POST,
    'Seat_Ash': STREET, 'LitterBin_Pair': STREET,
    'Athletics_Goals': SPORT, 'Courts_Hoop': SPORT
}
pair={'Avenue_Stakes':'CamphorAvenue','Courts_Wire':'Courts_Fence','Garden_Rail':'Garden_PicketBase',
      'Canal_OrangeRing':'Canal_IronRail','Lakeside_Ring':'Lakeside_CableRail',
      'Athletics_Netting':'Athletics_Goals'}
def classify(k,g):
    if k.startswith('Wayfinding_Finger_'):return 'Wayfinding_Finial'
    if k in pair:return pair[k]
    if k in groups:return groups[k]
    if k.startswith(('Lighting_',)):return POST
    if k.startswith('Bicycle_'):return STREET
    if g.startswith('12') or k.startswith('Trachycarpus_'):
        if k.endswith(('_Branch','_Trunk','_Boughs','_Limbs')):return TREE
        return k.rsplit('_',1)[0]+'_'
    if k.startswith(('Parterre_','Cushion_','GardenRose_','Ophiopogon','Cycad_','Library_Hydrangea','Arts_Fescue')):return SHRUB
    return None

def emit(out):
    primaries=[]; links=[]; records=[]; names=set()
    for k,m in meshes.items():
        tag=classify(k,m['group'].split()[0])
        if tag is None or not m['placements']:continue
        assert m['group'].split()[0]!='14F'
        names.add(k)
        if isinstance(tag,str):
            links.extend((k,i,p,tag) for i,p in enumerate(m['placements']))
            continue
        v,*_=geometry(m)
        for i,p in enumerate(m['placements']):
            x,z,h,a,sx,sy,sz=p
            if x<-417 or x>481 or z<-65 or z>577:continue
            if tag in (TREE,POST,BOARD):
                thickness= (.155 if 'Avenue' in k else .128) if tag==TREE else (.13 if tag==BOARD else .148)
                r=thickness*max(sx,sy)
                height=min(4.7*sz,v[:,2].max()*sz) if tag==TREE else v[:,2].max()*sz
                box=(x-32,h+height/2,z-256,r,height/2,r)
            else:
                coords=transformed(v,p)
                lo=coords.min(0);hi=coords.max(0)
                c=(hi+lo)*.5;half=np.maximum((hi-lo)*.5,.045)
                box=(c[0]-32,c[2],c[1]-256,half[0],half[2],half[1])
            primaries.append((k,i,p,len(records)))
            records.append(struct.pack('<6fI',*box,tag))
    # Physical roots may have a crown, netting, lettering, stakes or safety rings.
    # Pair by source origin. Never use nearest-neighbour interpolation across rows.
    by_pos={}
    def xy(p):return tuple(round(q,3) for q in p[:2])
    for k,i,p,slot in primaries:by_pos.setdefault(xy(p),[]).append((k,slot))
    members=primaries.copy()
    for k,i,p,prefix in links:
        found=[slot for name,slot in by_pos.get(xy(p),[]) if name.startswith(prefix)]
        x,z=p[:2]
        if x<-417 or x>481 or z<-65 or z>577:continue
        assert len(found)==1,(k,i,p,found)
        members.append((k,i,p,found[0]))
    rows=[]
    for k,i,p,slot in members:
        # ISM order is the source order. Small batches use individual actors instead.
        rows.append(f'{k} {i} {slot} {p[0]*100:.3f} {-p[1]*100:.3f} {p[2]*100:.3f}')
    print('Fixtures',len(primaries),'meshes',len(members),'distribution',Counter(r[24] for r in records))
    (out/'fixtures.list').write_text('\n'.join(rows)+'\n','utf8')
    (out/'grove.tfq').write_bytes(struct.pack('<II',0x3246475a,len(records))+b''.join(records))
    return names
if __name__=='__main__':
    test=Path('Runs/fixtures')
    test.mkdir(exist_ok=True,parents=True)
    emit(test)
