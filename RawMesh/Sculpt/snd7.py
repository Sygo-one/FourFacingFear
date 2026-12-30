src=open('snd5.py').read(); i=src.index("save('S_Cuckoo'"); exec(src[:i])
def noise(d,a,b,k): return nz(N(d,a,b,k))
save('S_Gulp',room(mixat(.4,[(0,voice([150,230,110],.13,(380,820,2100),.35,.01,.04,41)),(.1,tone([210,520,330],.12,(1,.3,.1),.008,.05)*.8),(.2,noise(.05,200,1400,60)*.35)])),.7)
save('S_Card',mixat(.3,[(0,noise(.12,1800,7000,22)*np.interp(np.linspace(0,1,len(noise(.12,1800,7000,22))),[0,.4,1],[.2,1,.4])*.7),(.11,noise(.04,300,3000,90))]),.55)
def drum(v): return (np.sin(P2*np.cumsum(170+60*np.exp(-T(.12)*40))/SR)*np.exp(-T(.12)*30)*.6+nz(N(.12,700,5000,45))*.8)*v
D=2.3; hits=[]; t=0
while t<D-.03: hits.append((t,drum(.25+.75*(t/D)**1.5))); t+=.055-.012*t/D
save('S_DrumRoll',room(mixat(D+.15,hits)),.75)
save('S_Clink',room(mixat(.6,[(0,tone(520,.3,(1,.8,.5,.6,.3),.002,.2)*np.exp(-T(.3)*14)),(.0,noise(.05,300,3000,70)),(.05,noise(.08,500,2500,40)*.4)])),.7)
