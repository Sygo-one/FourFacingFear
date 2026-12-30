from r import *; import pickle,sys
exec(open('momosaw.py').read()) if __import__('os').path.exists('momosaw.py') else None
D=pickle.load(open('momo.pkl','rb')); clean(); m=mat('v')
from momo import SH
HP=np.array([8.,0,157.]); HS=1.2; wh=mat('w',.5,(.75,.72,.66))
P=dict(MomoHead=HP,MomoArms=SH,MomoBody=np.zeros(3))
for k,p in P.items(): v,f,c,ro=D[k]; q=HS if 'Head' in k else 1; obj(k,v*q+p,f,m,c,ro); a=D['f'+k]; ob=obj('f'+k,a[0]*q+p,a[1],m,a[3],np.full(len(a[2]),.85)); ob.data.normals_split_custom_set_from_vertices(a[2].tolist())
v,f=D['hMomoHead']; obj('w',v*HS+HP,f,wh)
if 'sawmesh' in globals(): sawmesh(SH)
obj('floor',[(-400,-400,0),(400,-400,0),(400,400,0),(-400,400,0)],[(0,1,2,3)],mat('fl',.9,(.08,.07,.065)))
K=dict(full=((3.9,.5,1.45),(0,0,.97),(700,900),45,330),face=((1.55,.1,1.62),(.05,0,1.60),(800,800),52,42),side=((.6,-3.6,1.4),(-.1,0,.95),(700,900),45,330),back=((-3.3,2.0,1.6),(0,0,.95),(700,900),45,330))
for a in sys.argv[1:]: c,t,r,l,e=K[a]; shot(f'/tmp/a/momo_{a}.png',c,t,r,l,e,32,.12)
