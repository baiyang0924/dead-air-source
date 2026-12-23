"""Camera sheets for the school. North is positive Y, unlike UE's world Y."""
from pathlib import Path
import math,sys,numpy as np
from math import sin,cos,pi,radians,degrees
root=Path(__file__).resolve().parents[2]
directory=Path(__file__).resolve().parent
def cue(eye,target,lens=46.,roll=0.,focus=0.,iris=2.6,t=1.,moon=(.19,.459,.049),orientation=.0,aurora=1.36,team=None,kindle=99.,hour=11.915,blur=.235,bloom=.717,gate=36,ev=.16,box=None,door=0.,flurry=1.):
    if focus=='subject':focus=np.linalg.norm(np.asarray(eye)-np.asarray(target))
    if team is None:team=(0,0,0,0,0,0,0)
    if box is None:box=(0.,0.,0.,0.,0.,0.,0.)
    stuff=[*eye,*target,lens,roll,focus,iris,t,*moon,orientation,aurora,*team,kindle,hour,blur,bloom,gate,ev,*box,door,flurry]
    assert len(stuff)==38 and all(math.isfinite(float(q)) for q in stuff)
    return list(map(float,stuff))
def write(key,poses):
    folder=root/'Runs'/('User_'+key)/'Saved'/'Noel'
    folder.mkdir(parents=True,exist_ok=True)
    sheet=folder/'camera.txt'
    if (folder/'done.txt').exists():raise FileExistsError(folder)
    def row(name,hold,values,ordinary=False):
        mode=' Ordinary' if ordinary else ''
        return name+' '+str(hold)+' '+' '.join(format(item,'.8f') for item in values)+mode+'\n'
    sheet.write_text(''.join(row(*entry) for entry in poses),'ascii')
    print('cameras',len(poses),str(folder))
def scouts():
    data=[]
    def snap(name,*args,**kw):
        data.append((name,123 if not data else 42,cue(*args,**kw)))
    snap('01_gate',(0,-32.131,2.571),(0,0,9.96),49,moon=(.191,.696,.094))
    snap('02_anglegate',(-13.7,-28.5,2.49),(0.,0.,8.136),55,moon=(.316,.633,.067),team=(2.59,8,25,26,5,0,1.473))
    snap('03_under',(-.871,-9.61,2.462),(0,22,3.4),62)
    snap('04_motto',(1.42,11.3,1.08),(-.828,22.52,3.15),45,moon=(.093,.357,.049))
    snap('05_trees',(-.5,31.2,3.5),(-3.,108.,17.99),34)
    snap('06_master',(-6.,76.,3.81),(-4.24,108.,10.05),38,moon=(.024,.546,.037))
    snap('07_side',(-13.631,92.4,2.664),(0,108.,8.21),42,moon=(.391,.751,.047))
    snap('08_couple',(-3.94,96.811,1.169),(-2.029,101.24,1.543),49,focus=4.73,iris=1.53)
    snap('09_street',(21.32,28.,1.818),(21.32,96.,6.528),57)
    snap('10_centre',(-.381,165.374,2.149),(-.612,189.435,9.994),58)
    snap('11_tower',(-12.71,169.84,31.781),(-32.4,202.74,45.299),34,moon=(-.444,.773,.066),team=(-30,195,62,19,6,3,1.267))
    snap('12_clock',(-29.12,188.,44.782),(-32.4,198,45.626),37)
    snap('13_air',(-48.54,-40.01,81.425),(1.,85.01,6.1),56)
    snap('14_east',(286.3,297.16,7.11),(286.27,354.4,20.98),59)
    snap('15_library',(88.8,232.1,4.4),(153.7,231.76,14.72),61,orientation=-1.3,moon=(1.707,.544,.072))
    snap('16_44',(257.321,329.2,1.673),(257.321,343.,3.032),55)
    snap('17_44hall',(291.9,354.07,12.447),(277.9,354.871,12.188),62)
    snap('18_44door',(291.244,354.058,12.459),(291.308,355.63,12.102),63)
    snap('19_44loft',(291.72,357.707,12.11),(291.711,362.202,12.261),58)
    snap('20_lounge',(262.814,352.071,1.888),(262.644,346.514,1.719),55)
    snap('21_ride',(-1.4,71.97,25.627),(.31,81.014,25.117),32,team=(0.,81,23.45,0,0,0,1.),focus=9.1)
    snap('22_team',(3.9,63.,23.916),(3.25,81.,25.589),39,team=(0,81,23.45,0,1,-4,1.279),moon=(.006,.22,.077))
    snap('23_deer',(13.71,74.76,25.791),(6.216,81.047,25.037),43,team=(0,81,23.45,0,0,0,1.157))
    snap('24_top',(-7.,68.,65.3),(-9.762,132.,2.),52)
    return data
if __name__=='__main__':write(sys.argv[1],scouts())
