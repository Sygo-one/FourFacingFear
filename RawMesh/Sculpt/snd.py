import numpy as np,wave
SR=44100; R=np.random.default_rng(11)
def fl(x,f0,f1,o=4):
    n=len(x); f=np.maximum(np.fft.rfftfreq(2*n,1/SR),1); g=1/(1+(f/f1)**(2*o)) if f1 else 1; g=g*(1/(1+(f0/f)**(2*o)) if f0 else 1); return np.fft.irfft(np.fft.rfft(x,2*n)*g,2*n)[:n]
def bp(x,c,b): n=len(x); f=np.fft.rfftfreq(2*n,1/SR); return np.fft.irfft(np.fft.rfft(x,2*n)/(1+((f-c)/(b/2))**2),2*n)[:n]
def save(n,x,p=.8): x=x/abs(x).max()*p; w=wave.open(f'wav/{n}.wav','wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(SR); w.writeframes((x*32767).astype('<i2').tobytes()); w.close(); print(n,round(len(x)/SR,2),'rms',round(float(np.sqrt((x**2).mean())),3))
T=lambda d: np.arange(int(d*SR))/SR
def room(x,d=.35,m=.18): n=int(d*SR); ir=R.standard_normal(n)*np.exp(-np.arange(n)/SR*9/d*1.0); ir=fl(ir,200,3500,2); ir/=np.sqrt((ir**2).sum()); L=len(x)+n; return np.r_[x,np.zeros(n)]+m*np.fft.irfft(np.fft.rfft(x,L)*np.fft.rfft(ir,L),L)
def grunt(d,f0,f1,br=.5,seed=0):
    r=np.random.default_rng(seed); t=T(d); f=f0+(f1-f0)*t/d; f=f*(1+.10*np.interp(t,np.linspace(0,d,int(d*28)+2),r.standard_normal(int(d*28)+2))); ph=np.cumsum(f)/SR; p=ph%1; src=np.exp(-p*9)-.11; src*=np.interp(ph,np.arange(int(ph[-1])+2),r.uniform(.45,1,int(ph[-1])+2)); nz=r.standard_normal(len(t))*(.35+.65*np.exp(-p*4))*br
    x=src*1.4+nz*.5; y=bp(x,230,130)*1.2+bp(x,520,170)*1.1+bp(x,980,260)*.7+bp(x,2100,700)*.3; e=np.minimum(1,t/.03)*np.minimum(1,(d-t)/.10); return np.tanh(1.6*y*e/np.abs(y).max())
j=lambda *a: np.concatenate(a); z=lambda d: np.zeros(int(d*SR))
save('S_BoarGrunt',room(j(grunt(.34,62,48,.5,1),z(.09),grunt(.55,74,40,.7,2))))
save('S_BoarLaugh',room(j(*[q for i in range(6) for q in(grunt(.17+.02*(i%2),[96,92,86,80,72,60][i],[74,70,66,60,54,42][i],.45,20+i),z(.065+.012*i))],grunt(.7,58,34,.9,30))))
save('S_BoarRoar',room(j(grunt(1.6,70,118,.9,41)[:int(1.1*SR)],grunt(1.1,116,40,1.1,42)),.6,.25),.95)
def ring(fs,ds,d,s=0): t=T(d); r=np.random.default_rng(s); return sum(a*np.sin(2*np.pi*f*t+r.uniform(0,6))*np.exp(-t*k) for f,k,a in zip(fs,ds,[1,.7,.5,.35,.25]))
def mixat(L,items): x=np.zeros(int(L*SR)); [x.__setitem__(slice(int(a*SR),int(a*SR)+len(y)),x[int(a*SR):int(a*SR)+len(y)]+y[:len(x)-int(a*SR)]) for a,y in items]; return x
coin=lambda k,s=0: ring(np.array([3150,5230,7480,9900,12100])*k,[16,22,30,40,50],.35,s)
save('S_Coin',room(mixat(.6,[(0,coin(1)),(.055,coin(1.09,1)*.6),(.13,coin(.96,2)*.35)])),.6)
save('S_Win',room(mixat(1.5,[(.06*i+R.uniform(0,.03),coin(R.uniform(.88,1.15),i)*R.uniform(.4,1)) for i in range(17)]+[(.12*i,ring([f,2*f,3*f],[4,6,9],.6)*.9) for i,f in enumerate((523,659,784,1047))])),.7)
save('S_Lose',room(mixat(1.5,[(.27*i,(lambda t,f: (np.tanh(3*np.sin(2*np.pi*f*t*(1-.03*t)))*.5)*np.minimum(1,t/.02)*np.exp(-t*3.2))(T(.6),f)) for i,f in enumerate((196,185,175,165))])[:int(1.5*SR)]),.55)
t0=0;it=[];dt=.028
while t0<3.5: it.append((t0,ring([R.uniform(1500,2300),R.uniform(3000,4300)],[90,130],.06,len(it))*R.uniform(.5,1)*(1-.12*t0))); t0+=dt; dt*=1.028
roll=fl(R.standard_normal(int(4.2*SR)),250,1400,2); tt=T(4.2); roll*=np.clip(1-tt/3.6,0,1)**1.3*.25/roll.std()*.5
save('S_RouletteSpin',room(mixat(4.2,it)+roll),.7)
save('S_Key',room(mixat(1.1,[(R.uniform(0,.55)+.02*i,ring(np.array([4100,6350,8800])*R.uniform(.85,1.2),[14,19,26],.4,i)*R.uniform(.2,.8)) for i in range(9)])),.6)
sc=fl(R.standard_normal(int(.32*SR)),900,5200,2); q=T(.32); save('S_Scrub',room(sc*np.sin(np.pi*q/.32)*(1+.6*np.sin(2*np.pi*21*q))),.35)
save('S_Plate',room(mixat(.7,[(0,ring([1720,2890,4420,6100],[13,18,26,34],.5)),(.05,ring([1840,3010,4700],[20,26,34],.3)*.4)])),.55)
save('S_Unlock',room(mixat(.7,[(0,fl(R.standard_normal(1500),400,3000)*np.exp(-np.arange(1500)/250)),(.16,ring([310,690,1430,2600],[22,28,40,55],.4)*1.2),(.17,fl(R.standard_normal(2500),200,2200)*np.exp(-np.arange(2500)/500))])),.75)
# old tavern waltz, out of tune, heard from a broken gramophone
bpm=126; b=60/bpm; bars=32; L=bars*3*b; X=np.zeros(int((L+2)*SR)); mid=lambda m: 440*2**((m-69)/12)
def reed(m,d,v,s):
    t=T(d+.09); f=mid(m); y=0
    for det in(-9,0,8): g=f*2**(det/1200)*(1+.0015*np.sin(2*np.pi*5.1*t+s)); p=np.cumsum(np.broadcast_to(g,t.shape))/SR; y=y+sum(np.sin(2*np.pi*k*p+k)*a for k,a in((1,1),(2,.55),(3,.5),(4,.22),(5,.25),(7,.1)))
    return y*np.minimum(1,t/.035)*np.clip((d+.09-t)/.09,0,1)*v
def pl(m,d,v): t=T(d); f=mid(m); return (np.sin(2*np.pi*f*t)+.4*np.sin(4*np.pi*f*t)*np.exp(-t*6))*np.exp(-t*3.6)*np.minimum(1,t/.006)*v
def put(a,y): i=int(a*SR); y=y[:len(X)-i]; X[i:i+len(y)]+=y
ch=dict(Am=(45,57,60,64),Dm=(50,57,62,65),E=(40,56,59,64),F=(41,57,60,65),C=(48,55,60,64),G=(43,55,59,62),B=(47,57,62,65)); prog='Am Am Dm Am E E Am Am Am Am Dm Am B E Am Am F F C C G G C E Am Dm Am Am B E Am Am'.split()
mel=[(69,1),(71,.5),(72,1.5),(76,3),(77,1),(76,1),(74,1),(72,3),(71,1),(72,.5),(71,1.5),(68,3),(69,1),(72,1),(76,1),(69,3),(69,1),(71,.5),(72,1.5),(76,2),(81,1),(80,.5),(81,.5),(77,2),(76,3),(77,1),(74,1),(71,1),(68,2),(64,1),(69,3),(69,3),
 (72,1),(77,1),(81,1),(79,1.5),(77,1.5),(76,1),(79,1),(84,1),(83,1.5),(79,1.5),(74,1),(79,1),(83,1),(81,1.5),(79,1.5),(76,3),(80,2),(76,1),(81,2),(76,1),(77,1),(76,1),(74,1),(76,2),(72,1),(69,3),(77,1),(74,1),(71,1),(68,1),(71,1),(76,1),(69,3),(69,3)]
for i,c in enumerate(prog): n=ch[c]; a=i*3*b; put(a,pl(n[0]-(0 if n[0]<46 else 12),b*1.6,1.5)); [put(a+k*b+R.uniform(0,.012),sum(reed(m,b*.34,.13,m) for m in n[1:])) for k in(1,2)]
a=0
for i,(m,d) in enumerate(mel): put(a+R.uniform(-.008,.014)+.01,reed(m,d*b*.93,.42,i)); a+=d*b
print('melody beats',a/b,bars*3); n=int(L*SR); tail=X[n:]; X=X[:n]; X[:len(tail)]+=tail; t=np.arange(n)/SR; w=(1/ (L/round(L*.55))); ph=np.clip(t+.0016*np.sin(2*np.pi*w*t),0,L)*SR; X=np.interp(ph%n,np.arange(n+1),np.r_[X,X[:1]]); f=np.fft.rfftfreq(n,1/SR); X=np.fft.irfft(np.fft.rfft(X)/(1+(130/np.maximum(f,1))**4)/(1+(f/3400)**6),n); X/=abs(X).max(); nz=np.fft.irfft(np.fft.rfft(R.standard_normal(n))*np.exp(-((f-2200)/1700)**2),n); X=np.tanh(1.5*X)+nz/nz.std()*.007; [X.__setitem__(i,X[i]+R.uniform(-.25,.25)) for i in R.integers(0,n,60)]
save('S_DenMusic',X,.6)
