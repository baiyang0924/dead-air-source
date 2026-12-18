from mix import *
cuts={1:[(.64,.94),(2.15,2.47)],2:[(.697,.90)],3:[(.654,1.25),(2.395,2.919)],7:[(.59,.80)]}
info=[]
for i,splices in cuts.items():
 x=sf.read(str(Path('dry')/('%02d.wav'%i)))[0]
 for a,b in splices[::-1]:
  l,r=round(a*R),round(b*R)
  k=round(.015*R)
  w=np.sin(np.linspace(0,np.pi/2,k))**2
  x=np.r_[x[:l-k],x[l-k:l]*(1-w)+x[r-k:r]*w,x[r:]]
 y=level(x)
 z=processed(y,i)
 for name,v in [('dry',y),('radio',z)]:write(Path('tight')/name/f'{i:02d}.wav',v)
 info.append(dict(id=i,samples=len(y),duration=len(y)/R))
Path('tight/durations.json').write_text(json.dumps(info,indent=2),encoding='utf8')
sf.write('shortpreview.wav',np.concatenate([np.r_[sf.read(f'tight/radio/{i:02d}.wav')[0],np.zeros(11000)] for i in cuts]),R)

