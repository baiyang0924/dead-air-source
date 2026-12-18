"""Directed speech generation. Official Qwen3-TTS 1.7B CustomVoice, preset speakers only."""
import os,time,json,random,sys,gc
from pathlib import Path
import numpy as np, soundfile as sf
import torch
from qwen_tts import Qwen3TTSModel
torch.set_num_threads(5);torch.set_num_interop_threads(1)
torch.backends.cuda.matmul.allow_tf32=True
torch.backends.cudnn.allow_tf32=True
torch.set_float32_matmul_precision('high')
start=time.time()
def report(*args):print(round(time.time()-start,3),*args,flush=True)
lines=[
('北辰，这里是指挥台。能听见吗？','serena','成年女性无线电调度员。简洁、平稳、专业，最后一句带一点焦急的询问，像真人交谈。'),
('收到。我们已经到了。','uncle_fu','中年男性队长，声音低沉平静，放低音量，利落地回复，克制而自然。'),
('等等……我这边，只剩你一个信号了。','serena','女调度员忽然发现不对，紧张、吃惊，停顿一瞬，压低声音冷静确认，有点不安。'),
('关掉定位。','uncle_fu','用低沉有力的男中音，轻声命令，果断神秘，像只对一个人说话。'),
('听。','uncle_fu','低沉的成年男声，贴近耳边，压低嗓音提醒，短促而清晰。'),
('他们都在。','uncle_fu','男中低音，声音低沉沙哑，带一丝笑意，沉稳而笃定，不张扬。'),
('北辰，全员上线。','serena','成年女调度员，快速而专业地下达紧急命令，坚定、果断而清晰。'),
('行动！','uncle_fu','低沉有力的男人，急促、干脆地发令，像实战时的喊话，带一丝嘶哑。'),
('信号恢复。','serena','女性调度员略松了一口气，用专业、清晰的声音简短地报告情况。'),
('一个都没少。','uncle_fu','男人微微喘息，低沉而笃定，有一丝欣慰和自豪，平静地收尾。'),
('失频地带。','uncle_fu','低沉、厚重、略带沙哑的男性电影预告旁白声，语速缓慢而有力量。'),
]
def voice_model(cuda):
 model=Qwen3TTSModel.from_pretrained(str(Path('qwen').resolve()),dtype=torch.bfloat16 if cuda else torch.float32,
     attn_implementation='sdpa', low_cpu_mem_usage=True)
 codec=model.model.speech_tokenizer
 codec.model.float().eval()
 if cuda:
  class CpuLookup(torch.nn.Module):
   def __init__(self,embed):super().__init__();self.cpu_handle=[embed]
   def forward(self,inputs):return self.cpu_handle[0](inputs.cpu()).to(inputs.device)
  torch.cuda.set_per_process_memory_fraction(0.288,0)
  talker=model.model.talker
  talker.model.text_embedding=CpuLookup(talker.model.text_embedding)
  talker.cuda()
  model.device=talker.device
  report('cuda reserved',torch.cuda.memory_reserved()/2**20)
 report('ready',model.get_supported_speakers())
 return model
def take(model,tag,ids,seed,extra='',male='uncle_fu',female='serena'):
 random.seed(seed);np.random.seed(seed);torch.manual_seed(seed)
 dest=Path('takes')/tag;dest.mkdir(parents=True,exist_ok=True)
 texts=[];speakers=[];direct=[]
 for i in ids:
  t,s,d=lines[i-1]
  texts.append(t)
  speakers.append(female if s=='serena' else male)
  direct.append(d+extra)
  (dest/('%02d.txt'%i)).write_text(t+'\n'+speakers[-1]+'\n'+direct[-1],encoding='utf8')
 report(tag,'begin',ids)
 with torch.inference_mode():
  waves,rate=model.generate_custom_voice(text=texts,speaker=speakers,language='Chinese',instruct=direct,
     max_new_tokens=80,do_sample=True,temperature=.79,top_p=.95,subtalker_temperature=.82)
 for i,x in zip(ids,waves):
  report(tag, i, len(x)/rate, x.min(), x.max())
  sf.write(str(dest/('%02d.wav'%i)),x,rate,subtype='FLOAT')
 report('peak reserved MiB',torch.cuda.max_memory_reserved()/2**20)
 gc.collect()
 if torch.cuda.is_available():torch.cuda.empty_cache()
if __name__=='__main__':
 cuda='--cpu' not in sys.argv
 report('loading')
 model=voice_model(cuda)
 if 'A' in sys.argv:take(model,'A',list(range(1,12)),15404)
 if 'B' in sys.argv:take(model,'B',list(range(1,12)),26645,'普通话，电影台词，有紧迫感。','uncle_fu','vivian')
 if 'C' in sys.argv:take(model,'C',list(range(1,12)),47412,'普通话。用短句、稍快的语速说话。军人，压低嗓音。','dylan','serena')
 if 'D' in sys.argv:take(model,'D',list(range(1,12)),91621,'自然松弛的电影对白。')

