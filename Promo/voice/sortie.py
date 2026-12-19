"""Dialogue for the 2.3 flight film. Local preset voices, no reference audio."""
from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
os.environ['HF_HUB_OFFLINE']='1'
import cast
cast.lines=[
 ('北辰，听得见吗？','serena','指挥台的年轻女调度员，耳机里一片杂音。急切而克制地呼叫同伴，咬字清晰。'),
 ('听见了。','uncle_fu','中年男性飞行员，沉着有力，声音略有沙哑，简短回应。'),
 ('你们到哪儿了？','serena','年轻女调度员，有点着急，追问同伴的位置，语气自然。'),
 ('抬头。','uncle_fu','低沉男性飞行员，带一点微笑，镇定、简洁有力。'),
 ('航线确认。','serena','冷静干练的女调度员，咬字清楚、短促，语气肯定。'),
 ('我们接手。','uncle_fu','男人低沉而自信，声音饱满有力度，像在驾驶舱里回答。'),
 ('北辰，这次别失联了。','serena','女调度员松了口气，放低声音，关心同伴，认真中稍有担忧。'),
 ('我一直都在。','uncle_fu','沉稳男中音，松一口气，轻声对同伴说，语调温暖坚定。'),
]
def package():
    import soundfile as sf
    from scipy.signal import resample_poly
    result=Path('sortie')
    result.mkdir(exist_ok=True)
    # '收到' and the name are existing 48 kHz stems from the original trailer.
    for i,tag in enumerate('B-BAAABB',1):
        if tag=='-':continue
        x,s=sf.read(Path('takes')/('sortie'+tag)/f'{i:02}.wav')
        assert s==24000
        sf.write(result/f'{i:02}.wav',resample_poly(x,2,1),48000,subtype='PCM_24')
if __name__=='__main__':
    model=cast.voice_model(True)
    for tag,seed,extra in (('sortieA',2381,''),('sortieB',14583,'用自然的普通话，语速稍快，像真实对话。')):
        for start in [1,5]:
            cast.take(model,tag,list(range(start,start+4)),seed+start,extra)
    package()
    cast.report('finished')
