from denplus import *; from signs import SG
def table2():
    m=table(95,310,84); m.box((0,0,84.4),(70,284,1.2),'Felt')
    def frame(y0,y1,x0=-36,x1=36):
        for y in(y0,y1): m.box(((x0+x1)/2,y,85.1),(x1-x0,1.6,.5),'Gold')
        for x in(x0,x1): m.box((x,(y0+y1)/2,85.1),(1.6,y1-y0+1.6,.5),'Gold')
    frame(-50,28); frame(-146,-54,-46,36)
    for y,c in((-36,'Black'),(-66,'Mustard')): m.lathe((-28,y,0),[(12.5,85),(12.5,85.7),(11.2,85.7),(11.2,85.4),(0,85.4)],'Gold',40); m.lathe((-28,y,0),[(11.2,85.5),(0,85.55)],c,40)
    m.box((2,-112,86),(52,62,2),'Wood'); [m.box((2+s*26,-112,88),(2.4,64,5),'Beam') for s in(-1,1)]; [m.box((2,-112+s*31,88),(54,2.4,5),'Beam') for s in(-1,1)]
    m.merge(bottle(5,30,'Bottle'),(34,110,85)); m.merge(bottle(6,24,'Bottle3'),(24,124,85)); return m
def pot(): m=M(); m.lathe((0,0,0),[(0,0),(7,0),(9,13),(10.4,13),(10.4,17),(8.8,17),(8.4,14.5),(0,14.5)],'Rust',20); m.lathe((0,0,0),[(8.6,14.8),(0,15.4)],'Root',20); return m
def cactus():     # pivot on the ground of the pot, looks towards -X (the player)
    m=M(); n=10; Z=np.linspace(0,1,9); 
    A=np.linspace(0,2*pi,41); R=[]
    for t in Z: r=8.6*np.sin(pi*(.16+.84*t))**.55*(1 if t<1 else 0)+(.01 if t==1 else 0); R.append(np.c_[r*(1+.09*np.cos(n*A))*np.cos(A),r*(1+.09*np.cos(n*A))*np.sin(A),A*0+25*t])
    V=np.concatenate(R); m.add(V,[[i*41+j,i*41+j+1,(i+1)*41+j+1,(i+1)*41+j] for i in range(8) for j in range(40)],'Green')
    for s in(-1,1): m.tube([(0,s*7,11+s*2),(0,s*12.5,11+s*2),(0,s*14.5,14+s*2),(0,s*14.5,20+s*2)],[3,3.2,3.1,2.3],'Green',9); ball(m,(0,s*14.5,20+s*2),2.4,'Green',9)
    for s in(-1,1): ball(m,(-7.6,s*3.5,17),3.1,'White',12); ball(m,(-10.2,s*3.1,16.6),1.35,'Black',9)
    m.tube([(-8.9*np.cos(a*.5),5.0*a,9.8+2.2*a*a) for a in np.linspace(-.8,.8,9)],.55,'Black',6)
    for s in(-1,1): m.box((-9.2,s*3,4.6),(1.6,4.4,4.4),'Red',s*20,0)
    ball(m,(-9.6,0,4.6),1.2,'Gold',8)
    for a in np.linspace(0,2*pi,6)[:-1]: ball(m,(3*np.cos(a),3*np.sin(a),25.6),2.2,'ChipRed',8,1,.6)
    ball(m,(0,0,26.4),1.7,'Mustard',8); return m
def board(): m=M(); m.box((0,0,0),(5,100,35),'Beam'); [m.box((0,0,z),(6.4,104,3),'Wood') for z in(-17.5,17.5)]; [m.box((0,y,0),(6.4,3,37),'Wood') for y in(-51,51)]; [m.tube([(0,y,18),(0,y,60)],.7,'Iron',6) for y in(-40,40)]; return m
