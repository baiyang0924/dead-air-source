"""Original two-voice radio play and a short studio log. No reference recording."""
from pathlib import Path
import os
os.chdir(Path(__file__).resolve().parent)
os.environ['HF_HUB_OFFLINE']='1'
import cast
def desk(text,style):
    return (text,'serena','女话务员，普通话，隔着耳机和一个熟悉的人低声说话。像真实的电影对白，'+style)
def operator(text,style):
    return (text,'uncle_fu','成年男子，低沉而温暖的普通话，声音贴近麦克风。克制，'+style)
cast.lines=[
    desk('北辰，帮我录个声音。','安静，有点犹豫，像是一个小小的请求。'),
    operator('什么声音？','简短地反问，轻轻扬起语气。'),
    desk('每天早上，叫醒我们的那个。','像在回忆，带一点笑意，轻轻地说。'),
    operator('听。','只说一个字就停，轻声提醒。'),
    desk('北辰？','带着疑问，有点担心。'),
    operator('钟停了。','留一点气声，怅然，语速缓慢。'),
    desk('等一下。','忽然听到异响，迅速打断。'),
    desk('天怎么又亮了？','惊讶，感觉到了危险，带一丝紧张，压低声音。'),
    desk('你录下来了吗？','像在黑暗里轻声问，无力，声音有些颤抖。'),
    operator('嗯。你听。','轻声回答，略带安心的笑意，两个短句之间稍作停顿。'),
    desk('现在呢？','在安静的房间里试音，轻声问对方。'),
    operator('听得很清楚。','轻半拍回答，语气放松，肯定。'),
    desk('连这个，也听得见？','低声，有点顽皮地试探，轻轻反问。'),
    operator('你又在敲空格。','微笑着回答，像两个熟悉的朋友在聊天。'),
    desk('答对了。','轻声笑一下，很开心，简短。')]
if __name__=='__main__':
    model=cast.voice_model(True)
    for tag,seed,direction in [('BellA',7431,''),('BellB',4026,'保持日常说话的速度，语气自然，收尾干净。')]:
        for a,b in [(1,5),(5,9),(9,13),(13,16)]:
            cast.take(model,tag,list(range(a,b)),seed+a,direction)
    cast.report('finished')
