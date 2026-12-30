# portraits, pictures of the map and textures of the interface
import bpy,math,numpy as np; from mathutils import Matrix,Vector; from PIL import Image,ImageDraw,ImageFilter,ImageFont
exec(open('scene.py').read().split("def boar(p,yaw)")[0])
def setup(res,spp=48):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=spp; s.cycles.use_denoising=True; s.cycles.max_bounces=4; s.render.resolution_x,s.render.resolution_y=res; s.render.film_transparent=True; s.render.image_settings.color_mode='RGBA'; s.view_settings.view_transform='Standard'; return s
def cam(p,t,lens,ortho=None):
    s=bpy.context.scene; c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); f=lambda p:Vector((p[0]/100,-p[1]/100,p[2]/100)); c.location=f(p); c.rotation_euler=(f(t)-f(p)).to_track_quat('-Z','Y').to_euler(); c.data.lens=lens
    if ortho: c.data.type='ORTHO'; c.data.ortho_scale=ortho/100
    s.camera=c
def sun(rot,e,c=(1,1,1)): l=bpy.data.objects.new('s',bpy.data.lights.new('s','SUN')); bpy.context.collection.objects.link(l); l.data.energy=e; l.data.color=c; l.data.angle=.3; l.rotation_euler=[math.radians(a) for a in rot]; return l
def render(p): bpy.context.scene.render.filepath=p; bpy.ops.render.render(write_still=True); return Image.open(p).convert('RGBA')
for o in bpy.data.objects: o.hide_render=True
setup((640,848)); 
def monster():
    r=[]
    for n in('Head','Body','Arm'):
        bpy.ops.import_scene.fbx(filepath=f'out/SM_Monster{n}.fbx'); o=bpy.context.selected_objects[0]; r.append(o)
        for i,m in enumerate(o.data.materials):
            m=m.copy(); o.data.materials[i]=m; t=m.node_tree; b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED')
            if 'Hair' in m.name: b.inputs['Base Color'].default_value=(.006,.005,.005,1); continue
            c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load(f'/root/m/out/T_Monster{n}_Color.png'); c.image.alpha_mode='CHANNEL_PACKED'; t.links.new(c.outputs[0],b.inputs['Base Color']); t.links.new(c.outputs[1],b.inputs['Roughness'])
    h,b,a=r; h.matrix_world=T((7,0,186))@h.matrix_world; a2=a.copy(); bpy.context.collection.objects.link(a2); a.matrix_world=T((-4,-20.5,149),(-75,-4,0))@a.matrix_world; a2.matrix_world=T((-4,20.5,149),(-75,4,0),(1,-1,1))@a2.matrix_world
    bpy.ops.mesh.primitive_cone_add(vertices=40,radius1=.075,depth=.26); hat=bpy.context.object; hat.matrix_world=T((5,3,209),(8,0,14)); m=bpy.data.materials.new('hat'); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.5,.02,.02,1); hat.data.materials.append(m)
    bpy.ops.mesh.primitive_uv_sphere_add(radius=.028); p=bpy.context.object; p.matrix_world=T((3.2,6.1,221.5)); m=bpy.data.materials.new('pom'); m.use_nodes=True; m.node_tree.nodes['Principled BSDF'].inputs['Base Color'].default_value=(.9,.88,.8,1); p.data.materials.append(m)
    return [h,b,a,a2,hat,p]
def paint(im,bg,name):
    a=np.asarray(im)/255.; h,w=a.shape[:2]; y,x=np.mgrid[0:h,0:w]; v=np.clip(1.15-1.05*np.hypot((x/w-.5)*1.5,(y/h-.42)*1.25),.12,1); r=np.random.default_rng(4); from scipy import ndimage as ndi; n=ndi.gaussian_filter(r.standard_normal((h,w)),(9,14)); n/=n.std(); B=np.array(bg)[None,None]*(v*(1+.16*n))[...,None]; c=a[...,:3]*a[...,3:]+B*(1-a[...,3:]); c*=np.clip(v*1.35,0,1)[...,None]
    I=Image.fromarray((np.clip(c,0,1)*255).astype('u1')); I=I.filter(ImageFilter.ModeFilter(7)).filter(ImageFilter.SMOOTH); c=np.asarray(I)/255.; cr=ndi.gaussian_filter(r.standard_normal((h,w)),1.6); cr/=cr.std(); c=c*(1-.5*(np.abs(cr)<.035))[...,None]*np.array([1.04,.97,.80]); Image.fromarray((np.clip(c,0,1)*255).astype('u1')).resize((512,680),Image.LANCZOS).save(f'out/T_{name}.png')
