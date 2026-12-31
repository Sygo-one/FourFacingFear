from PIL import Image,ImageDraw,ImageFilter; import numpy as np
S=1024; im=Image.new('RGBA',(S,S),(0,0,0,0)); d=ImageDraw.Draw(im)
def bez(P,n=40): t=np.linspace(0,1,n)[:,None]; P=np.array(P,float); return [tuple(p) for p in (1-t)**3*P[0]+3*(1-t)**2*t*P[1]+3*(1-t)*t*t*P[2]+t**3*P[3]]
O=bez([(330,900),(120,640),(150,260),(420,110)])+bez([(420,110),(690,250),(720,560),(560,880)])+bez([(560,880),(500,960),(400,960),(330,900)])
I=bez([(385,800),(240,620),(270,360),(425,240)])+bez([(425,240),(590,370),(610,570),(515,790)])+bez([(515,790),(480,840),(420,850),(385,800)])
C=bez([(450,780),(560,640),(545,470),(440,330)])+bez([(440,330),(500,480),(500,640),(450,780)])
d.polygon(O,fill=(118,72,44,255)); d.polygon(I,fill=(214,128,112,255)); d.polygon(C,fill=(150,72,66,255))
for i in range(9): t=.12+.09*i; p=O[int(t*39)]; d.line([p,(p[0]-34,p[1]-26+i*4)],fill=(74,44,28,255),width=13)
for k,(R,w) in enumerate(((150,30),(245,32),(340,34))): d.arc([700-R,500-R,700+R,500+R],-42,42,fill=(255,214,110,255),width=w)
a=im.getchannel('A').filter(ImageFilter.MaxFilter(25)).filter(ImageFilter.GaussianBlur(3)); o=Image.new('RGBA',(S,S),(18,11,9,0)); o.putalpha(a); o.alpha_composite(im); o=o.resize((256,256),Image.LANCZOS); o.save('out/T_BoarEar.png'); b=Image.new('RGB',(256,256),(70,60,60)); b.paste(o,(0,0),o); b.save('/tmp/a/ear.png')
