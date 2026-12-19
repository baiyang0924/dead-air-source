"""A continuous in-character voice message for the room tour."""
from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
os.environ['HF_HUB_OFFLINE']='1'
import cast
postcard=[
'妈，我到啦。你总问我，新宿舍长什么样。来，我带你转一圈。',
'一开门，左边就是衣柜。这一格是我的。右边呢，是洗手间。',
'我们四个人，床在上面，底下是各自的书桌。我挑了靠窗的这张。',
'你看，洗衣机、烘干机，还有台小冰箱。对面还能洗漱。',
'好了，她们叫我去吃饭啦。放心吧，我在这儿挺好的。']
if __name__=='__main__':
    model=cast.voice_model(True)
    for n in range(2):
        seed=1557+n*96
        dest=Path('takes')/('Letter'+str(n))
        dest.mkdir(exist_ok=True)
        cast.random.seed(seed);cast.np.random.seed(seed);cast.torch.manual_seed(seed)
        for i,texts in [(0,postcard[:3]),(3,postcard[3:])]:
            with cast.torch.inference_mode():
                waves,rate=model.generate_custom_voice(text=texts,speaker=['serena']*len(texts),language='Chinese',
                   instruct=['像大学生刚到学校，在微信里跟妈妈边走边聊。语气放松，温暖轻快，清晰自然的普通话。'+('带点俏皮。' if n else '真诚而亲切。')]*len(texts),
                   max_new_tokens=163,do_sample=True,temperature=.70,top_p=.91,subtalker_temperature=.76)
            for j,x in enumerate(waves):
                cast.sf.write(str(dest/f'{i+j+1:02d}.wav'),x,rate,subtype='FLOAT')
                cast.report(n,i+j+1,len(x)/rate)
    cast.report('finished')
