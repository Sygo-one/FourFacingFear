# world space. mesh, x, y, z, yaw. Same list as Manor.cpp
def room(s):           # s=-1: room on the -Y side
    y0=0 if s<0 else 1000; w=y0+s*500; L=[]
    for x in(-450,50):
        for y in(-250,250): L+=[('ManorFloor',x,y0+y,0,0),('ManorCeiling',x,y0+y,0,0)]
    L+=[('ManorWall',-700,y0-250,0,90),('ManorWall',-700,y0+250,0,90),('ManorWall',-450,w,0,0),('ManorWindow',50,w,0,0),('ManorDoorway',300,y0,0,90),('ManorWallHalf',300,y0-375,0,90),('ManorWallHalf',300,y0+375,0,90),('Chandelier',-200,y0,300,0),('Rug',-200,y0,.2,90),('Fireplace',-330,w-s*12,0,-90*s),('GlyphFrame',-677,y0,0,0)]
    return L
A=room(-1)+[('Bookcase',-688,-290,0,0),('Bookcase',-688,290,0,0),('Bookcase',-420,488,0,-90),('Bookcase',-262,488,0,-90),('Armchair',-240,-330,0,-130),('CandleTable',-420,-330,0,0),('CellarClock',-60,470,0,-90),('PictureFrame',-330,-452,226,90),('PictureBoar',-330,-446,226,90),('CellarDummy',240,-430,0,140)]
B=room(1)+[('CellarPiano',-420,540,0,90),('CellarGramophone',-250,545,0,90),('CellarMirror',-600,1330,0,-30),('Armchair',-240,1330,0,130),('CandleTable',-420,1330,0,0),('Bookcase',-688,710,0,0),('CellarWardrobe',-30,545,0,90),('PictureFrame',-330,1452,226,-90),('PictureMonster',-330,1446,226,-90),('CellarWheelchair',220,1420,0,-140)]
S=[('ManorWall',-450,500,0,0),('ManorWall',50,500,0,0)]
H=[(n,x,y,0,0) for x in(550,1050) for y in(0,500,1000) for n in('ManorFloor','ManorCeiling')]+[('ManorWall',x,y,0,0) for x in(550,1050) for y in(-250,1250)]+[('ManorWall',1300,y,0,90) for y in(0,500,1000)]+[('ExitMat',900,500,0,90),('CellarClock',335,410,0,0),('CellarDummy',350,610,0,10),('CellarBarrels',1225,-140,0,180),('CellarWheelchair',1210,1150,0,215),('Chandelier',800,60,300,0),('Chandelier',800,940,300,0),('PictureFrame',1286,40,170,180),('PictureBoar',1280,40,170,180),('PictureFrame',1286,960,170,180),('PictureMonster',1280,960,170,180)]
