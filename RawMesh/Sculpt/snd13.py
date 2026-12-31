src=open('snd10.py').read(); i=src.index("d=4.25; t="); exec(src[:i])
import numpy as np
from scipy.signal import lfilter
# heavy old door: the handle, a long groan that slows down, then the wood that stops against the wall
r=np.random.default_rng(21); d=2.3; n=int(d*SR); t=np.arange(n)/SR; x=np.zeros(n)
def res(s,f,q): w=2*np.pi*f/SR; p=np.exp(-w/(2*q)); return lfilter([1-p],[1,-2*p*np.cos(w),p*p],s)
def hit(at,a,F,q,dec,seed): 
    k=np.random.default_rng(seed); m=int(.25*SR); e=k.normal(size=m)*np.exp(-np.arange(m)/SR/dec); y=sum(g*res(e,f,q) for f,g in F); y/=abs(y).max(); j=int(at*SR); m=min(m,n-j); x[j:j+m]+=a*y[:m]
hit(.02,.50,((900,1),(2100,.8),(3400,.5)),7,.012,1); hit(.10,.62,((420,1),(1250,.7),(2700,.4)),6,.018,2)          # handle, latch
env=np.interp(t,[0,.16,.30,.75,1.15,1.62,1.9,d],[0,0,.75,.45,1,.55,0,0]); rate=np.interp(t,[0,.16,.45,.8,1.2,1.62,d],[60,95,58,74,46,27,20])*(1+.10*np.interp(t,np.linspace(0,d,60),r.normal(size=60)))
ph=np.cumsum(rate)/SR; pu=np.zeros(n); k=np.where(np.diff(np.floor(ph))>0)[0]; pu[k]=r.uniform(.35,1,len(k)); jit=np.interp(t,np.linspace(0,d,24),r.normal(size=24))
g=np.zeros(n)
for f,a,q in((215,1.0,9),(388,1.2,16),(655,.9,18),(1010,.6,20),(1530,.32,20),(2350,.14,18)): g+=a*res(pu,f*1.0,q)
g=g/abs(g).max(); g=np.tanh(g*2.2)*env*(1+.25*jit); rub=res(r.normal(size=n),520,1.2); rub/=abs(rub).max(); x+=.62*g+.16*rub*env
b=int(1.78*SR); m=n-b; tt=np.arange(m)/SR; x[b:]+=.75*np.sin(2*np.pi*(62*tt+18*(1-np.exp(-tt*30))/30))*np.exp(-tt*11); hit(1.78,.38,((170,1),(410,.6),(860,.25)),4,.03,3); hit(1.93,.10,((200,1),(500,.4)),4,.02,4)
try: y=room(x,.45,.16)
except Exception as e: print(e); y=x
save('S_DoorOpen',y,.8)
