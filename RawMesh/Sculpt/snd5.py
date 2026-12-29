exec(open('snd4.py').read().split("# walkie-talkie")[0])
P2=2*np.pi
def tone(f,d,h=(1,.5,.3,.2),a=.01,r=.05,vib=0,vr=6): t=T(d); f=np.broadcast_to(np.asarray(f,float),t.shape) if np.ndim(f)==0 else np.interp(t,np.linspace(0,d,len(f)),f); p=np.cumsum(f*(1+vib*np.sin(P2*vr*t)))/SR; return sum(g*np.sin(P2*(k+1)*p) for k,g in enumerate(h))*env(d,a,r)
def whistle(a,b,d,v=.02): x=tone(np.linspace(a,b,20),d,(1,.12,.05),.02,.06,v,9); return x+.05*fl(rng.standard_normal(len(x)),1500,6000,2)*env(d,.02,.06)
def kazoo(m,d,v=1): f=mid(m); t=T(d); p=np.cumsum(f*(1+.012*np.sin(P2*6*t)))/SR; x=np.tanh(3*(2*(p%1)-1)+.8*np.sin(P2*p*2)); return (bp(x,900,700)+bp(x,2300,900)*.8+bp(x,300,300)*.3)*env(d,.015,.04)*v
mid=lambda m: 440*2**((m-69)/12)
def voice(f,d,fm,br=.1,a=.03,r=.08,s=1):
    t=T(d); f=np.interp(t,np.linspace(0,d,len(f)),f)*(1+.02*np.sin(P2*5.5*t)); p=np.cumsum(f)/SR; q=p%1; x=np.exp(-q*8)-.12+np.random.default_rng(s).standard_normal(len(t))*br*np.exp(-q*3); y=0
    for i in range(len(fm)): y=y+bp(x,fm[i],80+fm[i]*.08)*(1,.7,.35)[i]
    return nz(y)*env(d,a,r)
def raspberry(d,f0,f1,s): r=np.random.default_rng(s); t=T(d); f=np.interp(t,[0,d],[f0,f1])*(1+.25*np.interp(t,np.linspace(0,d,int(d*30)+2),r.standard_normal(int(d*30)+2))); q=(np.cumsum(f)/SR)%1; x=np.exp(-q*10)-.1+r.standard_normal(len(t))*.25*np.exp(-q*5); return nz(bp(x,260,220)+bp(x,700,400)*.8+bp(x,1500,900)*.4)*env(d,.02,.09)
q8=.17
save('S_Cuckoo',room(mixat(2.0,[(.0+.62*i,x) for i in range(3) for x in[tone(mid(79),.2,(1,.25,.1),.01,.08)]]+[(.24+.62*i,tone(mid(75),.28,(1,.25,.1),.01,.12)) for i in range(3)]+[(0,nz(N(.05,800,4000,90))*.5)])),.75)
def pn(m,d=1.6,v=1): f=mid(m)*(1+.006*np.sin(m*7)); t=T(d); return sum(g*np.sin(P2*f*k*(1+.0005*k*k)*t)*np.exp(-t*(1.8+k*.9)) for k,g in((1,1),(2,.6),(3,.4),(4,.25),(5,.18),(7,.1)))*np.minimum(1,t/.003)*v
save('S_BadPiano',room(mixat(2.6,[(0,pn(60)),(.02,pn(61)),(.03,pn(66)),(.42,pn(55)),(.44,pn(56)),(.8,pn(72,1.2)),(.95,pn(71,1.2)),(1.12,pn(73,1.2)),(1.45,sum(pn(m,1.1,.7) for m in(48,49,54,59,60)))]),.6,.2),.9)
save('S_Duck',room(mixat(.7,[(0,tone([500,1150,1000,700],.16,(1,.7,.6,.4,.3),.01,.04)),(.24,tone([480,1050,900,600],.22,(1,.7,.6,.4,.3),.01,.06))])),.6)
save('S_SlideUp',room(whistle(420,1900,.75)),.5); save('S_SlideDown',room(whistle(1900,330,.8)),.55)
save('S_BabyCry',room(np.concatenate([voice([380,560,520,430],.55,(850,1700,3000),.08,.05,.12,3),z(.09),voice([400,600,560,380],.8,(850,1700,3000),.12,.05,.2,4),z(.12),voice([190,120,80],.45,(420,900,2400),.9,.02,.1,5)])),.75)
save('S_Burp',room(np.concatenate([voice([95,120,88,70],.75,(430,860,2300),.7,.03,.1,6),voice([75,60,48],.45,(330,760,2200),1.0,.02,.12,7)*.9])),.8)
def cl(f,d,s): return voice([f,f*1.5,f*.8],d,(900,1900,3100),.25,.01,.03,s)
save('S_Cluck',room(np.concatenate([x for i in range(4) for x in(cl(330,.09,i),z(.07))]+[voice([420,900,1050,620],.5,(1000,2000,3300),.2,.02,.12,9)])),.65)
save('S_Honk',room(mixat(.75,[(0,tone(233,.22,(1,.9,.8,.7,.5,.4,.3),.008,.03)),(.27,tone(196,.36,(1,.9,.8,.7,.5,.4,.3),.008,.06))])),.6)
save('S_Raspberry',room(raspberry(.95,92,48,12)),.75)
save('S_Boing',room((lambda t: np.sin(P2*np.cumsum(170+190*np.exp(-t*2)*np.abs(np.sin(P2*7*t*(1+.4*t))))/SR)*np.exp(-t*3.4)+.5*np.sin(P2*np.cumsum(340+420*np.exp(-t*2)*np.abs(np.sin(P2*7*t*(1+.4*t))))/SR)*np.exp(-t*4.5))(T(1.1))),.7)
save('S_Splat',room(mixat(.6,[(0,nz(N(.2,60,900,22))),(.01,nz(N(.25,700,3800,20))*.5),(.12,raspberry(.2,130,60,14)*.35)])),.85)
save('S_Squeak',nz(tone([900,1500,1250],.11,(1,.5,.35,.2),.01,.03)+.4*tone([1310,1900,1700],.11,(1,.3),.01,.03)),.45)
save('S_Tada',room(mixat(1.5,[(0,sum(kazoo(m,.16) for m in(67,71,74))),(.2,sum(kazoo(m,.95) for m in(67,72,76,79)))]),.5,.2),.6)
save('S_Hiccup',room(np.concatenate([voice([210,420,520],.13,(600,1300,2600),.15,.02,.01,15),z(.03),nz(N(.05,300,2500,80))*.3])),.6)
save('S_Giggle',room(np.concatenate([x for i in range(7) for x in(voice([720-25*i,820-30*i,640-25*i],.085,(750,2300,3300),.3,.01,.03,20+i),z(.045+.006*i))])),.45)
save('S_Steam',room(np.concatenate([tone([620,760,740],.18,(1,.8,.6,.4),.02,.03),z(.07),tone([620,780,760,560],.8,(1,.8,.6,.4),.02,.15,.01,14)+0.0])+.5*np.r_[nz(fl(rng.standard_normal(int(1.05*SR)),1800,7000,2))*env(1.05,.03,.3),np.zeros(max(0,int(.18*SR)+int(.07*SR)+int(.8*SR)-int(1.05*SR)))][:int(.18*SR)+int(.07*SR)+int(.8*SR)]),.65)
lt=[]
for i in range(26):
    s0=rng.uniform(0,.5); k=int(rng.integers(5,10)); f=rng.uniform(140,360); fm=(rng.uniform(600,850),rng.uniform(1100,1900),rng.uniform(2400,3000)); per_=rng.uniform(.16,.23)
    for j_ in range(k): lt.append((s0+j_*per_,voice([f*1.15*(1-.03*j_),f*.9*(1-.03*j_)],per_*.7,fm,.5,.02,.05,int(rng.integers(1e6)))*rng.uniform(.3,1)*(1-.07*j_)))
