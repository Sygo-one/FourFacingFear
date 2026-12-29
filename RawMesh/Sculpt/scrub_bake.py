src=open('bake.py').read().split("bake('MonsterHead'")[0].replace("H,K,B,A=pickle.load(open('hi.pkl','rb'))","D=pickle.load(open('new.pkl','rb'))").replace("extrusion=.004","extrusion=.006").replace("max_ray_distance=.012","max_ray_distance=.02"); exec(src)
import sys
for n,t,r in[x for x in(('BoarTorso',22000,2048),('BoarLegs',9000,1024),('PlayerScrub',12000,1024)) if len(sys.argv)<2 or x[0]==sys.argv[1]]: v,f,c,ro=D[n]; bake(n,v,f,c,ro,t,r,D.get('h'+n)); print('dim',n,[round(x*100) for x in bpy.data.objects['SM_'+n].dimensions])
