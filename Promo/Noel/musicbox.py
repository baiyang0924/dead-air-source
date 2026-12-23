"""Quarter-note 120, 16 measures. Render the circular in-game keepsake cue."""
from orchestra import *

# A four-note question on the clock, answered a sixth down in the final bars.
HARMONY=[
 'D3 A3 F#4 A4 C#5','B2 F#3 D4 A4 B4','G2 D3 B3 D4 F#4','A2 E3 C#4 F#4 B4',
 'F#2 A3 C#4 E4 A4','B2 F#3 D4 F#4 A4','E3 B3 G4 B4 D5','A2 E3 D4 E4 C#5',
 'D3 A3 F#4 A4 D5','C#3 A3 E4 A4 B4','B2 F#3 D4 A4 C#5','G2 D3 B3 F#4 A4',
 'E3 B3 D4 G4 B4','A2 A3 C#4 G4 B4','D3 A3 E4 F#4 B4','D3 A3 C#4 E4 F#4']
BELLS=[
 'F#5 . A5 . . E5 D5 .','C#5 D5 . . A4 . . .','B4 . D5 . E5 . F#5 .','E5 . . . . . A4 C#5',
 'E5 . F#5 E5 . . C#5 .','D5 . . F#5 A5 . . .','G5 . D5 . B4 C#5 D5 .','E5 . . . . . D5 E5',
 'F#5 . A5 . . B5 A5 .','E5 . C#5 . A4 . . .','D5 . F#5 . C#6 . B5 .','A5 . . F#5 . . B4 D5',
 'G5 . E5 . . . B4 D5','C#5 . E5 . . G5 F#5 E5','D5 . . . A4 . E5 F#5','D5 . . . . . . .']
def make():
    mix=Mix(32,862,True)
    for b,(chord,melody) in enumerate(zip(HARMONY,BELLS)):
        t=b*2+.046
        c=[pitch(n) for n in chord.split()]
        mix.chord('frost',t-.053,[c[1],c[2],c[3]],.046,2.11,.72,.39,.025)
        mix.note('felt',t,c[0],.169,1.96,-.081,.26)
        for i,x in enumerate([1,2,3,2,4,3,1,3]):
            if (i%2 and b<4) or b==15 and i>=3:continue
            amp=.125 if i in (0,4) else .069
            mix.note('harp',t+i*.25+.009,c[x],amp,1.24,-.411+.121*i,.24)
        if b in (0,4,8,11,14):mix.note('glass',t+.019,c[-1]+12,.043,2.64,.39,.57)
        for j,x in enumerate(melody.split()):
            if x=='.':continue
            start=t+.25*j+mix.rand.uniform(-.008,.008)
            amount=mix.rand.uniform(.205,.28)*(.83 if j%2 else 1.)
            if b==15:amount*=.79
            p=mix.rand.uniform(-.214,.277)
            mix.note('box',start,x,amount,1.81,p,.38)
            mix.note('celesta',start+.007,pitch(x)-12,amount*.588,1.61,-p,.33)
            if (j==0 and b in (0,2,5,6,8,10,12,14)) or (b==10 and j==4):
                mix.note('glint',start+.012,pitch(x)+12,.059,1.67,-.23,.386)
    out=mix.render(2.91,65)
    out=sig.resample_poly(out,2,3,axis=0,padtype='wrap')
    out=normal(out,.856,1.48)
    path=ROOT/'Game/Content/FieldData/noel.stereo'
    path.write_bytes(pcm(out).tobytes())
    assert path.stat().st_size==32*32000*4
    print('Music box',out.shape,'peak',np.abs(out).max(),'dB RMS',20*np.log10(np.std(out)),'jump',abs(out[0]-out[-1]))
    save(ROOT/'Runs/NoelAudio/desk.wav',out,32000)
if __name__=='__main__':make()
