from PIL import Image,ImageDraw,ImageFilter; import numpy as np, math
S=4; N=256; INK=(22,14,12,255); BR=(150,120,84,255); DK=(74,56,40,255); WH=(244,236,220,255); OC=(150,98,52,255); PK=(196,112,96,255)
def curve(P,n=24):
    P=np.array(P,float); Q=np.r_[[2*P[0]-P[1]],P,[2*P[-1]-P[-2]]]; o=[]
    for i in range(len(P)-1):
        a,b,c,d=Q[i:i+4]
        for t in np.arange(n)/n: o.append(.5*(2*b+(c-a)*t+(2*a-5*b+4*c-d)*t*t+(3*b-a-3*c+d)*t**3))
    return [tuple(p) for p in o+[P[-1]]]
def cat(state):
    im=Image.new('RGBA',(N*S,N*S),(0,0,0,0)); d=ImageDraw.Draw(im); k=lambda P:[(x*S,y*S) for x,y in P]; line=lambda P,w,c=INK: d.line(k(P),fill=c,width=int(w*S),joint='curve')
    def dot(x,y,a,b,c): d.ellipse([(x-a)*S,(y-b)*S,(x+a)*S,(y+b)*S],fill=c)
    head=curve([(40,150),(42,104),(66,72),(128,60),(190,72),(214,104),(216,150),(186,200),(128,216),(70,200),(40,150)],20)
    up=8 if state!='sleep' else 0
    earL=[(46,112),(40,30-up),(108,70)]; earR=curve([(210,112),(222,60-up),(206,34-up),(186,36-up),(148,70)],14)
    for e in(earL,earR): d.polygon(k(e),fill=BR); line(list(e),9); 
    d.polygon(k([(56,94),(52,50-up),(90,74)]),fill=PK); d.polygon(k([(200,94),(207,62-up),(194,50-up),(168,72)]),fill=PK)
    d.polygon(k(head),fill=BR); m=Image.new('L',im.size,0); ImageDraw.Draw(m).polygon(k(head),fill=255)
    q=Image.new('RGBA',im.size,(0,0,0,0)); e=ImageDraw.Draw(q); e2=lambda P,c: e.polygon(k(P),fill=c)
    e2(curve([(20,240),(50,176),(92,150),(110,120),(128,112),(146,120),(164,150),(206,176),(236,240),(20,240)]),WH); e2([(117,52),(125,52),(127,100),(118,104)],WH); e2([(130,58),(136,58),(136,94),(131,96)],WH)
    for x in(84,100,152,168): e.line(k([(x,56),(x+(128-x)*.12,86)]),fill=DK,width=8*S)
    for s in(-1,1): e.line(k([(128+s*96,128),(128+s*68,126)]),fill=DK,width=7*S); e.line(k([(128+s*92,148),(128+s*70,142)]),fill=DK,width=6*S)
    e2(curve([(112,104),(110,140),(114,160),(142,160),(146,140),(144,104),(112,104)]),OC); im.paste(q,(0,0),Image.composite(q.getchannel('A'),Image.new('L',im.size,0),m)); d=ImageDraw.Draw(im); line(head+[head[1]],9)
    d.polygon(k(curve([(114,156),(128,152),(142,156),(130,170),(126,170),(114,156)],8)),fill=PK); line(curve([(114,156),(128,152),(142,156),(130,170),(126,170),(114,156)],8),4)
    if state=='sees':
        d.polygon(k(curve([(92,180),(128,172),(164,180),(150,208),(128,212),(106,208),(92,180)],10)),fill=(70,10,12,255)); line(curve([(92,180),(128,172),(164,180),(150,208),(128,212),(106,208),(92,180)],10),5); [d.polygon(k([(128+s*26-6,178),(128+s*26+6,177),(128+s*25,198)]),fill=WH) for s in(-1,1)]
    else:
        line([(128,168),(128,178)],5); [line(curve([(128,178),(128+s*14,188),(128+s*30,184 if state=='sleep' else 192)],10),5.5) for s in(-1,1)]
    for s in(-1,1):
        cx=128+s*44; cy=126
        if state=='sleep': line(curve([(cx-22,cy-4),(cx-10,cy+9),(cx+8,cy+10),(cx+22,cy-2)],10),8); continue
        h=dict(half=9,open=23,sees=27)[state]; w=27; P=curve([(cx-w,cy),(cx-w*.4,cy-h),(cx+w*.4,cy-h),(cx+w,cy),(cx+w*.4,cy+h),(cx-w*.4,cy+h),(cx-w,cy)],12); col=dict(half=(190,176,60,255),open=(246,226,60,255),sees=(255,70,36,255))[state]
        d.polygon(k(P),fill=col); dot(cx,cy,dict(half=4,open=6,sees=4)[state],h*.86,INK); line(P+[P[1]],6.5)
        slant=dict(half=5,open=8,sees=16)[state]; line([(cx-s*30,cy-h-2+slant*.9),(cx+s*30,cy-h-4-slant*.5)],9)
        dot(cx-7,cy-h*.4,3.4,3.4,(255,255,255,235)) if state!='half' else None
    [line(curve([(128+s*62,170+i*9),(128+s*96,166+i*13),(128+s*124,168+i*17)],8),2.6,(250,246,236,255)) for s in(-1,1) for i in(0,1)]
    im=im.resize((N,N),Image.LANCZOS); a=im.getchannel('A'); g=a.filter(ImageFilter.MaxFilter(7)).filter(ImageFilter.GaussianBlur(.8)); rim=dict(sleep=(120,214,96),half=(255,186,60),open=(236,52,32),sees=(255,24,10))[state]; o=Image.new('RGBA',(N,N),(*rim,0)); o.putalpha(g); o.alpha_composite(im); return o
for n,s in(('MomoSleep','sleep'),('MomoHalf','half'),('MomoOpen','open'),('MomoSees','sees')): cat(s).save(f'out/T_{n}.png')
y,x=np.mgrid[0:256,0:256]; u,v=np.abs(x/127.5-1),np.abs(y/127.5-1); r=(u**5+v**5)**(1/5); a=np.clip((r-.62)/.38,0,1)**1.7; Image.fromarray(np.dstack([np.full((256,256,3),255.),a*255]).astype('u1'),'RGBA').save('out/T_Edge.png')
