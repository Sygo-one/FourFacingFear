# Local space of StudioPuzzle: mesh, x, y, z, yaw. The stage is on the +X side
L=[(n,x,y,0,0) for x in(-500,0,500) for y in(-250,250) for n in('ManorFloor','ManorCeiling')]
L+=[('ManorWall',x,y,0,90) for x in(-750,750) for y in(-250,250)]+[('ManorWall',x,y,0,0) for x in(-500,0,500) for y in(-500,500)]
L+=[('Chandelier',-350,0,300,0),('Rug',-370,0,.2,90),('StudioBackdrop',600,0,0,180),('StudioCamera',-130,0,150,0),('StudioLamp',170,-340,0,50),('StudioLamp',170,340,0,-50),('StudioRack',-300,-458,0,90),('StudioCrate',-300,425,0,-90)]
L+=[('Armchair',-660,-400,0,40),('CandleTable',-670,400,0,0),('CellarWardrobe',20,-462,0,90),('CellarGramophone',30,440,0,-90),('CellarMirror',60,-250-160,0,120),('CellarDummy',690,-420,0,170),('CellarCoffin',690,380,0,20),('CellarClock',-60,470,0,-90)]
L=[p for p in L if p[0] not in('CellarMirror',)]
FR=[(-737 if z>150 else -733,y,z) for z in(196,118) for y in(-250,-125,0,125,250)]   # the lower ones lean on the moulding of the wall
PLACES=[(430,(i-2)*108) for i in range(5)]
