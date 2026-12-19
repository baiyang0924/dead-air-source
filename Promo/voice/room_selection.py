"""Select locally generated preset performances and store plain 48 kHz stems."""
from pathlib import Path
import sys,os
src=Path(__file__).resolve().parent
sys.path.insert(0,str(src.parent/'film/site'))
os.chdir(src)
import soundfile as sf
import numpy as np
from scipy.signal import resample_poly
letter=['Letter'+str(i) for i in [1,0,0,0,0]]
calls=['Signal'+i for i in 'ABBAABAAA']
Path('room').mkdir(exist_ok=True)
preview=[]
for i,group in [*enumerate(letter,1),*enumerate(calls,12)]:
    x,fs=sf.read(Path('takes')/group/f'{i:02}.wav')
    assert fs==24000 and np.max(np.abs(x))<1.01
    x=resample_poly(x,2,1)
    x*=min(1.,.94/np.max(np.abs(x)))
    sf.write(Path('room')/f'{i:02}.wav',x,48000,subtype='PCM_24')
    preview += [x/np.max(np.abs(x))*.61,np.zeros(8800)]
if len(sys.argv)>1:
    sf.write(src.parents[1]/'Runs/performances.wav',np.concatenate(preview),48000)
