"""Integrate the luminous sheets in a periodic 360 degree chart. No source photography."""
import moderngl as gl
import numpy as np
from pathlib import Path
from PIL import Image

root=Path(__file__).resolve().parents[2]
out=root/'Art'/'bake'
out.mkdir(exist_ok=True,parents=True)
ctx=gl.create_standalone_context(require=430)
tex=ctx.texture((512,512),1,np.random.default_rng(2425).integers(0,256,(512,512),dtype='u1').tobytes())
tex.filter=(gl.LINEAR,gl.LINEAR)
tex.use(0)
program=ctx.program(vertex_shader="""#version 430
out vec2 uv;void main(){uv=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(2.*uv-1.,0.,1.);}""",
    fragment_shader=Path(__file__).with_name('curtain.frag').read_text("utf-8-sig"))
program['nTex'].value=0
img=ctx.texture((4096,1024),4,dtype='f2')
f=ctx.framebuffer([img])
f.use()
draw=ctx.vertex_array(program,[])
# Bound the desktop driver workload even on a battery-powered machine.
for k in range(16):
    ctx.scissor=(0,k*64,4096,64)
    draw.render(mode=gl.TRIANGLES,vertices=3)
    ctx.finish()
linear=np.frombuffer(img.read(),dtype='f2').reshape(1024,4096,4)[:,:,:3].astype('f4')
assert np.isfinite(linear).all()
radiance=np.clip(linear*.57,0,1)
s=np.where(radiance<.0031308,radiance*12.92,1.055*radiance**(1/2.4)-.055)
Image.fromarray(np.uint8(s*255+.5)).save(out/'Borealis.png')
Image.fromarray(np.uint8(255*np.clip((linear[::-1]+.023)**.61,0,1))).resize((1536,384)).save(out/'BorealisCheck.jpg',quality=95)
print('aurora 4096x1024',linear.max(),np.percentile(linear,[25,50,75,95,99]))
