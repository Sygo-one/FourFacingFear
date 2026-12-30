from fontTools.ttLib import TTFont; import glob,shutil,os,numpy as np
from PIL import Image,ImageDraw,ImageFilter; from scipy import ndimage as nd
os.makedirs('/tmp/x/Fonts',exist_ok=True); os.makedirs('/tmp/x/UI',exist_ok=True)
for p,n in(('caveat-brush','CaveatBrush'),('permanent-marker','PermanentMarker')):
    f=TTFont(f'node_modules/@fontsource/{p}/files/{p}-latin-400-normal.woff2'); f.flavor=None; f.save(f'/tmp/x/Fonts/{n}.ttf'); shutil.copy(f'node_modules/@fontsource/{p}/LICENSE',f'/tmp/x/Fonts/{n}-LICENSE.txt'); c=f.getBestCmap(); print(n,len(c),[ch for ch in 'éèàç!?/+-:\'"<>()[]…0' if ord(ch) not in c])
r=np.random.default_rng(8); W,H=1024,256
def n1(sig,s,n): g=nd.gaussian_filter1d(np.random.default_rng(s).standard_normal(n),sig,mode='wrap'); return g/g.std()
top=30+7*n1(60,1,W)+3*n1(9,2,W); bot=H-30+7*n1(70,3,W)+3*n1(8,4,W); y,x=np.mgrid[0:H,0:W]
lef=34+16*n1(9,5,H)+9*n1(2.2,6,H); rig=W-46+22*n1(7,7,H)+13*n1(1.8,8,H)
d=np.minimum.reduce([y-top[None],bot[None]-y,x-lef[:,None],rig[:,None]-x]); a=np.clip(d/2.2+.5,0,1)
st=nd.gaussian_filter(r.standard_normal((H,W)),(1.0,70)); st/=st.std(); fade=np.clip((x-W*.80)/(W*.2),0,1)+np.clip((W*.07-x)/(W*.07),0,1)*.6; a*=1-np.clip(fade*(st*.9+.35),0,1)*.9
a=nd.gaussian_filter(a,.7); Image.fromarray(np.dstack([np.full((H,W,3),255.),a*255]).astype('u1'),'RGBA').save('/tmp/x/UI/T_Brush.png')
S=4; n=128
k=Image.new('RGBA',(n*S,n*S),(0,0,0,0)); g=ImageDraw.Draw(k); g.rounded_rectangle((8*S,12*S,120*S,122*S),26*S,fill=(52,38,28,255)); g.rounded_rectangle((8*S,6*S,120*S,112*S),26*S,fill=(243,236,217,255)); g.rounded_rectangle((14*S,11*S,114*S,107*S),21*S,outline=(255,251,238,255),width=3*S); k.resize((n,n),Image.LANCZOS).save('/tmp/x/UI/T_Key.png')
for side in('Left','Right'):
    m=Image.new('RGBA',(n*S,n*S),(0,0,0,0)); g=ImageDraw.Draw(m); C=(243,236,217,255); D=(38,28,20,255); O=(255,142,38,255)
    box=(28*S,5*S,100*S,123*S); g.rounded_rectangle((28*S,9*S,100*S,126*S),36*S,fill=D); g.rounded_rectangle(box,36*S,fill=C)
    b=Image.new('L',m.size,0); q=ImageDraw.Draw(b); q.rounded_rectangle((33*S,10*S,95*S,118*S),31*S,fill=255); h=Image.new('L',m.size,0); q=ImageDraw.Draw(h); q.rectangle(((28 if side=='Left' else 64)*S,0,(64 if side=='Left' else 100)*S,56*S),fill=255)
    from PIL import ImageChops; m.paste(O,(0,0),ImageChops.multiply(b,h)); g=ImageDraw.Draw(m); g.line((64*S,8*S,64*S,56*S),fill=D,width=4*S); g.line((30*S,56*S,98*S,56*S),fill=D,width=4*S); g.rounded_rectangle((59*S,22*S,69*S,44*S),5*S,fill=D); m.resize((n,n),Image.LANCZOS).save(f'/tmp/x/UI/T_Mouse{side}.png')
o=Image.new('RGB',(1100,420),(90,70,60)); 
def pl(p,xy,s=None,t=None):
    i=Image.open('/tmp/x/UI/'+p).convert('RGBA'); 
    if t: q=np.array(i).astype(float)*np.array([*t,1]); i=Image.fromarray(q.astype('u1'),'RGBA')
    i=i.resize(s) if s else i; o.paste(i,xy,i)
pl('T_Brush.png',(20,10),(1024,256),(.06,.05,.05)); pl('T_Key.png',(40,280)); pl('T_MouseLeft.png',(200,280)); pl('T_MouseRight.png',(360,280)); o.save('ui.png')
