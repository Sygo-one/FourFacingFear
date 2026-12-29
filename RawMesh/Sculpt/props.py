import numpy as np, sys
from sdf import noise,ss,normals
from scipy import ndimage as ndi
from PIL import Image
# ---------- tileable textures ----------
N=1024
def per(sig,seed,ay=1): r=np.random.default_rng(seed); g=ndi.gaussian_filter(r.standard_normal((N,N)),(sig*ay,sig),mode='wrap'); return g/g.std()
def nrm(h,k): gx=(np.roll(h,-1,1)-np.roll(h,1,1))*k; gy=(np.roll(h,-1,0)-np.roll(h,1,0))*k; n=np.dstack([-gx,-gy,np.ones_like(h)]); n/=np.linalg.norm(n,axis=2,keepdims=True); return Image.fromarray(((n*.5+.5)*255).astype('u1'))
def out(name,c,ro,h,k):
    s=np.clip(c,0,1); s=np.where(s<.0031,12.92*s,1.055*s**(1/2.4)-.055); Image.fromarray((np.dstack([s,np.clip(ro,.05,1)])*255).astype('u1'),'RGBA').save(f'out/T_{name}_Color.png'); nrm(h,k).save(f'out/T_{name}_Normal.png')
def L(a,b,t): return np.array(a)*(1-t[...,None])+np.array(b)*t[...,None]
def textures():
    y,x=np.mgrid[0:N,0:N]; nb=8; w=N//nb; i=y//w; r=np.random.default_rng(1); sh=r.integers(0,N,nb); xs=(x+sh[i])%N
    g=per(1.2,2,.25)*0; base=ndi.gaussian_filter(np.random.default_rng(3).standard_normal((N,N)),(1.4,38),mode='wrap'); base/=base.std(); g=base+.5*per(9,4)+.35*np.sin(per(26,5)*5+base*.8)
    e=np.minimum(y%w,w-1-y%w); gap=ss(4.5,1.5,e)+ss(3.5,1,np.minimum(xs,N-xs)); gap=np.clip(gap,0,1); tone=r.uniform(.65,1.25,nb)[i]
    c=L([.085,.045,.022],[.20,.115,.06],ss(-1.6,1.8,g))*tone[...,None]; c*=(1-.55*ss(.3,1.8,per(30,6)))[...,None]; c=c*(1-gap[...,None]*.92)
    nail=np.minimum(np.hypot(xs-22,y%w-w*.28),np.hypot(xs-22,y%w-w*.72)); c[nail<5]=[.02,.018,.016]
    out('Planks',c,.62+.12*per(20,7)*.4,g*.35-gap*7-1.5*ss(7,3,nail),.5)
    b=per(40,11)+.8*per(16,12)+.5*per(6,13)+.3*per(2,14); st=per(11,15); stone=ss(1.35,1.6,st); c=L([.075,.047,.030],[.21,.135,.085],ss(-2,2.4,b)); c=c*(1-stone[...,None])+L([.10,.09,.08],[.19,.175,.155],ss(-1,1,per(5,16)))*stone[...,None]
    out('Earth',c,.9-.25*stone,b*2.2+stone*5,.35)
    f=per(.8,21); out('Felt',L([.012,.085,.035],[.02,.12,.05],ss(-2,2,f))*(1-.45*ss(.4,2,per(35,22)))[...,None],np.full((N,N),.95),f*.5,.6)
