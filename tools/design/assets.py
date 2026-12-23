"""Turns the renders into the plugin's pictures.   python3 assets.py RENDERDIR ../../res/gui"""
import sys, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
src,out=sys.argv[1:3]; K=2; X0,Y0,WW,HH=50,44,1400,440
def jpg(im,n,q=90): im.save(f'{out}/{n}.jpg',quality=q,subsampling=0)
panel=Image.open(f'{src}/panel.png').convert('RGB'); assert panel.size==(1500*K,960*K)
for i,(x,y) in enumerate(((36,576),(1440,576),(36,928),(1440,928))):     # the screws, rendered again with light of their own
    c=(x*K+2,y*K+2,(x+24)*K-2,(y+24)*K-2); panel.paste(Image.open(f'{src}/s{i}.png').convert('RGB').crop(c),c[:2])
x=Image.open(f'{src}/fxrow.png').convert('RGB') if __import__('os').path.exists(f'{src}/fxrow.png') else None      # a part rendered later: DELAY and REVERB
if x: c=(750*K,768*K,1452*K,916*K); panel.paste(x.crop(c),c[:2])
x=f'{src}/toprow.png'
if __import__('os').path.exists(x): c=(42*K,602*K-42,1458*K,742*K); panel.paste(Image.open(x).convert('RGB').crop(c),c[:2])
# traces of use on the deck only, never over a part: dust and a few hair-thin scratches
random.seed(11); wear=Image.new('L',panel.size,0); d=ImageDraw.Draw(wear)
free=lambda x,y: not any(abs(x-(100+100*i))<56 and abs(y-672)<72 for i in range(14)) and not any(abs(x-round(62+344*(g+.5)+104*(i-1)))<58 and abs(y-852)<74 for g in range(4) for i in range(3)) and abs(y-596)>12 and abs(y-778)>12
n=0
while n<190:
    x,y=random.uniform(44,1456),random.uniform(580,950)
    if not free(x,y): continue
    r=random.choice((.5,.5,.6,.8,1.1)); d.ellipse((x*K-r,y*K-r,x*K+r,y*K+r),fill=random.randint(40,120)); n+=1
n=0
while n<9:
    x,y=random.uniform(60,1440),random.uniform(735,765) if n%2 else random.uniform(922,944); L=random.uniform(12,46); a=random.uniform(-.25,.25)
    if free(x,y) and free(x+L,y): d.line((x*K,y*K,(x+L)*K,(y+a*L)*K),fill=random.randint(28,55),width=1); n+=1
wear=wear.filter(ImageFilter.GaussianBlur(.6)); panel=Image.composite(Image.new('RGB',panel.size,(196,186,172)),panel,wear.point(lambda v:int(v*.75)))
# the window: every state gets the frame's corners and the shadow of the hood
box=(X0*K,Y0*K,(X0+WW)*K,(Y0+HH)*K); frame=panel.crop(box)
m=Image.new('L',(WW*K*2,HH*K*2),0); ImageDraw.Draw(m).rounded_rectangle((3*K*2,3*K*2,(WW-3)*K*2,(HH-3)*K*2),10*K*2,fill=255); m=m.resize((WW*K,HH*K),Image.LANCZOS)
yy=np.arange(HH*K)[:,None]/K; xx=np.arange(WW*K)[None]/K
sh=(1-.75*np.exp(-yy/16))*(1-.55*np.exp(-xx/9))*(1-.45*np.exp(-(WW-xx)/9))*(1-.35*np.exp(-(HH-yy)/8))
M=[Image.open(f'{src}/mech{f}.png').convert('RGB') for f in range(10)]; rest=np.asarray(M[0]).astype(np.int16)
for f in range(10):
    a=np.asarray(M[f]).astype(np.int16)
    if f:       # what does not move is the same picture in every state: nothing may flicker
        d=np.abs(a-rest).max(2); d[:166]=0; d[824:]=0; w=Image.fromarray(((d>14)*255).astype('uint8')).filter(ImageFilter.MedianFilter(5)).filter(ImageFilter.MaxFilter(9)).filter(ImageFilter.GaussianBlur(2)); w=np.asarray(w)[...,None]/255.; a=a*w+rest*(1-w)
    a=Image.fromarray(a.clip(0,255).astype('uint8')).crop((0,5*K,WW*K,(5+HH)*K)); a=Image.fromarray((np.asarray(a)*sh[...,None]).astype('uint8'))
    a=Image.composite(a,frame,m); jpg(a,f'mech{f}',88)
    if f==0: panel.paste(a,box[:2])
jpg(panel,'panel',91)
# sprites: colour and one alpha; the shadow runs out before the picture's edge
def sprite(im):
    a=np.asarray(im.convert('RGBA')).astype(float); h,w=a.shape[:2]; r=np.hypot(np.arange(w)[None]-w/2+.5,np.arange(h)[:,None]-h/2+.5)/(w/2); fade=np.clip((.99-r)/.22,0,1); al=a[...,3]
    al=np.where(al>=235,al,np.clip((al-5)*1.02,0,255)*fade); return Image.fromarray(np.where(al[...,None]>8,a[...,:3],0).astype('uint8')),Image.fromarray(al.astype('uint8'))
F=[sprite(Image.open(f'{src}/knob{k:02d}.png')) for k in range(96)]; w=F[0][0].size[0]
s=Image.new('RGB',(12*w,8*w))
for k,(c,_) in enumerate(F): s.paste(c,(k%12*w,k//12*w))
jpg(s,'knobs',90); F[0][1].save(f'{out}/knobs_alpha.png')
