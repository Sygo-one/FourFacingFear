# the small theater of the menus, and the lamp in the hand of the players
from looks import *
def stage():        # figures stand around the origin and look at +X
    m=M(); m.box((0,0,-6),(230,760,12),'Wood'); m.box((113,0,-22),(6,760,44),'Beam'); m.box((117,0,-4),(3,760,5),'Gold'); 
    n=230; y=np.linspace(-380,380,n); x=-84+9*np.sin(np.arange(n)*.62)+4*np.sin(np.arange(n)*.23); v=np.concatenate([np.c_[x,y,y*0],np.c_[x*.99,y,y*0+400]]); m.add(v,[[i,i+n,i+n+1,i+1] for i in range(n-1)],'Red'); m.add(v,[[i+1,i+n+1,i+n,i] for i in range(n-1)],'Red')
    for s in(-1,1):   # side curtains, tied with a rope
        k=44; t=np.linspace(0,1,k); rows=[]
        for z,w0,w1 in((0,262,390),(60,268,390),(118,300,390),(190,262,390),(400,205,390)): rows.append(np.c_[-10+8*np.sin(np.arange(k)*.95),s*(w0+(w1-w0)*t),t*0+z])
        V=np.concatenate(rows); q=[[r*k+i,r*k+i+1,(r+1)*k+i+1,(r+1)*k+i] for r in range(4) for i in range(k-1)]; m.add(V,q,'Red'); m.add(V,[a[::-1] for a in q],'Red'); m.tube([(4,s*298,122),(6,s*340,116),(0,s*385,124)],3.2,'Gold',8); ball(m,(6,s*300,108),5,'Gold',10)
    for yy in np.arange(-270,271,60): m.lathe((104,yy,0),[(7,0),(7,3),(4,4)],'Gold',12); ball(m,(104,yy,7),4.2,'Glow',12)
    return m
def lamp():         # held by the hand at the pivot, lights towards -Z like the forearm
    m=M(); m.lathe((0,0,0),[(0,7),(2.3,7),(2.3,-7),(4.2,-12),(4.4,-15),(3.6,-15)],'Iron',14); m.cyl((0,0,-14.6),3.7,.6,'Glow',14); m.box((2.3,0,-3),(1,1.6,3),'ChipRed'); return m