# ---------- mesh builder, in Unreal axes ----------
class M:
    def __init__(s): s.v=[];s.f=[];s.m=[];s.k=0
    def add(s,v,f,mat): s.v.append(np.asarray(v,float)); s.f+= [[a+s.k for a in q] for q in f]; s.m+=[mat]*len(f); s.k+=len(v)
    def box(s,c,d,mat,rot=0,ax=2):
        d=np.array(d)/2; v=np.array([[x,y,z] for x in(-1,1) for y in(-1,1) for z in(-1,1)])*d
        if rot: a=np.radians(rot); i,j=[(1,2),(2,0),(0,1)][ax]; w=v.copy(); w[:,i]=v[:,i]*np.cos(a)-v[:,j]*np.sin(a); w[:,j]=v[:,i]*np.sin(a)+v[:,j]*np.cos(a); v=w
        f=[[0,1,3,2],[4,6,7,5],[0,4,5,1],[2,3,7,6],[0,2,6,4],[1,5,7,3]]
        q=np.concatenate([v[a] for a in f]); s.add(q+np.array(c),[[i*4+j for j in range(4)] for i in range(6)],mat)
    def lathe(s,c,prof,mat,n=28,a0=0,a1=360,ax=2):
        """profile (r,z) from bottom to top, seen from outside"""
        full=a1-a0>=360; A=np.radians(np.linspace(a0,a1,n+1)); 
        for (r0,z0),(r1,z1) in zip(prof[:-1],prof[1:]):
            v=np.concatenate([np.c_[r0*np.cos(A),r0*np.sin(A),A*0+z0],np.c_[r1*np.cos(A),r1*np.sin(A),A*0+z1]])
            if ax==0: v=v[:,[2,0,1]]
            if ax==1: v=v[:,[1,2,0]]
            s.add(v+np.array(c),[[i,i+1,i+2+n,i+1+n] for i in range(n)],mat)
    def cyl(s,c,r,h,mat,n=24,r1=None,ax=2): r1=r if r1 is None else r1; s.lathe(c,[(0,-h/2),(r,-h/2),(r1,h/2),(0,h/2)],mat,n,ax=ax)
    def tube(s,P,r,mat,n=6):
        P=np.array(P,float); r=np.broadcast_to(r,len(P)); t=np.gradient(P,axis=0); t/=np.linalg.norm(t,axis=1,keepdims=True); u=np.cross(t,[.31,.2,.93]); u/=np.linalg.norm(u,axis=1,keepdims=True); w=np.cross(t,u); A=np.arange(n)*2*np.pi/n
        R=np.concatenate([p+(u[i]*np.cos(A)[:,None]+w[i]*np.sin(A)[:,None])*r[i] for i,p in enumerate(P)]); s.add(R,[[i*n+j,i*n+(j+1)%n,(i+1)*n+(j+1)%n,(i+1)*n+j] for i in range(len(P)-1) for j in range(n)],mat)
    def merge(s,o,off=(0,0,0),yaw=0):
        a=np.radians(yaw); Q=np.array([[np.cos(a),np.sin(a),0],[-np.sin(a),np.cos(a),0],[0,0,1]]); v=np.concatenate(o.v)@Q+np.array(off); s.v.append(v); s.f+=[[i+s.k for i in q] for q in o.f]; s.m+=o.m; s.k+=len(v)
def barrel(r=34,h=88):
    m=M(); z=np.linspace(0,h,9); R=r*(1+.16*np.sin(np.pi*z/h)); m.lathe((0,0,0),[(0,0)]+list(zip(R,z))+[(R[-1]-4,h),(R[-1]-4,h-5),(0,h-5)],'Wood',22)
    for q in(.12,.33,.67,.88): a=r*(1+.16*np.sin(np.pi*q)); m.lathe((0,0,0),[(a,q*h-3),(a+1.3,q*h-3),(a+1.3,q*h+3),(a,q*h+3)],'Iron',22)
    return m
def table(lx,ly,h,top='Wood',t=6):
    m=M(); m.box((0,0,h-t/2),(lx,ly,t),top); m.box((0,0,h-t-6),(lx-10,ly-10,12),'Wood')
    for x in(-1,1):
        for y in(-1,1): m.lathe((x*(lx/2-11),y*(ly/2-11),0),[(0,0),(6,0),(6,8),(3.5,14),(6.5,h*.45),(4,h*.7),(7,h-t-10)],'Wood',10)
    return m
