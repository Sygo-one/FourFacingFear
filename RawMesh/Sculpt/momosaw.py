from props_out import *
P_COL=globals()['COL']; P_COL.update({k:v for k,v in dict(Red=((.32,.03,.012),.42,0),Blood=((.12,.004,.004),.25,0),Iron=((.09,.085,.08),.5,1),Black=((.012,.012,.013),.6,0),Gold=((.62,.4,.12),.32,1)).items() if k not in P_COL})
def chainsaw():
    m=M(); b=m.box
    b((-14,0,0),(24,13,14),'ChipRed'); b((-17,0,8.4),(17,10.5,4),'ChipRed'); b((-14,0,-8.2),(25,11,2.6),'Black'); b((-14,0,2.6),(24.4,13.4,1.1),'Black'); b((-1.2,0,0),(2,11,11),'Black')
    m.cyl((-13,7,-1),5.4,2.2,'Black',20,ax=1); m.cyl((-13,8.2,-1),2.0,1.2,'Gold',12,ax=1); [b((-13+4*np.cos(a),8.2,-1+4*np.sin(a)),(.7,.8,.7),'Iron') for a in np.arange(8)*np.pi/4]
    m.cyl((-21,-3,11),2.2,1.6,'Black',14); m.cyl((-4,-7.2,-2),2.3,3,'Iron',12,ax=1); b((-3,-7.5,3),(6,3,4),'Iron')
    m.tube([(-25,0,6),(-33,0,7.5),(-38.5,0,6),(-39.5,0,0),(-38,0,-6),(-32,0,-8),(-25,0,-7)],1.8,'Black',9); m.tube([(-8,-7,-4),(-8,-10,0),(-8,-10,9),(-8,-6.5,14),(-8,6.5,14),(-8,10,9),(-8,10,0),(-8,7,-4)],1.5,'Black',9); b((-1.5,0,12.5),(1.4,13,9),'Black',rot=16,ax=1)
    b((22,0,-1),(46,1.0,8.4),'Iron'); m.cyl((45,0,-1),4.2,1.0,'Iron',24,ax=1); per=[]
    for x in np.arange(0,45,2.6): per+= [((x,0,3.7),0),((x,0,-5.7),0)]
    for a in np.linspace(-80,80,7): per.append(((45+4.7*np.cos(np.radians(a)),0,-1+4.7*np.sin(np.radians(a))),a-90))
    for i,(c,a) in enumerate(per): b(c,(2.0,1.3,1.2),'Black',rot=-a,ax=1); o=np.array([c[0]-min(max(c[0],0),45),0,c[2]+1.0]); o/=np.linalg.norm(o); b(np.array(c)+o*.95,(1.1,1.9 if i%2 else 1.0,1.0),'Iron',rot=-a,ax=1)
    r=np.random.default_rng(3)
    for i in range(16): x,z,q=r.uniform(6,47),r.uniform(-3.8,1.8),r.uniform(.5,2.0); m.cyl((x,0,z),q,1.12+.02*i,'Blood',12,ax=1)
    [b((x,0,-6-l/2),(.45,.5,l),'Blood') for x,l in((14,3.2),(23,1.6),(31,4.5),(40,2.4))]; return m
def sawmesh(SH):
    from momo import O,D,U,V; from mathutils import Matrix
    o=build('Chainsaw',chainsaw()); p=(np.array(SH)+O)/100; o.matrix_world=Matrix([[D[0],V[0],U[0],p[0]],[D[1],V[1],U[1],p[1]],[D[2],V[2],U[2],p[2]],[0,0,0,1]]); return o
