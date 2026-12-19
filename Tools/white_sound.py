"""Original stereo design for Whiteout and the long facade sequence."""
import numpy as np
from scipy import signal
from pathlib import Path
SR=32000
DEST=Path('Game/Content/FieldData')
def program(white):
    rng=np.random.default_rng(91730+int(white))
    t=np.arange(SR*(27 if white else 11))/SR
    offset=335/60 if white else .047
    x=t-offset
    y=np.zeros((len(t),2))
    def smooth(a,b,x):
        u=np.clip((x-a)/(b-a),0,1)
        return u*u*(3-2*u)
    def env(a,b,c,d):
        return smooth(a,b,x)*(1-smooth(c,d,x))
    def wave(freq):
        return np.sin(np.cumsum(np.broadcast_to(freq,x.shape))*np.pi*2/SR)
    def mix(voice,pan=0):
        y[:,0]+=voice*np.sqrt(1-pan*.68)
        y[:,1]+=voice*np.sqrt(1+pan*.68)
    def band(a,b):
        sos=signal.butter(3,[a,b],fs=SR,btype='bandpass',output='sos')
        r=signal.sosfilt(sos,rng.standard_normal(len(t)))
        return r/(r.std()+1e-9)
    if white:
        # Two short acknowledgement notes. A long hollow harmonic gives
        # way to a brief dip before the transient, with a separate tail.
        for at,f in [(0.,554.37),(.27,415.3),(1.16,277.18)]:
            e=smooth(0,.021,t-at)*np.exp(-np.maximum(0,t-at)*4.58)
            mix(.079*e*(wave(f)+.23*wave(2.01*f)+.16*wave(.5*f)))
        air=env(-4.4,-1.02,-.46,-.14)
        mix(.054*air*band(137,480))
        mix(.018*air*band(1240,6900))
        mix(.067*air*wave(163+451*smooth(-4.1,-.39,x)**2),np.sin(x)*.77)
        mix(.083*air*wave(109.6+27*smooth(-4.76,-.34,x)),.7*np.cos(x*.73))
        mix(.08*env(-5.58,-3.3,-2.04,-.16)*wave(55.14))
        mix(.041*env(-4.3,-.27,-.22,-.02)*wave(72.4+x*1.2))
        mix(.15*env(.042,.074,.28,2.93)*wave(36+58*np.exp(-5.2*np.maximum(x,0))))
        mix(.12*env(.10,.51,2.11,11.64)*band(28,68))
        mix(.042*env(.77,1.7,8.4,19.23)*band(60,159))
        for k,f in enumerate((82.407,122.99,328.6,490.9,1313.4)):
            mix(.019*env(1,2.83,7,20)*wave(f+.47*np.sin(t*3.71+k)),np.sin(k*1.86))
    else:
        mix(.081*env(-.04,.03,1.3,4.86)*band(31,116))
        mix(.038*env(.07,.52,.76,5.11)*wave(230.6-42*smooth(.46,2.88,x)+.86*np.sin(22*t)))
        for k,f in enumerate([397.7,623,1444.7,1621,2249]):
            mix(.016*env(.15,.31,.48,4)*wave(f+.43*np.sin(t*5)),np.sin(k*1.4))
    # Debris showers with intermittent tails and soft echoes.
    times=[.0,.145,.417,1.146,1.579,2.3,3.22,4.3,5.4,7.35] if white else [.0,.28,.71,1.14,1.7,2.37,2.88,3.44,3.81,4.2]
    for i,at in enumerate(times):
        gain=.68 if i==0 and white else .32 if not i else .24*rng.uniform(.49,1.0)
        span=rng.uniform(1.04,2.33)*(1.4 if white else 1)
        pan=rng.uniform(-1,1) if i else 0
        v=np.maximum(0,x-at)
        mix(gain*env(at,at+.005,at+.15,at+span)*(
              band(43,122)*.61*np.exp(-2*v)+.74*wave(39+127*np.exp(-18*v))*np.exp(-4*v)
              +.39*band(135,470)*np.exp(-5.19*v)+.26*band(680,4500)*np.exp(-14*v)),pan)
    for channel in range(2):
        y[:,channel]+=.053*env(.32,.64,2,9)*band(122,538)+.028*env(.02,.25,3,9.8 if white else 7)*band(530,1260)
        if white:y[:,channel]+=.016*env(1.8,3,10,19.17)*band(313,980)
    for j in range(513 if white else 390):
        at=rng.uniform(.07,12 if white else 7.26)
        index=int((at+offset)*SR);n=int(SR*rng.uniform(.042,.46));u=np.arange(n)/SR
        f=rng.uniform(870,4700) if j%3 else rng.uniform(138,670)
        l=rng.uniform(10,65)
        pulse=np.sin(u*f*np.pi*2)*.38+.73*rng.standard_normal(n)
        p=pulse*smooth(0,.001,u)*np.exp(-l*u)*(1-smooth(.78,1.,u/u[-1]))
        pan=rng.uniform(-1,1)
        y[index:index+n]+=(p*(.17*rng.random()**2*np.exp(-.24*at)))[:,None]*[1-.75*pan,1+.75*pan]
    y=signal.sosfilt(signal.butter(3,26,fs=SR,btype='highpass',output='sos'),y,axis=0)
    ir=rng.standard_normal((SR*3,2))*np.exp(-np.arange(SR*3)[:,None]/(SR*.45))
    ir[:int(.074*SR)]=0
    ir/=np.sqrt((ir*ir).sum(axis=0))
    y+=.23*signal.fftconvolve(y,ir,axes=0)[:len(y)]
    y=np.tanh(y*1.41)*.89
    y*= (smooth(0,.009,t)*(1-smooth(t[-1]-1.5,t[-1],t)))[:,None]
    name='white' if white else 'rift'
    out=DEST/(name+'.stereo')
    out.write_bytes(np.round(y*32767).astype('<i2').tobytes())
    print(name,len(y),'stereo',round(abs(y).max(),3),'RMS',round(float(np.sqrt(np.mean(y*y))),4))
if __name__=='__main__':
    for white in (False,True):program(white)