L_=[sun((55,-12,40),2.6,(1,.86,.66)),sun((60,20,-60),.7,(.6,.75,1))]
R=T((0,0,0)); [o.__setattr__('hide_render',False) for o in(put('BoarBody',R),put('BoarHead',R@T((6,0,196),(-6,14,0))))]
for s_,first in((-1,True),(1,False)): S=(1,-s_,1); U=R@T((-1,s_*44,167),(20,-s_*4,s_*7)); put('BoarUpperArm',U@Matrix.Diagonal((*S,1)),first)
cam((300,-30,196),(0,2,188),62); paint(render('/tmp/a/pb.png'),(.20,.22,.12),'PortraitBoar')
for o in bpy.data.objects:
    if o.type=='MESH': o.hide_render=True
M_=monster(); [o.__setattr__('hide_render',False) for o in M_]; cam((230,25,186),(0,0,182),62); paint(render('/tmp/a/pm.png'),(.24,.10,.08),'PortraitMonster')
setup((256,256)); cam((300,0,192),(0,0,192),50,64); L_[0].data.energy=5; L_[1].data.energy=2.5; mon=render('/tmp/a/im.png'); [o.__setattr__('hide_render',True) for o in M_]
# objects of the cellar
with bpy.data.libraries.load('/root/m/cellar.blend') as(a,b): b.objects=[n for n in a.objects if n.startswith('SM_Cellar')]
C={o.name[9:]:o for o in b.objects}; [bpy.context.collection.objects.link(o) for o in C.values()]; [o.__setattr__('hide_render',True) for o in C.values()]
N=['Clock','Piano','Bathtub','Wheelchair','Crib','Mirror','Coffin','Barrels','Washer','Wardrobe','Cage','Fridge','Gramophone','Boiler','Candles','Dummy','TV','Well','Bed']; IC={}
setup((256,256),40)
def shot(os_,name,az=-32,el=.5):
    [o.__setattr__('hide_render',False) for o in os_]; P=np.array([(o.matrix_world@Vector(c))[:] for o in os_ for c in o.bound_box])*100; P[:,1]*=-1; c=(P.min(0)+P.max(0))/2; d=np.array([math.cos(math.radians(az)),math.sin(math.radians(az)),el]); d/=np.linalg.norm(d); r=np.cross(d,[0,0,1]); r/=np.linalg.norm(r); u=np.cross(r,d); e=max(np.ptp(P@r),np.ptp(P@u)); cam(tuple(c+d*600),tuple(c),50,e*1.12); im=render(f'/tmp/a/i_{name}.png'); [o.__setattr__('hide_render',True) for o in os_]; return im
for n in N: IC[n]=shot([C[n]],n)
C['Handle'].matrix_world=T((0,0,106),(35,0,0))@C['Handle'].matrix_world; IC['Lever']=shot([C['Lever'],C['Handle']],'Lever',-55,.25)
C['Gate'].hide_render=True; key=O['Key']; key.matrix_world=Matrix.Identity(4); IC['Key']=shot([key],'Key',0,0); IC['Creature']=mon
def outline(im,w=7,col=(12,10,9)):
    im=im.resize((228,228),Image.LANCZOS); b=Image.new('RGBA',(256,256)); b.paste(im,(14,14)); a=b.split()[3].point(lambda v:255 if v>110 else 0); o=a.filter(ImageFilter.MaxFilter(w)); q=Image.new('RGBA',(256,256),col+(0,)); q.paste(col+(255,),(0,0),o); q.alpha_composite(b); return q