def bottle(r,h,mat): m=M(); m.lathe((0,0,0),[(0,0),(r,0),(r,h*.58),(r*.35,h*.76),(r*.35,h*.97),(r*.45,h*.97),(r*.45,h),(0,h)],mat,12); return m
def room():
    m=M(); r=np.random.default_rng(7); LX,HY,H=1000,450,320
    m.box((LX/2,0,-5),(LX+20,2*HY+20,10),'Wood'); m.box((LX/2,0,H+5),(LX+20,2*HY+20,10),'Wood')
    def wall(c,d): m.box(c,d,'Earth')
    wall((LX/2,-HY-10,H/2),(LX+40,20,H)); wall((LX/2,HY+10,H/2),(LX+40,20,H)); wall((LX+10,0,H/2),(20,2*HY+40,H))
    for y in(-1,1): wall((-10,y*(HY+70)/2,H/2),(20,HY-70,H))
    wall((-10,0,(H+230)/2),(20,140,H-230))
    for y in(-1,1): m.box((LX/2,y*(HY-2),50),(LX,5,100),'Wood'); m.box((LX/2,y*(HY-4),103),(LX,10,7),'Beam'); m.box((4,y*(HY+76)/2,50),(5,HY-76,100),'Wood')
    m.box((LX-3,0,50),(5,2*HY,100),'Wood'); m.box((LX-5,0,103),(10,2*HY,7),'Beam')
    for x in(12,340,670,988):
        for y in(-1,1): m.box((x,y*(HY-10),H/2),(24,22,H),'Beam'); m.box((x,y*(HY-52),H-50),(16,14,118),'Beam',y*45,0)
        m.box((x,0,H-13),(24,2*HY,26),'Beam')
    for y in(-1,1): m.box((3,y*79,118),(30,18,236),'Beam')
    m.box((3,0,239),(32,180,18),'Beam')
    for y in(-1,1):          # curtains around the boar
        Y=np.linspace(150,300,46)*y; Y=np.sort(Y); X=LX-34+7*np.sin(np.arange(46)*.95)+2*np.sin(np.arange(46)*2.3); Zt=286; v=np.concatenate([np.c_[X,Y,Y*0+4],np.c_[X,Y,Y*0+Zt]]); q=[[i,i+1,i+47,i+46] for i in range(45)]; m.add(v,q,'Red'); m.add(v+[.0,0,0],[a[::-1] for a in q],'Red')
    m.cyl((LX-32,0,288),3,680,'Gold',10,ax=1)
    for k,z in enumerate((140,190,240)):      # bottles behind the boar
        m.box((LX-14,0,z),(28,280,4),'Wood'); y=-128
        while y<128: a=r.uniform(4,6.5); m.merge(bottle(a,r.uniform(24,38),r.choice(['Bottle','Bottle2','Bottle3'])),(LX-15+r.uniform(-3,3),y,z+2)); y+=a*2+r.uniform(1,9)
    B=barrel()
    for p in((60,-392,0),(135,-400,0),(95,-396,88),(935,395,0),(62,392,0),(865,402,0)): m.merge(B,p,r.uniform(0,90))
    for x,y,s_ in((640,400,1),(700,392,.8)): m.box((x,y,25*s_),(55*s_,50*s_,50*s_),'Wood',r.uniform(-15,15))
    # rug
    m.box((520,60,.6),(330,240,1.4),'Red'); m.box((520,60,.5),(350,260,1.0),'Gold')
    # lamps
    for x,y in((330,-230),(740,0),(430,300)): m.cyl((x,y,272),.8,96,'Iron',6); m.lathe((x,y,0),[(26,222),(5,238),(4,242),(0,242)],'Iron',22); m.lathe((x,y,0),[(0,241),(4,241),(25,221.6),(26,222)][::1],'Gold',22); m.lathe((x,y,0),[(0,219),(4,221),(5.4,226),(3,233),(0,235)],'Glow',12)
    return m
