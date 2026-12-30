src=open('snd9.py').read(); i=src.index("tease=mk"); exec(src[:i])
def loop(x,f=.25):
    n=int(f*SR); w=np.sin(np.linspace(0,np.pi/2,n)); y=x[:-n].copy(); y[:n]=y[:n]*w+x[-n:]*w[::-1]; return y       # end melts into the beginning
def click(f,d,s): return nz(bp(np.random.default_rng(s).standard_normal(int(d*SR)),f,f*.5))*np.exp(-T(d)*(5/d))
d=4.25; t=np.linspace(0,d,60); rpm=58+7*np.sin(t*2*np.pi/4)+np.where((t>2.1)&(t<2.8),55*np.sin((t-2.1)/.7*np.pi),0); save('S_SawLoop',loop(engine(np.interp(T(d),t,rpm),.25,71)),.7)
x=engine(rp(1.7,[0,.25,.4,.55,.75,.95,1.15,1.7],[62,40,75,30,52,20,34,15]),.2,72)*rp(1.7,[0,.2,.3,.36,.5,.56,.62,.8,.86,.95,1.1,1.16,1.24,1.5,1.7],[1,1,.15,1,1,.1,1,1,.05,1,.9,.0,.8,.45,.35]); save('S_SawCough',room(x),.8)
x=mk(.95,[(0,engine(rp(.22,[0,.22],[30,9]),.1,73)*env(.22,.004,.08)),(.24,click(900,.08,1)*.9),(.27,np.sin(P2*70*T(.4))*np.exp(-T(.4)*9)*.8),(.5,click(2600,.05,2)*.35)]); save('S_SawStop',room(x),.8)
x=mk(1.35,[(0,cord(.3,81)*.7),(.32,engine(rp(1.0,[0,.12,.35,.6,1.0],[30,170,195,110,64]),.9,82)*env(1.0,.01,.3))]); save('S_SawStart',room(x),.8)
save('S_MomoMrrp',room(mk(1.1,[(0,yowl([240,260,300,420,560,520],.55,91,2.2)*(1+.6*np.sin(P2*28*T(.55))*rp(.55,[0,.3,.55],[1,.8,0]))*env(.55,.02,.08)),(.5,yowl([300,340,300,220],.5,92,2.6)*.7*env(.5,.05,.2))])),.85)
save('S_GiantStep',room(mk(1.0,[(0,np.sin(P2*np.cumsum(rp(.7,[0,.7],[62,26]))/SR)*np.exp(-T(.7)*6)),(0,click(260,.25,3)*.6),(.05,bp(np.random.default_rng(4).standard_normal(int(.6*SR)),900,900)*np.exp(-T(.6)*7)*.18)])),.95)
r_=np.random.default_rng(6); n=int(3.25*SR); x=bp(r_.standard_normal(n),5600,5200)*(.55+.25*np.interp(np.arange(n),np.linspace(0,n,90),r_.random(90))); 
for a in r_.uniform(0,3.1,60): c=click(r_.uniform(2500,7000),.012,int(a*1e5))*r_.uniform(.3,1.1); k=int(a*SR); x[k:k+len(c)]+=c
save('S_Sizzle',loop(x),.5)
x=mk(2.2,[(k*.043,click(3100 if k%2 else 2300,.018,k)*(.9 if k%4 else 1.2)) for k in range(50)]); x+=.22*bp(np.sign(np.sin(P2*np.cumsum(rp(2.2,[0,1.1,2.2],[310,335,310]))/SR)),900,900); save('S_ToyRun',loop(x,.12),.55)
x=mk(1.3,[(k*.041,(tone(2150 if k%2 else 2480,.10,(1,.6,.5,.4),.001,.09)+.4*tone(5230,.10,(1,.3),.001,.09))*.6) for k in range(30)]); save('S_AlarmRing',loop(x,.12),.75)
d=3.25; n=int(d*SR); w=r_.standard_normal(n); x=bp(w,420,380)+.7*bp(w,1700,1500)+.5*nz(sum(np.sin(P2*f*T(d)+k)/(k+1) for k,f in enumerate((118,236,354,590)))); x*=1+.12*np.sin(P2*4/3*T(d)); save('S_Vacuum',loop(x),.65)
x=bp(r_.standard_normal(int(.8*SR)),900,900)*rp(.8,[0,.5,.62,.8],[.2,1,1,0])*(1+.5*np.sin(P2*22*T(.8))); save('S_Slurp',room(mk(1.0,[(0,nz(x)),(.6,tone(np.linspace(620,150,10),.14,(1,.3),.005,.06))])),.85)
save('S_Throw',nz(bp(r_.standard_normal(int(.28*SR)),1300,1200))*np.interp(T(.28),[0,.1,.28],[0,1,0]),.4)
