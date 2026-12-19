"""Quieter reads for the last half of the call."""
import chimes
from chimes import cast
if __name__=='__main__':
    voice=cast.voice_model(True)
    prior=cast.lines[:]
    for k,seed,more in [('BellC',4467,'小声，忧伤的气声，语速缓慢，温柔，自然。'),
                       ('BellD',5141,'压低声音，带着一丝不安，说给自己听，清楚自然，克制而真实。')]:
        cast.lines=[(t,s,('成年女性，音调稍低，普通话电影对白。' if s=='serena' else '中年男性，低沉浑厚的普通话电影对白。')+more) for t,s,d in prior]
        for a,b in [(1,4),(4,7),(7,11)]:
            cast.take(voice,k,list(range(a,b)),seed+a)
    cast.report('finished')