def roulette():
    m=table(250,130,84,'Felt'); 
    for y in(-1,1): m.box((0,y*66,84.5),(262,9,9),'Wood')
    for x in(-1,1): m.box((x*126.5,0,84.5),(9,141,9),'Wood')
    m.lathe((-65,0,0),[(53,84),(54,94),(51,96),(48,92),(47,84)],'Wood',48)
    for x,w,c in((8,40,'Red'),(52,40,'Black'),(92,30,'Green')): m.box((x,-14,84.3),(w+2.4,70,1),'Gold'); m.box((x,-14,84.6),(w,67.6,1),c)
    return m
def pocket_edges():
    g=360/37; w=(360-g)/18; return [(-g/2,g/2)]+[(g/2+w*i,g/2+w*(i+1)) for i in range(18)]
def wheel():
    m=M()
    for i,(a,b) in enumerate(pocket_edges()):
        c='Green' if i==0 else('Red' if i%2 else 'Black'); m.lathe((0,0,0),[(41,3.0),(30,1.0)],c,4,a,b); t=np.radians(b); m.box((35.5*np.cos(t),35.5*np.sin(t),3),(11,.7,3),'Gold',b)
    m.lathe((0,0,0),[(46.5,8),(41,3)],'Wood',48); m.lathe((0,0,0),[(30,1),(27,4.5),(12,7),(5,9),(3.2,17),(5,19),(4,22),(0,23)],'Wood',40)
    for i in range(4): t=np.radians(45+90*i); m.tube([(3*np.cos(t),3*np.sin(t),15),(14*np.cos(t),14*np.sin(t),14.5)],1,'Gold'); m.lathe((15.2*np.cos(t),15.2*np.sin(t),14.5),[(0,-2.2),(2.2,0),(0,2.2)],'Gold',8)
    return m
def boartable():
    m=table(95,310,84); r=np.random.default_rng(5); m.box((0,0,84.4),(70,284,1.2),'Felt')
    m.box((-8,108,91),(26,36,13),'Iron'); m.box((-8,108,98.4),(27.5,37.5,2),'Gold'); m.box((-8,108,99.8),(1.4,12,.8),'Black')
    m.lathe((-28,-36,0),[(12.5,85),(12.5,85.7),(11.2,85.7),(11.2,85.4),(0,85.4)],'Gold',40); m.lathe((-28,-36,0),[(11.2,85.5),(0,85.55)],'Black',40)
    m.lathe((-12,-108,85),[(0,0),(15,0),(17,2.5),(15.5,2.5),(14,1),(0,1)],'Gold',30)
    for y in(-1,1): m.box((7,y*42,85.6),(24,16,1.6),'Red'); m.box((7,y*42,85.2),(27,19,1.2),'Gold')
    for x,y in((38,-64),): m.merge(bottle(5,30,'Bottle'),(x,y,85))
    for x,y in((31,-52),): m.lathe((x,y,85),[(0,0),(4,0),(4.6,11),(4,11),(3.4,1.5),(0,1.5)],'White',14)
    for i in range(5): m.box((-20+i*2.2,-84+i*6,85.6+i*.15),(9,6.4,.12),'White',-18+i*9)
    return m
def sink():
    m=M(); r=np.random.default_rng(9); q=table(70,150,78); m.merge(q); m.lathe((0,-32,78),[(0,0),(24,0),(29,20),(26.5,20),(22,3),(0,3)],'Iron',26); m.lathe((0,-32,78),[(25.5,15.6),(0,15.8)][::1],'Water',26)
    for j in range(13): z=78+j*2.4; m.lathe((r.uniform(-1.5,1.5),42+r.uniform(-1.5,1.5),z),[(0,0),(8,0),(15,2.4),(14.6,3),(8,.9),(0,.9)],'White',22)
    return m
