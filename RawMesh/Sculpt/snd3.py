exec(open('snd2.py').read().split("save('S_ArmSlam'")[0]); J=np.concatenate; z=lambda d: np.zeros(int(d*SR))
save('S_BoarStrain1',room(grunt(.75,46,54,.55,101)),.7); save('S_BoarStrain2',room(J([grunt(.4,58,50,.7,102),grunt(.45,48,60,.8,103)])),.7); save('S_BoarStrain3',room(grunt(1.0,42,50,.9,104)),.7)
save('S_BoarSnort',room(J([grunt(.12,84,70,2.2,105),z(.05),grunt(.22,78,52,2.4,106)])),.8)
save('S_BoarPush',room(J([grunt(.55,88,120,1.0,107),grunt(.35,118,64,1.1,108)]),.4,.2),.9)
def squeal(d,a,b,s):
    r=np.random.default_rng(s); t=T(d); f=a+(b-a)*np.sin(np.pi*t/d)**.8; f=f*(1+.03*np.sin(2*np.pi*31*t)+.02*np.interp(t,np.linspace(0,d,40),r.standard_normal(40))); p=np.cumsum(f)/SR; y=sum(np.sin(2*np.pi*k*p)*g for k,g in((1,1),(2,.8),(3,.55),(4,.35),(5,.2))); y=np.tanh(1.8*y)+r.standard_normal(len(t))*.35; y=bp(y,1500,1100)+bp(y,2900,900)*.6; return y/abs(y).max()*np.minimum(1,t/.03)*np.minimum(1,(d-t)/.09)
save('S_BoarSqueal',room(J([squeal(.32,480,900,1),z(.04),squeal(.5,520,1050,2)*.9])),.55)
save('S_Chip',room(mixat(.4,[(0,nz(ring([2650,4100,6300],[60,75,95],.15))),(.045,nz(ring([2900,4500,6900],[60,75,95],.15))*.6),(.08,nz(ring([2500,3900],[70,90],.12))*.3)]),.2,.12),.55)
