from PIL import Image,ImageOps,ImageDraw
import sys,os
from pathlib import Path
name,ww,cc,ff=sys.argv[1:5]
w,c=int(ww),int(cc); h=w*9//16
folder=Path('Game/Saved/FieldQA')/name
if not folder.is_dir():folder=Path(name)
frames=[folder/(('f%05d.png'%int(f)) if f.isnumeric() else f+'.png') for f in ff.split(',')] if ff!='*' else sorted(folder.glob('*.png'))
out=Image.new('RGB',(c*w,((len(frames)-1)//c+1)*h))
for i,f in enumerate(frames):
    try:
        with Image.open(f) as img:a=img.convert('RGB').resize((w,h),Image.Resampling.LANCZOS)
        ImageDraw.Draw(a).text((4,3),f.stem,stroke_width=1,stroke_fill='black')
        out.paste(a,((i%c)*w,(i//c)*h))
    except Exception as e:print(f,e)
out.save('Runs/contact.jpg',quality=93)

