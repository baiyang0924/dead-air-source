"""Build the interface fonts from the OFL source included in Weather13."""
import os
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTFont
from fontTools.varLib.instancer import instantiateVariableFont
infile=Path(os.environ.get('TF_WEATHER',r'F:\ZQStudio\Weather13'))/'BuildData/Fonts/NotoSansSC.ttf'
out=Path(__file__).resolve().parents[1]/'Game/Content/Type'
for weight,tag in [(450,'Interface'),(720,'Heading')]:
    font=TTFont(infile,recalcTimestamp=False)
    opts=subset.Options()
    opts.layout_features=['kern','liga','mark','locl']
    opts.name_IDs=['*'];opts.name_languages=['*'];opts.notdef_outline=True
    sub=subset.Subsetter(opts)
    sub.populate(unicodes=list(range(32,127))+list(range(0xa0,0x300))+list(range(0x2000,0x3400))+list(range(0x4e00,0xa000))+list(range(0xff00,0xffef)))
    sub.subset(font)
    instantiateVariableFont(font,{'wght':weight},inplace=True)
    for e in font['name'].names:
        names={i:'Shore '+tag for i in (1,4,16)}
        names.update({2:'Regular',17:'Regular',6:'Shore-'+tag})
        if e.nameID in names:e.string=names[e.nameID].encode(e.getEncoding())
    font.save(out/(tag+'.ttf'))
    print(tag,len(font.getGlyphOrder()),flush=True)
