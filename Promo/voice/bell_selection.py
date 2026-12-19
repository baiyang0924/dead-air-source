"""Keep only the chosen preset performances in the private repository.
The take folders are the output of chimes.py and bell_alt.py.
"""
from pathlib import Path
import sys
import numpy as np
from scipy.signal import resample_poly
voice=Path(__file__).resolve().parent
sys.path.insert(0,str(voice.parent/'film/site'))
import soundfile as sf
take='ADDB BCDC AD AB BBB'.replace(' ','')
assert len(take)==15
out=voice/'bell'
out.mkdir(exist_ok=True)
for i,name in enumerate(take,1):
    p=voice/'takes'/('Bell'+name)/f'{i:02}.wav'
    x,s=sf.read(p,dtype='float64')
    assert s==24000 and x.ndim==1
    x=resample_poly(x,2,1)
    x[:144]*=np.linspace(0,1,144)
    x[-576:]*=np.linspace(1,0,576)
    x*=.80/np.max(abs(x))
    assert np.isfinite(x).all()
    sf.write(out/p.name,x,48000,subtype='PCM_24')
    print(i,name,round(len(x)/48000,3))
