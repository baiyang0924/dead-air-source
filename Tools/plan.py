import numpy as np
from pathlib import Path
from PIL import Image,ImageDraw, ImageFilter
import struct
bd=Path('Game/Content/FieldData')
A=(bd/'atlas.tfq').read_bytes()
_,n,d,l=struct.unpack_from('<4I',A)
ofs=16+56*l
h=np.frombuffer(A,'<i2',offset=ofs,count=1793*1281).reshape(1281,1793)
kind=np.frombuffer(A,'u1',offset=ofs+h.nbytes,count=h.size).reshape(h.shape)
cells=np.frombuffer(A,'u4',offset=ofs+h.nbytes+kind.nbytes,count=4*n).reshape(-1,4)
key=cells[:,0].astype(int)
bld=(cells[:,2]>>16)
ix=key%720;jz=key//720%512;alt=key//(720*512)
altitude=np.zeros((512,720),np.uint8)
np.maximum.at(altitude,(jz,ix),alt)
aw=np.zeros_like(altitude)
np.maximum.at(aw,(jz,ix),(bld>0).astype('uint8'))
print('level',np.percentile(h,[0,1,5,10,25,50,75,90,99,100]))
print('surfaces',np.bincount(kind.ravel()))
# The deployment overlay is derived from the exact same cells as the simulation.
rgb=np.uint8([[49,71,65],[71,80,84],[67,79,80],[64,92,88],[62,73,63],[68,81,83],[85,88,89],[16,55,73]])[kind]
rgb[(h<-310)&(kind!=7)]=[35,49,52]
M=Image.fromarray(rgb[::-1].copy())
S=ImageDraw.Draw(M)
def at(x,y):return (round((x+416)*2),round((576-y)*2))
for row in np.fromfile(bd/'grove.tfq',dtype=[('box','<f4',6),('type','<u4')],offset=8):
    if row['type']!=0:continue
    x,v,z,*_=row['box']
    i,j=at(x+32,z+256)
    S.ellipse((i-3,j-3,i+3,j+3),(40,61,55))
for l in (0,1):
    for x,z in zip(*np.where(altitude.T>=4)):
        top=altitude[z,x]
        if not aw[z,x] and top<6:continue
        i,j=at(x*1.25-418,z*1.25-64)
        if not l:
            off=min(15,int(top/2))
            S.rectangle((i+off,j+off-3,i+2+off,j+off),(27,40,47))
        else:
            k=min(75,int(top*2.2)) if aw[z,x] else 0
            S.rectangle((i,j-3,i+2,j),(88+k,103+k,108+k))
M=M.crop((0,0,1792,1280))
M.save("Art/plan.png")
M=M.resize((1120,800),Image.Resampling.LANCZOS)
S=ImageDraw.Draw(M)
for x in range(-400,480,50):
    i=int((416+x)*1.25)
    for y in range(0,800,5):S.point((i,y),(170,172,170))
    for y in (10,760):S.text((i,y),str(x),fill="white")
for z in range(-50,576,50):
    j=int((576-z)*1.25)
    for x in range(0,1120,5):S.point((x,j),(190,192,195))
    for x in (22,530,1070):S.text((x,j),str(z),fill="white")
Path('Runs').mkdir(exist_ok=True)
M.save('Runs/plan.png')

