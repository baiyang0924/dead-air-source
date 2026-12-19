"""Inspect the actual DEAD AIR 2.3 deliverables, including decoded frames.

Example: python Promo/film/review_sortie.py take230 --preview
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import subprocess

import numpy as np

ROOT = Path(__file__).resolve().parents[2]
FPS, SECONDS = 60, 48
FRAMES = FPS * SECONDS
WIDTH, HEIGHT = 320, 180


def require(condition, message):
    if not condition:
        raise ValueError(message)


def scene_starts(folder):
    edit = (folder / 'play.ffconcat').read_text('ascii')
    durations = [round(float(t) * FPS) for t in re.findall(r'^duration ([\d.]+)$', edit, re.M)]
    require(durations and sum(durations) == FRAMES and min(durations) > 0, 'Unexpected edit length')
    return np.cumsum([0] + durations[:-1]).tolist()


def inspect_streams(path, width):
    info = json.loads(subprocess.check_output([
        'ffprobe', '-v', 'error', '-show_streams', '-show_format', '-of', 'json', path]))
    video, audio = info['streams']
    container = info['format']
    require((video['width'], video['height']) == (width, width * 9 // 16), 'Unexpected dimensions')
    require(video['codec_name'] == 'h264' and video['pix_fmt'] == 'yuv420p', 'Unexpected video format')
    for key in ['color_space', 'color_transfer', 'color_primaries']:
        require(video.get(key) == 'bt709', f'Incorrect {key}')
    require(video['r_frame_rate'] == video['avg_frame_rate'] == '60/1', 'Frame rate')
    require(int(video['nb_frames']) == FRAMES, 'Frame count')
    require(audio['channels'] == 2 and audio['sample_rate'] == '48000'
            and audio['codec_name'] == 'aac', 'Expected 48 kHz stereo AAC')
    for stream in [video, audio, container]:
        require(abs(float(stream['duration']) - SECONDS) < .001, 'Duration or A/V sync')
    tags = container['tags']
    require(tags.get('artist') == 'baiyang0924' and '免费' in tags.get('description', ''),
            'Check creator and free notice')
    pts = subprocess.check_output(['ffprobe', '-v', 'error', '-show_entries', 'packet=pts_time',
                                   '-select_streams', 'v:0', '-of', 'csv=p=0', path])
    times = np.sort(np.array(pts.splitlines(), dtype=np.float64))
    require(len(times) == FRAMES and np.max(np.abs(times - np.arange(FRAMES) / FPS)) < .00001,
            'Missing or duplicate presentation timestamp')
    print(width, 'PTS, metadata, duration, codec and color verified', flush=True)


def inspect_picture(path, cuts):
    """Decode every frame and flag unintended holds, one-frame cuts and black frames."""
    cmd = ['ffmpeg', '-nostdin', '-v', 'error', '-xerror', '-i', path, '-an',
           '-vf', f'scale={WIDTH}:{HEIGHT}:flags=area,format=gray',
           '-fps_mode', 'passthrough', '-f', 'rawvideo', '-']
    previous = None
    deltas, dark = [], []
    slow = longest = 0
    with subprocess.Popen(cmd, stdout=subprocess.PIPE) as decoder:
        for n in range(FRAMES):
            frame = decoder.stdout.read(WIDTH * HEIGHT)
            if len(frame) != WIDTH * HEIGHT:
                raise ValueError(f'Truncated frame {n}')
            values = np.frombuffer(frame, dtype=np.uint8).astype(np.int16)
            if values.max() < 40 or values.std() < 3:
                dark.append(n)
            change = float(np.abs(values - previous).mean()) if n else 0.
            previous = values
            deltas.append(change)
            slow = slow + 1 if change < .06 and n < 44 * FPS else 0
            longest = max(slow, longest)
        require(not decoder.stdout.read() and not decoder.wait(), 'Frame count or video decode')
    title = cuts[-1]
    print('Dark frames', dark, 'longest near-static run', longest, flush=True)
    require(all(n < 7 or title <= n < title + 9 or FRAMES - 20 <= n for n in dark),
            'Black frame outside a planned fade')
    require(longest < 25, 'Long hold during gameplay')
    # A large jump immediately before a cut is worth checking by eye. For
    # example, one extra frame from a different observer camera can slip in.
    edges = [(j, round(deltas[j], 1)) for c in cuts[1:] for j in (c - 1, c + 1)
             if j < FRAMES and deltas[j] > 27]
    print('Review adjacent jumps', edges)
    print('Largest changes outside cuts', sorted(
        ((round(delta, 1), n) for n, delta in enumerate(deltas) if n not in cuts), reverse=True)[:8])


def inspect_audio(path):
    result = subprocess.run(['ffmpeg', '-nostdin', '-nostats', '-xerror', '-i', path,
                             '-map', '0:a', '-af', 'loudnorm=I=-14:TP=-1.5:LRA=9:print_format=json',
                             '-f', 'null', '-'], capture_output=True, check=True)
    line = result.stderr.decode('utf8', 'replace')
    data = json.loads(line[line.rindex('{'):line.rindex('}') + 1])
    print('Integrated', data['input_i'], 'LUFS, peak', data['input_tp'], 'dBTP, LRA', data['input_lra'], 'LU')
    require(-16 < float(data['input_i']) < -12 and float(data['input_tp']) < -1,
            'Review dialogue, score and game audio balance')


def review(path, width, cuts):
    inspect_streams(path, width)
    inspect_picture(path, cuts)
    inspect_audio(path)
    with path.open('rb') as f:
        digest = hashlib.file_digest(f, 'sha256').hexdigest()
    print(path.name, path.stat().st_size, digest, 'PASS', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('folder')
    parser.add_argument('--width', type=int, choices=[1920, 3840], default=3840)
    parser.add_argument('--preview', action='store_true')
    args = parser.parse_args()
    if not re.fullmatch(r'[A-Za-z0-9_]{1,23}', args.folder):
        parser.error('Use the original recording tag')
    folder = ROOT / 'Runs' / args.folder
    cuts = scene_starts(folder)
    review(folder / 'gameplay.mp4', args.width, cuts)
    if args.preview:
        review(folder / 'preview.mp4', 1280, cuts)