def plate(): m=M(); m.lathe((0,0,0),[(0,-.6),(8,-.6),(15,1.8),(14.6,2.4),(8,.3),(0,.3)],'White',28); return m
def door():
    m=M(); r=np.random.default_rng(3)
    for i in range(6): m.box((r.uniform(-.8,.8),11.8+23.2*i,115),(9,22.4,228+r.uniform(-1,1)),'Beam')
    for z in(38,115,192): m.box((0,70,z),(12.5,139,11),'Iron'); [m.lathe((sx*6.3,14+22*i,z),[(0,-1.8),(1.8,0),(0,1.8)],'Iron',8) for i in range(6) for sx in(-1,1)]
    return m
def chair():
    m=M(); m.box((0,0,31),(54,62,6),'Wood'); m.box((0,0,35),(48,56,3),'Red')
    for x in(-1,1):
        for y in(-1,1): m.box((x*23,y*27,14),(7,7,28),'Beam')
    for y in(-1,1): m.box((0,y*27,12),(40,4,5),'Beam'); m.box((-25,y*27,72),(7,8,78),'Beam'); m.lathe((-25,y*27,111),[(4,0),(5.5,4),(4,8),(0,9.5)],'Gold',12)
    m.box((23,0,16),(4,48,5),'Beam'); m.box((-25,0,103),(6,50,13),'Wood'); m.box((-25,0,52),(5,48,7),'Wood')
    for y in(-16,-5.4,5.4,16): m.box((-25,y,76),(3.5,5,44),'Beam')
    for y in np.linspace(-25,25,9): m.lathe((24.5,y,35),[(0,-.9),(.9,0),(0,.9)],'Gold',6)
    return m
def chip(c):
    m=M(); R=2.8; m.lathe((0,0,0),[(0,0),(R-.15,0),(R,.12)],c,32); m.lathe((0,0,0),[(R,.68),(R-.15,.8),(2.0,.8)],c,32); m.lathe((0,0,0),[(2.0,.8),(1.85,.84),(1.7,.8)],'White',32); m.lathe((0,0,0),[(1.7,.8),(0,.8)],c,32)
    for k in range(8): a=45*k; m.lathe((0,0,0),[(R,.12),(R,.68)],'White',2,a,a+22.5); m.lathe((0,0,0),[(R,.12),(R,.68)],c,2,a+22.5,a+45); m.lathe((0,0,0),[(R-.02,.70),(R-.16,.83),(2.25,.83)],'White',2,a+2,a+20)
    m.v=[v*1.45 for v in m.v]; return m
def padlock(): m=M(); m.box((0,0,0),(5,13,12),'Gold'); m.tube([(0,4*np.cos(a),6+8*np.sin(a)) for a in np.linspace(0,np.pi,12)],1.2,'Iron',8); m.cyl((-2.7,0,-.5),1.6,.6,'Black',12,ax=0); m.box((-2.7,0,-3),(.6,1.2,4),'Black'); return m
def key(): m=M(); m.tube([(0,4.5*np.cos(a),17+4.5*np.sin(a)) for a in np.linspace(0,2*np.pi,18)],1.0,'Gold',8); m.tube([(0,0,12.5),(0,0,0)],[1.1,1.0],'Gold',8); m.box((0,2.6,1.6),(1.2,4.6,1.6),'Gold'); m.box((0,2.2,4.8),(1.2,3.8,1.5),'Gold'); return m
def hatch():
    m=M()
    for i in range(6): m.box((-50+20*i,0,3),(19.2,118,5),'Beam')
    for y in(-38,38): m.box((0,y,6),(118,9,2.5),'Iron')
    for x in(-1,1): m.box((x*63,0,3),(8,134,8),'Wood')
    for y in(-1,1): m.box((0,y*63,3),(134,8,8),'Wood')
    m.tube([(40+9*np.cos(a),9*np.sin(a),8.2) for a in np.linspace(0,2*np.pi,20)],1.3,'Iron',8); return m
