"""Moon over the lake. Original 18-second miniature for the nine-shot campus tour.
From the project root run python Promo/Noel/nocturne.py with FFmpeg on PATH.
"""
import numpy as np
from orchestra import ROOT, SR, Mix, filt, key, pitch, save
from score import master, tap, tones
from foley import air, flyby, jingle, knock, twirl

DEST = ROOT / 'Runs/Yule/Nocturne.wav'
# 3/4 at 90 bpm. The first beat of every bar lands on a cut, including
# the arrival of the orrery at 10 seconds. Positions in the tune are eighths.
BAR = 2.
EIGHTH = BAR / 6
SCORE = [
    # bass, harp, three inner voices, top string / music-box line / dynamics
    ('Bb2 F3 Bb3 D4 F4 A4',  [(0,'D5'),(1,'F5'),(2,'Bb5'),(4,'A5'),(5,'F5')], .93),
    ('G2 D3 Bb3 D4 G4 A4',   [(0,'G5'),(1.5,'F5'),(2,'D5'),(4,'Bb4'),(5,'D5')], .86),
    ('C3 G3 Bb3 Eb4 G4 C5',  [(0,'Eb5'),(1,'G5'),(2,'C6'),(4,'Bb5'),(5,'G5')], .96),
    ('F2 C3 A3 C4 Eb4 G4',   [(0,'A5'),(2,'G5'),(3,'F5'),(4,'C5')], .80),
    ('F#2 D3 A3 C4 D4 F#4',  [(0,'D5'),(1,'F#5'),(2,'A5'),(3.5,'C6'),(4,'D6')], 1.),
    ('G2 D3 Bb3 D4 G4 A4',   [(0,'Bb5'),(1,'A5'),(2,'G5'),(4,'D6'),(5,'Bb5')], 1.12),
    ('Eb2 Bb2 G3 Bb3 D4 G4', [(0,'G5'),(1,'Bb5'),(2,'F5'),(3,'G5'),(4,'Eb5')], 1.03),
    ('C3 G3 Bb3 C4 Eb4 G4',  [(0,'Eb5'),(1,'D5'),(2,'C5'),(3,'A4'),(4,'C5'),(5,'F5')], .82),
    ('Bb2 F3 Bb3 D4 F4 G4',  [(0,'Bb5')], 1.),
]


def melody(m, i, t, line, level):
    # Bright tines over a muted piano an octave lower. Leave a little space
    # between notes, with a longer ring when the hand comes to rest.
    for k, (pos, name) in enumerate(line):
        step = (line[k+1][0] if k+1 < len(line) else 6) - pos
        length = min(1.5, .49 + step * .356)
        vel = 1 if pos == 0 else .94 if pos in (2, 4) else .744
        vel *= (.45 + level * .55) * m.rand.uniform(.962, 1.03)
        dt = {1: .012, 2: -.012, 4: -.008, 5: .009}.get(pos, 0)
        at = t + EIGHTH * pos + dt + m.rand.uniform(-.004, .004)
        p = pitch(name)
        side = -.14 + .02 * (p-74)
        m.note('box', at, p, .234*vel, length, side, .286)
        m.note('felt', at+.009, p-12, .125*vel, .16 + step*.269, -.117, .269)
        m.note('celesta', at+.006, p, .092*vel, length, -.31, .451)
        if (pos == 2 and i in (0, 2)) or (pos == 0 and i in (0, 3, 5, 8)):
            m.note('glint', at+.014, p+12, .064*vel, 1.51, .332, .486)
        if i in (4, 5, 6) and pos in (0, 2, 4):
            m.note('violin', at-.064, p-12, .059*vel, min(.58,step*.244), -.228, .474)


def waltz(m, i, t, chord, level):
    # A grounded downbeat, a slightly early second beat, then a lighter third.
    final = i == 8
    m.note('bass', t, chord[0], level*.218, 1.12 if final else .852, .018, .133)
    m.note('harp', t+.012, chord[1], level*.132, 1.24, -.34, .348)
    m.note('pizz', t+.004, chord[0]+12, level*.137, .448, .138, .227)
    if i in (0, 4, 5, 6, 8):
        tap(m, t, 'kick', .117*level, .0, .098)
        m.chord('piano', t+.008, chord[2:5], .088*level, 1.023, .59, .356, .018)
    if final:
        m.chord('harp', t, 'Bb2 F3 Bb3 D4 F4 Bb4 D5 F5 Bb5', .099, 1.22, .711, .41, .065)
        return
    if i == 7:
        # The bedside music box turns towards the dominant, then stops.
        m.note('felt', t+1., 'F2', .17, .783, 0., .267)
        m.chord('felt', t+1.014, 'A3 C4 Eb4 F4', .097, .692, .471, .299, .012)
    for beat, dt in enumerate((.644, 1.337)):
        vol = level*(.098 if not beat else .074)
        if i == 7 and beat:
            continue
        m.chord('pizz', t+dt, chord[2:5], vol, .186, .561, .265, .007)
        m.chord('felt', t+dt+.014, chord[3:5], vol*.86, .343, .323, .315, .013)
        if i in (1, 2, 4, 5, 6):
            tap(m, t+dt+.008, 'brush', .029*level, .132, .154)
    if i != 7:
        for j in range(3):
            at = t + (j*2+1)*EIGHTH + m.rand.uniform(-.01, .01)
            m.note('harp', at, chord[j+2], .083*level, .829, -.37+.311*j, .36)
            if 4 <= i <= 6:
                m.note('harp', at+.156, chord[j+1]+12, .053*level, .726, .417-.327*j, .429)


