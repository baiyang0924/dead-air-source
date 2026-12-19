"""Two original shorts. Qwen CustomVoice presets only, no reference track."""
import os
from pathlib import Path
os.chdir(Path(__file__).resolve().parent)
os.environ['HF_HUB_OFFLINE']='1'
import cast
home='年轻女生正给妈妈发语音消息。用柔和、亲切、自然的普通话，带一点笑意，节奏舒缓。'
radio='女话务员，克制而清晰，像在一段有干扰的电台通话中说话。'
field='成年男队员，温和的中低音，平静而简短地对着无线电说。'
cast.lines=[
 ('妈，我到啦。','serena',home+'语尾轻快，报个平安。'),
 ('你总问我，新宿舍长什么样。','serena',home),
 ('我带你转一圈。','serena',home+'有一点小得意。'),
 ('进门左手边，这一格是我的。','serena',home),
 ('右边就是洗手间。','serena',home),
 ('我们四个人，睡上铺。','serena',home),
 ('下面呢，是自己的书桌。','serena',home),
 ('我挑了靠窗的这张。','serena',home),
 ('你看，阳台上还有洗衣机。','serena',home),
 ('好啦，她们叫我去吃饭了。','serena',home+'像是被同伴喊了一声，有点开心。'),
 ('放心吧，我在这儿挺好的。','serena',home+'轻声说，像是要结束通话。'),
 ('北辰，能听见吗？','serena',radio+'平静，试探。'),
 ('能。','uncle_fu',field),
 ('要是又断了呢？','serena',radio+'语气有点不安。'),
 ('老规矩。','uncle_fu',field),
 ('敲两下。','uncle_fu',field+'轻声，笃定。'),
 ('空中支援已进场。','serena',radio+'语速稍快，专业。'),
 ('北辰？','serena',radio+'等了很久，忽然紧张，试探着喊出对方的名字。'),
 ('北辰，回话！','serena',radio+'稍稍急切，清晰有力，叫对方回应。'),
 ('收到。','serena',radio+'终于等到了回应，舒一口气，温暖而坚定。')]
if __name__=='__main__':
    model=cast.voice_model(True)
    for name,seed,extra in (('SignalA',4406,''),('SignalB',25507,'不拖长音，像日常说话一样自然。')):
        for i in (1,5,9,12,16,19):
            j={1:5,5:9,9:12,12:16,16:19,19:21}[i]
            cast.take(model,name,list(range(i,j)),seed+i,extra)
    cast.report('finished')
