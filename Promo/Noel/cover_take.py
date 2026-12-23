"""Clean wide plates for the Christmas title and small stills album."""
import sys
from stage import cue, write
from winter import orb,V,avenue
def compose():
    frames=[]
    def look(name,*a,**k):
        frames.append((name,159 if not frames else 81,cue(*a,**k)))
    # Wide frame, leave space at left for the game's own signal and wordmark.
    look('Keyart',(-6.681,76.536,3.486),(-30.09,161.184,22.527),77.76,t=3.954,team=(-6.825,139.636,32.41,6.38,6.09,-4.72,1.64),
         moon=(.055,.464,.0685),orientation=.111,aurora=1.683,ev=.223,bloom=.791,hour=12.,flurry=.641)
    look('Snowlight',(-3.95,73.716,2.426),(-26.39,162.36,24.115),73.62,t=4.325,team=(-8.24,125.05,24.53,3.9,5.331,-4.72,1.693),
         moon=(.007,.482,.0688),orientation=.041,aurora=1.674,ev=.261,bloom=.764,hour=12.,flurry=.712)
    look('Fir',(-7.35,72.281,2.463),(-9.183,117.911,12.746),59.61,t=4.33,team=(-10.014,134.86,29.61,11.24,6.274,-4.59,1.539),
         moon=(.009,.467,.062),orientation=.081,aurora=1.668,ev=.245,bloom=.759,hour=12.,flurry=.714)
    look('Gate',(-1.86,-42.33,2.433),(.03,1.66,10.093),59.46,t=3.07,team=(-5.123,10.521,21.054,5.731,4.31,-.69,1.441),
         moon=(.113,.376,.056),orientation=-.023,aurora=1.57,ev=.232,bloom=.733,hour=12.,flurry=.721)
    look('Gift',orb+V(.424,-.119,.101),orb+V(.0,-.092,-.0132),66.41,t=27.11,focus=.45,iris=5.712,bloom=.69,ev=.302,door=1.)
    look('Window',(291.55,357.737,orb[2]+.429),(291.614,361.53,orb[2]+.39),80.0,t=23.69,ev=.26,bloom=.743,door=1.)
    look('Moon',(-9.472,163.17,34.895),(-33.063,203.268,59.414),64.97,
         team=(-41.94,197.948,68.28,24.,5.87,2.33,1.56),t=10.962,moon=(-.502,.692,.081),bloom=.86,aurora=1.61,hour=12.,flurry=.414,ev=.266)
    look('Above',(-56.257,-18.837,82.767),(.473,112.23,27.653),67.94,t=21.791,
         roll=-1.4,focus=131.,iris=1.2,gate=82.,flurry=.285,bloom=.63,ev=.224,hour=12.)
    # Recompose the side tracking shot for a landscape crop of the whole team.
    team=avenue(.624,4.167)
    team[6]=55.94
    team[11:14]=[-.588,.081,.0475]
    team[15]=1.681
    frames.append(('Reins',81,team))
    return frames
if __name__=='__main__':write(sys.argv[1],compose())