def strings(m, i, t, chord, level):
    # Open from individual desks into arco sections. The high answering
    # phrase crosses the music box just as the camera looks into the rings.
    sustain = .886 if i == 7 else 1.031 if i == 8 else 1.819
    spread = [.52, .73, .829, .62, .949, 1.02, 1., .375, .948][i]
    m.chord('silk', t-.073, chord[1:5], .061*level*spread, sustain, .932, .531, .033)
    m.chord('frost', t-.095, chord[3:6], .044*level, sustain, .748, .457, .028)
    if i not in (0, 7):
        m.note('cello', t-.059, chord[0]+12, .063*level, sustain-.065, .222, .341)
    if i in (4, 5, 6, 8):
        m.chord('choir', t-.131, chord[3:6], .049*level, sustain, .71, .589, .037)
    if i in (5, 6, 8):
        m.chord('horn', t-.049, chord[2:5], .041*level, sustain-.128, .465, .483, .023)


def scene(m):
    # Legato replies in the right-hand desks, breathing between phrases.
    for at, note, length, v in (
            (1.296,'D4',.57,.036), (1.94,'Bb3',1.09,.049), (3.16,'D4',.73,.045),
            (5.289,'G4',.53,.037), (5.90,'F4',.76,.048), (6.66,'Eb4',.61,.042),
            (7.25,'C4',.53,.031), (7.91,'F#4',1.03,.046), (9.037,'A4',.70,.058),
            (9.876,'D5',.98,.072), (10.938,'Bb4',.59,.061), (11.60,'A4',.26,.045),
            (11.923,'Bb4',.98,.059), (12.98,'G4',.76,.042), (15.947,'D5',.879,.048)):
        m.note('violin', at, note, v, length, .492, .562)
        m.note('silk', at-.063, note, v*.76, length, -.474, .421)
    # Snow on the lake, the little post office, a spoon against porcelain.
    air(m, -.48, 5.63, .009, low=155, high=2128)
    m.note('chime', .014, 'Bb4', .094, 2.473, -.17, .639)
    twirl(m, .014, .073, .055, 'F4 Bb4 D5 F5', kind='glass')
    for i, amount in enumerate((.039, .017, .031, .013, .025, .047, .029)):
        jingle(m, BAR*i+.003, amount*1.23, -.23 if i%2 else .25, .925+.02*i, 7)
        if i in (1, 2, 4, 5, 6):
            jingle(m, BAR*i+1.298, .015, .29 if i%2 else -.271, 1.102, 4)
    knock(m, 4.047, .054, 2.417, -.238)
    knock(m, 4.191, .029, 3.528, -.17)
    for at, n, vol in ((6.638,'C6',.07), (6.775,'F6',.038)):
        m.note('glass', at, n, vol, .671, .472, .271)
        knock(m, at, .021, 4.811, .457, .829)
    # The supper table opens out to the library. Orbiting glints answer
    # the octave string melody from the other side of the room.
    tap(m, 9.462, 'roll', .036, -.124, .473)
    twirl(m, 9.394, .090, .061, 'A3 D4 F#4 A4 C5 D5 F#5', kind='harp')
    m.note('chime', 10.02, 'G4', .094, 2.516, .23, .627)
    twirl(m, 10.057, .094, .071, 'D5 G5 Bb5 D6 G6', kind='glass')
    twirl(m, 11.461, .101, .045, 'D6 Bb5 G5 D5 Bb4', left=.588, right=-.52)
    air(m, 11.85, 2.41, .011, low=141, high=2316)
    # One quiet turn of the mechanism, then the sleigh crosses the stereo field.
    for j in range(6):
        knock(m, 14.014 + j*EIGHTH, .013 if j%2 else .018, 4.2+.38*(j%2), -.094)
    flyby(m, 16.423, 2.437, .033, .92, .81)
    for j, volume in enumerate((.012, .019, .038, .043, .032, .022, .014)):
        jingle(m, 15.521 + .248*j, volume, -.71+.235*j, 1.041-.024*j, 7)
    m.note('glass', 16.05, 'F5', .111, 1.24, -.293, .492)
    m.note('glint', 16.675, 'Bb6', .087, .921, .311, .524)


def nocturne():
    m = Mix(len(SCORE)*BAR, seed=1743)
    for i, (notes, line, level) in enumerate(SCORE):
        t = i*BAR+.016
        chord = tones(notes)
        melody(m, i, t, line, level)
        waltz(m, i, t, chord, level)
        strings(m, i, t, chord, level)
    scene(m)
    key.cache_clear()
    dry = m.render(decay=2.716, lowcut=38)
    # A gentle high shelf puts back some air above the felt and string bed.
    return dry + .44*filt(dry, 2810, 'highpass', n=1)


def record(path=DEST):
    y = master(nocturne(), -14.1, .657)
    if y.shape != (SR*18, 2) or not np.isfinite(y).all():
        raise ValueError('Expected 18 seconds of finite stereo audio')
    save(path, y)
    print(path)
    return path


if __name__ == '__main__':
    record()
