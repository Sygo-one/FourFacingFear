src=open('bake.py').read().split("bake('MonsterHead'")[0].replace("H,K,B,A=pickle.load(open('hi.pkl','rb'))","D=pickle.load(open('grip.pkl','rb'))"); exec(src)
for n,t,r in(('PlayerGrip',12000,1024),('BoarGrip',14000,1024),('PlayerSleeve',3000,512)): v,f,c,ro=D[n]; bake(n,v,f,c,ro,t,r)
