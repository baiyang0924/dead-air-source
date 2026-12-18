"""Compile redistributable CC0 clips for the in-game stereo mixer."""
from pathlib import Path
import struct, subprocess, numpy as np
from concurrent.futures import ThreadPoolExecutor
root=Path(__file__).resolve().parents[1]
out=root/'Game/Content/FieldData/sound.pcm'
paths=[]
for file in sorted((root/'Art/audio').rglob('*.ogg')):
    if file.parent.name=='impacts' and file.stem[-3:] not in ['000','001','002']:continue
    if 'deserteagle' in file.name:continue
    paths.append(file)
def read(path):
    p=subprocess.run(['ffmpeg','-hide_banner','-loglevel','error','-i',str(path),'-ar','32000','-ac','1','-f','s16le','-'],capture_output=True,check=True)
    sample=np.frombuffer(p.stdout,'<i2').astype(np.float32)
    peak=np.abs(sample).max()
    if peak>0:sample*=min(3.,27500./peak)
    nz=np.flatnonzero(np.abs(sample)>65)
    if len(nz): sample=sample[max(0,nz.min()-128):min(len(sample),nz.max()+1500)]
    k=min(200,len(sample)//3)
    sample[-k:]*=np.linspace(1,0,k)
    return path.stem,sample.astype('<i2')
with out.open('wb') as f, ThreadPoolExecutor(4) as pool:
    f.write(struct.pack('<II',0x53465154,len(paths)))
    for name,samples in pool.map(read,paths):
        f.write(struct.pack('<40sI',name.encode(),len(samples)));f.write(samples.tobytes())
print(len(paths),'clips',out.stat().st_size)

