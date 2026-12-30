src=open('snd5.py').read(); i=src.index("save('S_Cuckoo'"); exec(src[:i])
import numpy as np
r9=np.random.default_rng(12)
def engine(rpm,load,s):
    """two stroke engine: one explosion per turn, never quite the same"""
    n=len(rpm); f=rpm*(1+.02*np.interp(np.arange(n),np.arange(0,n+400,400),np.random.default_rng(s).standard_normal(n//400+2))); p=np.cumsum(f)/SR; q=p%1; k=p.astype(int); a=np.random.default_rng(s+1).uniform(.65,1.15,k.max()+2)[k]
    x=(np.exp(-q*7)-.14)*a+np.random.default_rng(s+2).standard_normal(n)*.30*np.exp(-q*4)
    y=bp(x,150,120)*1.0+bp(x,420,260)*1.0+bp(x,980,600)*.9+bp(x,2300,1500)*.7+bp(x,4800,2600)*.45*load; saw=np.random.default_rng(s+3).standard_normal(n)*(.5+.5*np.sin(P2*p*3)); return np.tanh(2.4*nz(y))*.8+bp(saw,3600,2600)*.22*load
def yowl(f,d,s,op):
    """cat: the mouth opens (mi), stays open (aa), then closes (ou)"""
    t=T(d); n=len(t); f=np.interp(t,np.linspace(0,d,len(f)),f)*(1+.012*np.sin(P2*7*t)); p=np.cumsum(f)/SR; x=np.zeros(n); u=np.interp(t/d,[0,.18,.6,1],[0,1,.9,.1]); f1=np.interp(u,[0,1],[600,1500]); f2=np.interp(u,[0,1],[2900,2300])
    for h in range(1,14): fh=h*f; g=(np.exp(-((fh-f1)/420)**2)+.55*np.exp(-((fh-f2)/600)**2)+.10)/h**.35*(fh<11000); x+=g*np.sin(P2*h*p)
    x+=np.random.default_rng(s).standard_normal(n)*.12*u; return nz(np.tanh(op*nz(x)))
def mk(d,L): n=int(d*SR); o=np.zeros(n); [o.__iadd__(np.pad(x,(int(a*SR),0))[:n] if len(x)+int(a*SR)>=n else np.pad(x,(int(a*SR),n-len(x)-int(a*SR)))) for a,x in L]; return o
def rp(d,xs,ys): return np.interp(T(d),xs,ys)
# in the dark: a small meow, then the starter cord
meow=yowl([430,620,700,640,470],.62,3,1.2)*env(.62,.05,.16)
def cord(d,s): x=engine(rp(d,[0,d*.3,d],[20,62,14]),.2,s)*env(d,.02,.12); z=bp(np.random.default_rng(s+7).standard_normal(len(x)),rp(d,[0,d],[1,1]).mean()*2600,1800)*env(d,.01,.1)*.35; return x*.6+z
tease=mk(1.35,[(0,meow*.42),(.72,cord(.30,20)*.55),(1.04,cord(.30,30)*.62)]); save('S_MomoTease',room(tease),.62)
d=2.9; e=engine(rp(d,[0,.10,.22,.5,.62,1.3,1.42,2.2,2.9],[40,120,215,232,165,236,190,228,60]),1,40)*env(d,.004,.5)
y1=yowl([640,980,1120,1080,1150,980,700],1.35,8,3.4)*env(1.35,.03,.25); y2=yowl([320,490,560,540,575,490,350],1.35,9,3.0)*env(1.35,.03,.25)
hiss=bp(r9.standard_normal(int(.5*SR)),5200,3800)*env(.5,.01,.3); boom=np.sin(P2*np.cumsum(rp(.9,[0,.9],[95,34]))/SR)*env(.9,.002,.6)
save('S_MomoAttack',np.tanh(1.5*nz(mk(d,[(0,e*.75),(.02,y1*.85),(.02,y2*.55),(0,hiss*.4),(0,boom*.9)]))),.97)