def bright(im,g=1.5): a=np.asarray(im).astype(float); a[...,:3]=np.clip((a[...,:3]/255)**.8*g,0,1)*255; return Image.fromarray(a.astype('u1'),'RGBA')
cells=[]; at=Image.new('RGBA',(2048,2048)); idx={}
def add(n,im): k=len(idx); idx[n]=k; at.paste(im,((k%8)*256,(k//8)*256))
for n in N: add(n,outline(bright(IC[n])))
def lever():       # flat: a base, a stick and a red ball
    K=(12,10,9,255); g=Image.new('RGBA',(1024,1024)); d=ImageDraw.Draw(g)
    d.line((500,760,720,280),K,170); d.line((500,760,720,280),(200,204,212,255),86)
    d.pieslice((250,540,750,1040),180,360,K); d.rounded_rectangle((110,770,890,960),60,K); d.pieslice((310,600,690,980),180,360,(120,126,138,255)); d.rounded_rectangle((165,825,835,905),30,(120,126,138,255)); d.rectangle((310,785,690,835),(120,126,138,255))
    d.ellipse((560,60,900,400),K); d.ellipse((612,112,848,348),(232,40,32,255)); return g.resize((256,256),Image.LANCZOS)
add('Lever',lever()); a=np.asarray(IC['Key']).copy(); sh=a[...,:3].mean(2)/255; sh=.72+.5*sh; a[...,0]=np.clip(217*sh,0,255); a[...,1]=np.clip(255*sh,0,255); a[...,2]=0; add('Key',outline(Image.fromarray(a,'RGBA').rotate(-40,Image.BICUBIC,expand=False),13)); add('Creature',outline(bright(mon,1.6),9))
def disc(c,ring=(12,10,9)): im=Image.new('RGBA',(1024,1024)); d=ImageDraw.Draw(im); d.ellipse((24,24,1000,1000),ring+(255,)); d.ellipse((64,64,960,960),c+(255,)); return im.resize((256,256),Image.LANCZOS)
for n,c in(('DiscDecoy',(245,140,30)),('DiscHide',(60,200,90)),('DiscPassage',(70,130,245)),('DiscTrap',(235,70,170)),('DiscCreature',(215,25,20))): add(n,disc(c))
g=Image.new('RGBA',(1024,1024)); d=ImageDraw.Draw(g); [d.rectangle((60+i*150,330,110+i*150,694),(150,155,165,255),(12,10,9,255),14) for i in range(7)]; [d.rectangle((20,y,1004,y+60),(150,155,165,255),(12,10,9,255),14) for y in(380,584)]; add('Gate',g.resize((256,256),Image.LANCZOS))
g=Image.new('RGBA',(1024,1024)); d=ImageDraw.Draw(g); d.ellipse((330,40,560,270),(12,10,9,255)); d.rounded_rectangle((300,300,590,680),110,(12,10,9,255)); [d.rounded_rectangle((x,600,x+120,980),50,(12,10,9,255)) for x in(310,460)]; d.polygon([(690,430),(980,430),(835,190)],(12,10,9,255)); d.rectangle((785,420,885,760),(12,10,9,255)); add('WayIn',g.resize((256,256),Image.LANCZOS))
A=np.asarray(at).copy(); A[A[...,3]<128]=[12,10,9,0]; Image.fromarray(A,'RGBA').save('out/T_MapIcons.png'); at.save('/tmp/a/at.png')
# interface: key (stretched in its middle), then dot and ring
S=512; k=Image.new('RGBA',(S,S)); d=ImageDraw.Draw(k); d.rounded_rectangle((28,40,484,496),96,(0,0,0,150)); k=k.filter(ImageFilter.GaussianBlur(10)); d=ImageDraw.Draw(k); d.rounded_rectangle((36,28,476,476),92,(120,96,66,255)); d.rounded_rectangle((46,36,466,440),84,(236,222,196,255)); d.rounded_rectangle((76,56,436,404),64,(250,241,222,255)); d.rounded_rectangle((76,56,436,404),64,None,(205,186,152,255),5); k.resize((128,128),Image.LANCZOS).save('out/T_Key.png')
k=Image.new('RGBA',(S,S)); d=ImageDraw.Draw(k); d.ellipse((90,90,422,422),None,(0,0,0,130),46); d.ellipse((100,100,412,412),None,(250,241,222,255),26); d.ellipse((206,206,306,306),(250,241,222,255)); k.resize((64,64),Image.LANCZOS).save('out/T_Dot.png')
k=Image.new('L',(256,64),0); yy,xx=np.mgrid[0:64,0:256]; m=np.clip(1-np.maximum(np.abs(xx-127.5)-70,0)/58,0,1)**1.3*np.clip(1-np.maximum(np.abs(yy-31.5)-16,0)/16,0,1)**1.3; Image.fromarray(np.dstack([np.zeros((64,256,3)),m*215]).astype('u1'),'RGBA').save('out/T_Shade.png')
import json; json.dump(idx,open('icons.json','w')); print('ICONS',idx)
