src=open('snd10.py').read(); i=src.index("d=4.25; t="); exec(src[:i])
import numpy as np
# little music box, a bit out of tune: the game plays it faster and faster (own tune, in a loop)
r12=np.random.default_rng(5); beat=.2; tune=[72,0,76,79,0,77,74,0,71,74,0,77,76,0,72,0,69,0,72,76,0,74,71,0,67,71,74,71,72,0,0,0]
n=int(len(tune)*beat*SR); x=np.zeros(n+SR)
def ting(f,d): t=np.arange(int(d*SR))/SR; return np.exp(-t*5.5)*(np.sin(2*np.pi*f*t)+.35*np.sin(2*np.pi*f*3.01*t)*np.exp(-t*8)+.18*np.sin(2*np.pi*f*5.4*t)*np.exp(-t*18))
for k,m in enumerate(tune):
    a=int(k*beat*SR)
    if m: s=ting(440*2**((m+12-69+r12.normal(0,.13))/12),.95); x[a:a+len(s)]+=s
    if k%4==0: s=ting(440*2**((dict(enumerate((48,48,43,43,45,45,43,48)))[k//4]+12-69)/12),.95)*.5; x[a:a+len(s)]+=s
    c=r12.normal(size=int(.012*SR))*np.exp(-np.arange(int(.012*SR))/90)*.25; x[a:a+len(c)]+=c           # teeth of the crank
x[:SR]+=x[n:n+SR]; save('S_MusicBox',x[:n],.5)
# lid, spring, then the punch
t=np.arange(int(1.3*SR))/SR; f=150+520*np.exp(-t*3.2)+90*np.sin(2*np.pi*17*t)*np.exp(-t*2.6); b=np.sin(2*np.pi*np.cumsum(f)/SR)*np.exp(-t*3.4)+.4*np.sin(4*np.pi*np.cumsum(f)/SR)*np.exp(-t*4.5)
p=np.sin(2*np.pi*np.cumsum(55+130*np.exp(-t*38))/SR)*np.exp(-t*13)*1.5; q=r12.normal(size=len(t))*np.exp(-t*70)*.9; y=.75*b; y+=p; y+=q; save('S_BoxPop',np.tanh(y*1.1),.85)
