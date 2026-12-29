exec(open('snd3.py').read().split("save('S_BoarStrain1'")[0])
rng=np.random.default_rng(77)
def env(d,a,r): t=T(d); return np.minimum(1,t/a)*np.minimum(1,(d-t)/r)
def low(d,f,s): t=T(d); return np.sin(2*np.pi*np.cumsum(f*(1+.02*np.interp(t,np.linspace(0,d,24),np.random.default_rng(s).standard_normal(24))))/SR)
# walkie-talkie
save('S_RadioOn',mixat(.16,[(0,nz(N(.05,700,3600,70))),(.035,nz(np.sin(2*np.pi*1450*T(.07))*env(.07,.004,.01))*.35)]),.4)
save('S_RadioOff',mixat(.3,[(0,nz(fl(rng.standard_normal(int(.2*SR)),600,3400,2)*env(.2,.005,.08))),(.19,nz(N(.05,500,3000,80))*.8)]),.35)
n=int(4*SR); f=np.fft.rfftfreq(n,1/SR); w=np.fft.irfft(np.fft.rfft(rng.standard_normal(n))*((f>450)&(f<3300)),n); w/=w.std(); k=np.interp(np.arange(n)/n*32,np.arange(33),np.r_[(q:=rng.uniform(.15,1,32)**1.6),q[0]]); st=w*k*.5; [st.__setitem__(slice(i,i+300),st[i:i+300]+3*w[i:i+300]*np.exp(-np.arange(300)/50)) for i in rng.integers(0,n-400,46)]; tt=np.arange(n)/SR; st+=.35*np.sin(2*np.pi*620*tt+6*np.sin(2*np.pi*.5*tt))*k**2; save('S_RadioStatic',np.tanh(st*.8),.5)
# creature
drag=fl(rng.standard_normal(int(.5*SR)),180,1500,2)*np.sin(np.pi*T(.5)/.5)**1.5*(1+.7*np.sin(2*np.pi*13*T(.5)))
save('S_CreatureStep',room(mixat(.95,[(0,nz(ring([58,93,140],[16,22,30],.35))*1.2),(0,nz(N(.18,80,700,24))*.7),(.03,nz(N(.12,900,2600,40))*.18),(.25,nz(drag)*.38)]),.5,.22),.9)
def throat(d,f0,f1,s,br):
    r=np.random.default_rng(s); t=T(d); f=np.interp(t,[0,d*.4,d],[f0,f1,f0*.8])*(1+.12*np.interp(t,np.linspace(0,d,int(d*22)+2),r.standard_normal(int(d*22)+2))); ph=np.cumsum(f)/SR; p=ph%1; pulses=(np.exp(-p*14)-.07)*np.interp(ph,np.arange(int(ph[-1])+2),r.uniform(.1,1,int(ph[-1])+2)); x=pulses*1.6+r.standard_normal(len(t))*br*(.3+.7*np.exp(-p*5)); return nz(bp(x,340,160)+bp(x,790,240)*.8+bp(x,1750,500)*.5+bp(x,3100,900)*.25)*env(d,.25,.5)
save('S_CreatureGrowl',room(throat(2.6,24,31,5,.35)+.35*nz(low(2.6,38,6))*env(2.6,.4,.7),.8,.3),.8)
def scream(d,a,b,s):
    r=np.random.default_rng(s); t=T(d); f=np.interp(t,[0,.12,d*.5,d],[a*.6,b,b*.93,a*.5])*(1+.04*np.sin(2*np.pi*37*t)+.05*np.interp(t,np.linspace(0,d,int(d*30)),r.standard_normal(int(d*30)))); p=np.cumsum(f)/SR; y=sum(np.sin(2*np.pi*k*p*(1+.004*k))*g for k,g in((1,.7),(2,1),(3,.8),(4,.6),(5,.45),(7,.3))); y=np.tanh(2.4*y+r.standard_normal(len(t))*1.1); return nz(bp(y,1250,700)+bp(y,2700,900)*.9+bp(y,3900,1200)*.4+bp(y,520,300)*.5)*env(d,.03,.45)
save('S_CreatureChase',room(scream(1.7,420,690,8)+.75*scream(1.7,233,371,9)+.6*throat(1.7,52,70,10,.5),1.1,.35),.98)
# machinery
save('S_Lever',room(mixat(1.5,[(0,nz(N(.1,300,2600,45))*.6),(.05,nz(fl(rng.standard_normal(int(.3*SR)),500,2600,2)*env(.3,.05,.05)*(1+np.sin(2*np.pi*34*T(.3))))*.3),(.34,nz(ring([96,171,388,930],[9,12,16,24],.9))*1.2),(.34,nz(N(.2,100,2500,25))*.8),(.6,nz(np.tanh(3*np.sin(2*np.pi*50*T(.85)))+.4*np.sin(2*np.pi*150*T(.85)))*env(.85,.05,.7)*.3)]),.7,.25),.9)
save('S_Gate',room(mixat(1.4,[(.045*i,nz(ring([820+90*(i%3),1730,2950],[30,40,55],.12,i))*(.25+.03*i)) for i in range(9)]+[(.42,nz(ring([112,263,611,1290,2240],[6,8,10,14,20],.95))*1.3),(.42,nz(N(.25,80,1800,20)))]),.8,.28),.9)
save('S_Blip',nz(np.sin(2*np.pi*640*T(.12))*env(.12,.004,.1)),.2)