save('S_LaughTrack',room(mixat(2.9,lt),.6,.25),.6)
def tune(notes,b,oom,total):
    it=[]; t=0
    for m,d in notes:
        if m: it.append((t,kazoo(m,d*b*.9,.8)))
        t+=d*b
    for i,(lo,ch) in enumerate(oom): it.append((i*b*2,tone(mid(lo),b*.8,(1,.6,.45,.3),.01,.05)*.8)); it.append((i*b*2+b,sum(tone(mid(c),b*.4,(1,.4,.3),.005,.04) for c in ch)*.3))
    return mixat(total,it)
C=(48,(64,67,72)); G=(43,(62,65,71)); F_=(41,(60,65,69)); A7=(45,(61,67,69)); D7=(50,(60,66,69))
circus=[(76,.5),(75,.5),(74,.5),(73,.5),(74,1),(73,.5),(72,.5),(71,1),(67,1),(71,1),(74,1),(72,.5),(71,.5),(70,.5),(69,.5),(70,1),(69,.5),(68,.5),(67,1),(64,1),(72,2)]
save('S_Chairs',np.tanh(1.2*tune(circus,.36,[G,G,C,G,C,C,G,C],6.0))*np.minimum(1,(6.0-T(6.0))/.02),.4)
polka=[(67,.5),(72,.5),(72,.5),(76,.5),(76,.5),(79,1),(79,.5),(77,.5),(76,.5),(74,.5),(72,.5),(74,1),(67,1),(67,.5),(71,.5),(71,.5),(74,.5),(74,.5),(77,1),(77,.5),(76,.5),(74,.5),(72,.5),(71,.5),(72,1),(72,1)]*2
save('S_Party',room(tune(polka,.215,[C,C,C,G,G,G,G,C]*3,10.6)[:int(10.4*SR)]*np.minimum(1,(10.4-T(10.4))/.5),.3,.12),.6)
save('S_Pop',room(np.concatenate([nz(tone([300,1300],.05,(1,.3),.002,.01)),z(.02)])),.55)
