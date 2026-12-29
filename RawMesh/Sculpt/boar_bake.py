import re
src=open('bake.py').read().split("bake('MonsterHead'")[0].replace("H,K,B,A=pickle.load(open('hi.pkl','rb'))","D=pickle.load(open('boar.pkl','rb'))").replace("extrusion=.004","extrusion=.006").replace("max_ray_distance=.012","max_ray_distance=.02")
exec(src)
for n,t,r in(('Body',26000,2048),('Head',24000,2048),('UpperArm',5000,1024),('Forearm',10000,1024)): v,f,c,ro=D[n]; bake('Boar'+n,v,f,c,ro,t,r,D.get('h'+n))
