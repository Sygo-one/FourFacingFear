src=open('snd10.py').read(); i=src.index("d=4.25; t="); exec(src[:i])
import numpy as np
from scipy.signal import lfilter
r=np.random.default_rng(31)
def res(s,f,q): w=2*np.pi*f/SR; p=np.exp(-w/(2*q)); return lfilter([1-p],[1,-2*p*np.cos(w),p*p],s)
def note(m,d,a=1): t=np.arange(int(d*SR))/SR; f=440*2**((m-69+r.normal(0,.18))/12); return a*np.minimum(1,t/.004)*sum(np.sin(2*np.pi*f*k*(1+.0007*k*k)*t+r.uniform(0,6))*np.exp(-t*(2.1+k*.9))/k**1.1 for k in(1,2,3,4,5,7))
def wood(a,F,dec): n=int(.35*SR); e=r.normal(size=n)*np.exp(-np.arange(n)/SR/dec); y=sum(g*res(e,f,6) for f,g in F); return a*y/abs(y).max()
def put(x,at,y): k=int(at*SR); y=y[:max(0,len(x)-k)]; x[k:k+len(y)]+=y
# heavy piano on small wheels: rumble, squeaks, strings that shake
d=4.25; n=int(d*SR); t=np.arange(n)/SR; x=np.zeros(n); pu=np.zeros(n); k=0
while k<n: pu[k]=r.uniform(.4,1); k+=int(SR/r.uniform(26,40))
rum=res(pu,95,5)+.8*res(pu,170,7)+.4*res(pu,420,8); x+=.9*rum/abs(rum).max()
ph=np.cumsum(np.interp(t,np.linspace(0,d,14),r.uniform(480,900,14)))/SR; sq=np.sign(np.sin(2*np.pi*ph))*np.clip(np.interp(t,np.linspace(0,d,26),r.uniform(-.9,1,26)),0,1); sq=res(sq,1500,3)+res(sq,2600,5)*.6; x+=.35*sq/abs(sq).max()
for a in r.uniform(0,3.9,9): put(x,a,note(r.choice([40,41,47,52,53,59,64,65,71]),1.2,.16))
for a in r.uniform(0,3.9,12): put(x,a,wood(.35,((310,1),(820,.6)),.02))
save('S_PianoRoll',loop(x,.25),.6)
# the ceiling gives up
x=np.zeros(int(1.7*SR))
for i,a in enumerate((0,.32,.58,.78,.94,1.06,1.14,1.2,1.25)): put(x,a,wood(.35+.07*i,((r.uniform(180,320),1),(r.uniform(700,1400),.8),(r.uniform(2200,3600),.5)),.03)); 
t=np.arange(len(x))/SR; g=np.zeros(len(x)); q=np.where(np.diff(np.floor(np.cumsum(np.interp(t,[0,1.3,1.7],[16,120,30]))/SR))>0)[0]; g[q]=r.uniform(.3,1,len(q)); y=res(g,240,9)+res(g,610,14)+.5*res(g,1300,14); x+=.6*y/abs(y).max()*np.interp(t,[0,.2,1.25,1.5],[.2,.6,1,0]); save('S_CeilingCrack',room(x,.4,.2),.9)
# the piano lands: all the notes at once, then what is left falls and rolls
d=4.6; x=np.zeros(int(d*SR)); t=np.arange(len(x))/SR; x+=1.5*np.sin(2*np.pi*np.cumsum(34+85*np.exp(-t*16))/SR)*np.exp(-t*5)
put(x,0,1.3*nz(bp(r.normal(size=int(.5*SR)),900,1500))*np.exp(-np.arange(int(.5*SR))/SR*11)); put(x,0,wood(1.2,((140,1),(330,.9),(900,.5)),.06))
for m in(24,28,31,35,36,41,42,47,48,54,59,60,61,66,71,73,78,84,85,91): put(x,r.uniform(0,.05),note(m,4.4,.30))
for a,m in((.55,72),(.72,67),(.86,61),(1.35,84),(1.9,37),(2.5,90),(2.62,89)): put(x,a,note(m,1.8,.34))
for a in(.18,.31,.42,.66,.83,1.1,1.5,1.72,2.05): put(x,a,wood(r.uniform(.25,.6),((r.uniform(260,520),1),(r.uniform(900,1800),.7)),.03))
save('S_PianoCrash',room(np.tanh(x*.9),.7,.22),.98)
# little birds and stars around a head
d=3.25; x=np.zeros(int(d*SR))
for a in np.arange(0,3,.375): 
    for j in range(3): dd=.075; tt=np.arange(int(dd*SR))/SR; f0=r.uniform(2700,3500); put(x,a+j*.095,.5*np.sin(2*np.pi*np.cumsum(f0+900*np.sin(np.pi*tt/dd))/SR)*np.sin(np.pi*tt/dd))
for a,m in zip(np.arange(0,3,.25),(88,91,95,91,88,91,96,91,88,91,95,93)): tt=np.arange(int(.6*SR))/SR; put(x,a,.22*np.sin(2*np.pi*440*2**((m-69)/12)*tt)*np.exp(-tt*9))
save('S_StunBirds',loop(x,.25),.35)
# someone falls from very high and lands on their feet, almost
save('S_Thud',room(mk(.7,[(0,np.sin(P2*np.cumsum(rp(.4,[0,.4],[120,42]))/SR)*np.exp(-T(.4)*10)),(0,click(500,.12,8)*.7)]),.3,.15),.8)
