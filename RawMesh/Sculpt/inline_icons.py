from PIL import Image,ImageDraw
def lever():
    K=(12,10,9,255); O=(243,236,217,255); G=(176,184,196,255); g=Image.new('RGBA',(1024,1024)); d=ImageDraw.Draw(g)
    def shape(e,C):   # e: extra width
        for c in(C,): d.line((470,760,700,270),c,150+e*2); d.pieslice((250-e,540-e,750+e,1040+e),180,360,c); d.rounded_rectangle((120-e,770-e,880+e,950+e),60+e,c); d.ellipse((540-e,70-e,860+e,390+e),c)
    shape(34,O); shape(0,K)
    d.line((470,760,700,270),(228,232,238,255),78); d.pieslice((310,600,690,980),180,360,G); d.rounded_rectangle((170,820,830,900),30,G); d.rectangle((310,785,690,835),G); d.ellipse((588,118,812,342),(236,48,38,255)); d.ellipse((640,150,710,210),(255,190,180,255)); return g.resize((256,256),Image.LANCZOS)
if __name__=='__main__':
    lever().save('out/T_LeverIcon.png'); import signs as s
    coin=Image.open('out/T_Coin.png').convert('RGBA')
    # the word COINS of the signs becomes the coin
    old=s.ImageDraw.ImageDraw.text; S=s.S
    def text(d,xy,q,font=None,fill=None,anchor=None):
        if 'COINS' not in q: return old(d,xy,q,font=font,fill=fill,anchor=anchor)
        a,b=q.split('COINS'); z=int(font.size*1.35); L=lambda t:d.textlength(t,font=font); w=L(a)+z+L(b); x=xy[0]-w/2
        old(d,(x,xy[1]),a,font=font,fill=fill,anchor='lm'); old(d,(x+L(a)+z,xy[1]),b,font=font,fill=fill,anchor='lm')
        if fill!=(14,8,6): i=coin.resize((z,z),Image.LANCZOS); d._image.paste(i,(int(x+L(a)),int(xy[1]-z/2)),i)
    s.ImageDraw.ImageDraw.text=text
    at=Image.new('RGB',(1024,1024),(60,20,16))
    for n,(_,k,t,u) in enumerate(s.SG): at.paste(s.sign(k,t,u),(n%2*512,n//2*170))
    at.putalpha(255); at.save('out/T_DenSigns.png'); o=at.convert('RGB').crop((0,340,1024,680)); l=Image.open('out/T_LeverIcon.png'); o.paste(l,(700,40),l); o.paste(l.resize((64,64)),(620,60),l.resize((64,64))); o.save('/tmp/a/ic.png')