def slab(lx,ly,lz,step,amp,seed,flat):
    """displaced box. 'flat' tells how much each vertex moves"""
    m=M()
    def face(u,w,o,nu,nw,n):
        a,b=np.linspace(0,1,nu+1),np.linspace(0,1,nw+1); A,Bb=np.meshgrid(a,b,indexing='ij'); v=np.array(o)+A.ravel()[:,None]*np.array(u)+Bb.ravel()[:,None]*np.array(w); d=noise(v+[0,0,500],62,seed,3)*amp+noise(v,17,seed+1,2)*amp*.3
        v=v+np.array(n)*(d*flat(v))[:,None]; i=lambda x,y: x*(nw+1)+y; q=[[i(x,y),i(x+1,y),i(x+1,y+1),i(x,y+1)] for x in range(nu) for y in range(nw)]; c=np.cross(u,w)@np.array(n)
        m.add(v,q if c>0 else [z[::-1] for z in q],'Earth')
    g=lambda l:max(1,int(l/step)); hx,hy=lx/2,ly/2
    if ly<60:
        for y in(-1,1): face((lx,0,0),(0,0,lz),(-hx,y*hy,0),g(lx),g(lz),(0,y,0))
    else: face((lx,0,0),(0,ly,0),(-hx,-hy,0),g(lx),g(ly),(0,0,1)); face((lx,0,0),(0,ly,0),(-hx,-hy,-8),1,1,(0,0,-1))
    return m
def burrow_wall():
    m=slab(300,26,270,14,13,1,lambda v: ss(150,118,np.abs(v[:,0]))); r=np.random.default_rng(4)
    for i in range(7):
        x=r.uniform(-120,120); s_=r.choice([-1,1]); P=[(x+r.uniform(-6,6)*j,s_*(14+5*np.sin(j*.9+i)),272-j*r.uniform(9,17)) for j in range(9)]; m.tube(P,np.linspace(2.4,.4,9),'Root',5)
    return m
def burrow_floor(): return slab(300,300,0,30,4,7,lambda v: ss(150,110,np.maximum(np.abs(v[:,0]),np.abs(v[:,1]))))
def burrow_ceiling():
    m=slab(300,300,0,22,20,9,lambda v: ss(150,100,np.maximum(np.abs(v[:,0]),np.abs(v[:,1])))); m.v=[v*[1,1,-1] for v in m.v]; m.f=[q[::-1] for q in m.f]; r=np.random.default_rng(8)
    for i in range(8): x,y=r.uniform(-110,110,2); m.tube([(x+r.uniform(-5,5)*j,y+r.uniform(-5,5)*j,2-j*r.uniform(5,11)) for j in range(7)],np.linspace(2.2,.3,7),'Root',5)
    return m
def burrow_post(): m=M(); m.box((0,0,135),(34,34,274),'Beam',4); m.box((0,0,262),(46,46,20),'Beam'); return m
ALL=dict(DenRoom=room,Roulette=roulette,RouletteWheel=wheel,BoarTable=boartable,DenSink=sink,Plate=plate,DenDoor=door,Padlock=padlock,Chair=chair,Chip10=lambda: chip('ChipBlue'),Chip50=lambda: chip('ChipRed'),Key=key,Hatch=hatch,BurrowWall=burrow_wall,BurrowFloor=burrow_floor,BurrowCeiling=burrow_ceiling,BurrowPost=burrow_post)
COL=dict(Beam=((.045,.027,.015),.75,0),Red=((.22,.012,.012),.85,0),Black=((.012,.012,.013),.7,0),Green=((.01,.16,.05),.7,0),Gold=((.62,.40,.12),.32,1),Iron=((.09,.085,.08),.5,1),White=((.62,.58,.50),.3,0),Bottle=((.015,.06,.02),.12,0),Bottle2=((.12,.04,.008),.12,0),Bottle3=((.05,.012,.012),.12,0),ChipBlue=((.012,.05,.22),.4,0),ChipRed=((.35,.015,.015),.4,0),Water=((.03,.045,.04),.05,0),Root=((.05,.032,.02),.85,0),Glow=((1,.55,.2),.5,0))
