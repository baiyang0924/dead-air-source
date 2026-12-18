"""Inspect real gameplay frames. Report step changes in brightness and validate the PCM clock."""
from pathlib import Path
import sys,subprocess,numpy as np
from PIL import Image
root=Path(sys.argv[1])
frames=sorted(root.glob('f*.png'))
assert frames and all(p.name==f'f{i:05d}.png' for i,p in enumerate(frames))
length=len(frames)
audio=np.fromfile(root/'sound.s16',dtype='<i2')
assert len(audio)==int(length*32000/30)*2
assert max(abs(audio.astype('f4')))<32765
print('frames',length,'width & height',Image.open(frames[0]).size,'duration',length/30,'audio peak',abs(audio.astype('f4')).max())
p=subprocess.run(['ffmpeg','-v','error','-framerate','30','-i',str(root/'f%05d.png'),'-s','80x46','-pix_fmt','gray','-f','rawvideo','-'],stdout=subprocess.PIPE,check=True)
d=np.frombuffer(p.stdout,dtype='u1').reshape(length,46,80).astype('f4')
y=d[:,6:35,2:-2].mean((1,2))
diff=np.abs(np.diff(y,axis=0))
print('brightness mean',y.mean().round(1),'low/high',y.min().round(1),y.max().round(1))
print('strongest jumps (index, before, after)',[(int(i),round(float(y[i]),1),round(float(y[i+1]),1)) for i in diff.argsort()[::-1][:14]])
if length==1500:
 for i,s in enumerate(y.reshape(10,150)):
  print('%d %4.1f .. %4.1f, max delta %.2f'%(i,s.min(),s.max(),max(abs(np.diff(s)))),' :',' '.join('%d'%m for m in s[::15]))
np.savetxt(root/'luma.txt',y,fmt='%.3f')
