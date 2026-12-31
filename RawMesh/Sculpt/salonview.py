import sys; from climb import *; import props_out as P; from props_out import *; from salon_out import bld,load; from r import *; from mathutils import Matrix,Euler; from momo import SH,O,D,U,V; import momosaw
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper'); clean(); C={}
def fixm(o):
    for i,m in enumerate(o.data.materials): o.data.materials[i]=bmat(m.name.split('.')[0]) if m.name.split('.')[0] in COL or m.name.split('.')[0] in P.TEX else mat('q'+m.name,.7,(.2,.17,.14))
def put(n,x,y,z,yaw,s):
    if n not in C:
        C[n]=load(n); fixm(C[n]); C[n].name='src'+n; C[n].hide_render=True; C[n]['m']=1
    o=C[n].copy(); bpy.context.collection.objects.link(o); o.hide_render=False; o.matrix_world=Matrix.Translation((x/100,-y/100,z/100))@Matrix.Rotation(-math.radians(yaw),4,'Z')@Matrix.Scale(s,4)@C[n].matrix_world; return o
for l in LAY: put(*l)
put('SalonFlap',-HX+40,0,FHH:=330,0,1); put('SalonVacuum',-300,-350,0,20,1)
for n in('Momo',):
    x,y,yaw,k=2050,0,180,8; T=Matrix.Translation((x/100,-y/100,0))@Matrix.Rotation(-math.radians(yaw),4,'Z')@Matrix.Scale(k,4)
    for q,p in(('MomoHead',(8,0,157)),('MomoBody',(0,0,0)),('MomoArms',SH)):
        b=set(bpy.data.objects); bpy.ops.import_scene.fbx(filepath=f'out/SM_{q}.fbx'); o=[o for o in bpy.data.objects if o not in b][0]; o.matrix_world=T@Matrix.Translation([a/100 for a in p])@o.matrix_world
        for i,m in enumerate(o.data.materials):
            if 'Hair' in m.name: o.data.materials[i]=mat('w',.5,(.75,.72,.66)); continue
            qm=bpy.data.materials.new(q); qm.use_nodes=True; t=qm.node_tree; b=next(z for z in t.nodes if z.type=='BSDF_PRINCIPLED'); c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load(f'/root/m/out/T_{q}_Color.png'); c.image.alpha_mode='CHANNEL_PACKED'; t.links.new(c.outputs[0],b.inputs['Base Color']); b.inputs['Roughness'].default_value=.85; o.data.materials[i]=qm
    o=load('Chainsaw'); fixm(o); p=(np.array(SH)+O)/100; o.matrix_world=T@Matrix([[D[0],V[0],U[0],p[0]],[D[1],V[1],U[1],p[1]],[D[2],V[2],U[2],p[2]],[0,0,0,1]])@o.matrix_world
for q,dz,yw in(('ItemBox',0,0),('ItemLid',76,0),('ItemCrank',38,0),('ItemSpring',12,0),('ItemGlove',110,0)): o=put(q,-2500-(40 if q=='ItemLid' else 0),(40 if q=='ItemCrank' else 0),30+dz,yw,1); q=='ItemLid' and setattr(o,'matrix_world',o.matrix_world@Matrix.Rotation(-math.radians(110),4,'Y'))
for m in ('Glass','Aqua'):
    if m in bpy.data.materials: b=next(x for x in bpy.data.materials[m].node_tree.nodes if x.type=='BSDF_PRINCIPLED'); b.inputs['Alpha'].default_value=.25 if m=='Glass' else .6
def light(x,y,z,e,c,r=.5): l=bpy.data.lights.new('l','POINT'); o=bpy.data.objects.new('L',l); bpy.context.collection.objects.link(o); l.energy=e; l.color=c; l.shadow_soft_size=r; o.location=(x/100,-y/100,z/100)
def go(name,cam,tgt,res,lens,E=1):
    f=lambda p:(p[0]/100,-p[1]/100,p[2]/100); shot(f'/tmp/a/{name}.png',f(cam),f(tgt),res,lens,1,24,.03)
    for o in list(bpy.context.scene.objects):
        if o.type=='LIGHT': bpy.data.objects.remove(o)
import r as rr
_old=rr.shot
def shot(path,cam,tgt,res,lens,light_,spp,fill):
    s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=spp; s.cycles.use_denoising=True; s.cycles.max_bounces=3; s.render.resolution_x,s.render.resolution_y=res
    c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); c.data.lens=lens; c.data.clip_end=300; c.location=cam; c.rotation_euler=(Vector(tgt)-Vector(cam)).to_track_quat('-Z','Y').to_euler(); s.camera=c
    if not s.world: s.world=bpy.data.worlds.new('w')
    s.world.use_nodes=True; [setattr(n.inputs[1],'default_value',fill) for n in s.world.node_tree.nodes if n.type=='BACKGROUND']; s.view_settings.view_transform='AgX'; s.render.filepath=path; bpy.ops.render.render(write_still=True)
def lamps():
    light(0,0,1950,26000,(1,.72,.42),1.5); light(2750,0,330,14000,(1,.42,.12),1.2)
A=sys.argv[1:]
if 'top' in A: lamps(); light(0,0,2300,40000,(1,1,1),4); go('s_top',(-300,30,2380),(-300,0,0),(1100,1000),9)
if 'eye' in A: lamps(); go('s_eye',(-3050,-420,170),(1500,250,650),(1280,720),17)
if 'mid' in A: lamps(); go('s_mid',(-3000,2300,1500),(700,-300,150),(1280,720),19)
if 'items' in A: light(-2900,-100,300,900,(1,.9,.75),.4); go('s_items',(-2850,5,150),(-2500,5,65),(1280,560),24)

if 'climb' in A: lamps(); go('s_climb',(900,-300,900),(3000,-1900,480),(1400,800),20)
if 'climb2' in A: lamps(); light(2500,-1300,900,3000,(1,.8,.6),.5); go('s_climb2',(3105,-2290,725),(3050,-1000,800),(1100,800),20)
if 'box' in A: light(-2300,-150,300,500,(1,.9,.75),.4); go('s_box',(-2210,-190,190),(-2500,0,110),(800,800),30)
if 'arm' in A: lamps(); go('s_arm',(300,-900,700),(1500,-1700,100),(1100,700),20)
