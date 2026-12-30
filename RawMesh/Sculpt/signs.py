from PIL import Image,ImageDraw,ImageFont,ImageFilter; import numpy as np
W,H,S=512,170,2; F=lambda z:ImageFont.truetype('/usr/share/fonts/truetype/dejavu/DejaVuSerif-Bold.ttf',z*S)
CR,GO,DK=(244,226,180),(232,172,58),(38,20,12)
def icon(d,k,x,y):
    e=lambda a,b,c,f,**q:d.ellipse(((x+a-c)*S,(y+b-c)*S,(x+a+c)*S,(y+b+c)*S),fill=f,**q); r=lambda a,b,c,g,f:d.rounded_rectangle(((x+a)*S,(y+b)*S,(x+c)*S,(y+g)*S),4*S,fill=f); p=lambda q,f:d.polygon([((x+a)*S,(y+b)*S) for a,b in q],fill=f); l=lambda q,f,w:d.line([((x+a)*S,(y+b)*S) for a,b in q],fill=f,width=w*S,joint='curve')
    if k=='arm': l([(-34,34),(-6,-14)],CR,17); l([(34,34),(6,-14)],(206,140,110),17); e(0,-18,17,CR); [l([(a,-28),(a+3,-12)],DK,2) for a in(-8,-2,4)]; r(-44,32,44,40,GO)
    elif k=='beer': d.arc(((x+10)*S,(y-16)*S,(x+42)*S,(y+22)*S),-90,90,fill=CR,width=7*S); r(-28,-22,20,36,GO); [r(a,-14,a+6,30,(190,120,30)) for a in(-20,-7,6)]; [e(a,b,c,CR) for a,b,c in((-24,-24,11),(-8,-30,13),(8,-26,12),(19,-20,8))]
    elif k=='card': p([(-36,-20),(-4,-32),(16,22),(-16,34)],CR); p([(0,-34),(34,-26),(20,32),(-14,24)],(255,244,210)); e(6,-4,8,(180,20,24)); e(18,-1,8,(180,20,24)); p([(-1,0),(25,6),(8,22)],(180,20,24))
    elif k=='wheel':
        e(0,0,40,GO)
        for i in range(12): d.pieslice(((x-35)*S,(y-35)*S,(x+35)*S,(y+35)*S),i*30,i*30+30,fill=(170,24,24) if i%2 else (24,20,20))
        e(0,0,16,GO); e(0,0,6,DK); e(22,-16,5,(255,255,250))
    elif k=='plate': e(0,4,36,CR); e(0,4,25,(214,196,150)); e(0,4,22,CR); [e(a,b,c,(170,215,235)) for a,b,c in((-28,-26,9),(-12,-34,6),(27,-24,7))]
    elif k=='tv': l([(-18,-42),(0,-22),(18,-42)],CR,4); r(-42,-24,42,36,CR); r(-34,-16,20,28,(110,190,215)); e(31,-6,5,DK); e(31,10,5,(190,30,30)); p([(-16,-6),(-16,18),(6,6)],DK)
    elif k=='door': r(-26,-40,26,40,CR); r(-19,-33,19,40,(90,200,90)); l([(-44,2),(4,2)],DK,8); p([(0,-14),(18,2),(0,18)],DK)
SG=[('ArmWrestling','arm','ARM WRESTLING','WIN x2'),('BeerDuel','beer','BEER DUEL','WIN x2'),('Blackjack','card','BLACKJACK','WIN x2'),('Roulette','wheel','ROULETTE','WIN x2'),('Dishes','plate','DISHES','+10 COINS A PLATE'),('Television','tv','TELEVISION','DOUBLE OR NOTHING'),('WayOut','door','WAY OUT','200 COINS')]
def sign(k,t,u):
    g=np.random.default_rng(len(t)).normal(0,1,(H*S,W*S)); g=np.array(Image.fromarray((np.clip(g*40+128,0,255)).astype('u1')).filter(ImageFilter.BoxBlur(1)).resize((W*S*6,H*S)).crop((0,0,W*S,H*S)),float)/128
    b=(78,22,18) if k!='door' else (20,62,28); a=np.clip(np.array(b)[None,None]*(.55+.45*g[...,None]),0,255).astype('u1'); i=Image.fromarray(a); d=ImageDraw.Draw(i)
    d.rounded_rectangle((7*S,7*S,(W-7)*S,(H-7)*S),16*S,None,GO,5*S); d.rounded_rectangle((16*S,16*S,(W-16)*S,(H-16)*S),10*S,None,(150,100,36),2*S); icon(d,k,80,H//2)
    z=58
    while d.textlength(t,font=F(z))>342*S: z-=1
    for q,f,yy in((t,z,66),(u,31,122)):
        while d.textlength(q,font=F(f))>342*S: f-=1
        d.text((318*S+3*S,yy*S+3*S),q,font=F(f),fill=(14,8,6),anchor='mm'); d.text((318*S,yy*S),q,font=F(f),fill=CR if yy<100 else GO,anchor='mm')
    return i.resize((W,H),Image.LANCZOS)
if __name__=='__main__':
    at=Image.new('RGB',(1024,1024),(60,20,16))
    for n,(_,k,t,u) in enumerate(SG): at.paste(sign(k,t,u),(n%2*512,n//2*170))
    at.putalpha(255); at.save('out/T_DenSigns.png'); at.convert('RGB').crop((0,0,1024,680)).save('/tmp/a/signs.png')
