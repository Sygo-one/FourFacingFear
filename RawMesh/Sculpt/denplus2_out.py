from denplus2 import *; import props_out as P
from props_out import *; from manor_out import quad,export; import mathutils
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper')
clean(); O={}
for n,f in dict(BoarTable=table2,CactusPot=pot,Cactus=cactus).items(): o=build(n,f()); O[n]=o; export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials])
w=bpy.data.materials.new('DenSigns'); w.use_nodes=True; t=w.node_tree; c=t.nodes.new('ShaderNodeTexImage'); c.image=bpy.data.images.load('/root/m/out/T_DenSigns.png'); b=next(x for x in t.nodes if x.type=='BSDF_PRINCIPLED'); t.links.new(c.outputs[0],b.inputs['Base Color']); t.links.new(c.outputs[0],b.inputs['Emission Color']); b.inputs['Emission Strength'].default_value=.6
for i,(n,*_) in enumerate(SG):
    o=build('Sign'+n,board()); u0=i%2/2; v1=1-(i//2)*170/1024; uv=(u0+.001,v1-169/1024,u0+.499,v1-1/1024); a=quad('A'+n,98,32.5,uv,'DenSigns',3.3); q=quad('B'+n,98,32.5,uv,'DenSigns',3.3); q.data.transform(mathutils.Matrix.Rotation(math.pi,4,'Z'))
    bpy.ops.object.select_all(action='DESELECT'); [x.select_set(True) for x in(o,a,q)]; bpy.context.view_layer.objects.active=o; bpy.ops.object.join(); O[n]=o; export('Sign'+n,o); print('OUT',o.name,[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
for o in O.values(): o.hide_render=False
O['BoarTable'].location=(0,0,0); O['CactusPot'].location=O['Cactus'].location=(-.14,-.56,.85); O['Cactus'].location.z+=.15
for i,n in enumerate(('ArmWrestling','BeerDuel','WayOut','Television')): O[n].location=(.2,(-.0,1.05,-1.3,2.3)[i],2.1)
for n in('Blackjack','Roulette','Dishes'): O[n].hide_render=True
for loc,e in(((-3,1,4),260),((-3,-4,4),160)): l=bpy.data.objects.new('L',bpy.data.lights.new('L','AREA')); l.data.energy=e; l.data.size=2; l.location=loc; l.rotation_euler=(mathutils.Vector((0,0,.8))-l.location).to_track_quat('-Z','Y').to_euler(); bpy.context.collection.objects.link(l)
s=bpy.context.scene; s.render.engine='CYCLES'; s.cycles.samples=24; s.cycles.use_denoising=True; s.render.resolution_x,s.render.resolution_y=1300,800
c=bpy.data.objects.new('c',bpy.data.cameras.new('c')); s.collection.objects.link(c); s.camera=c
def v(p,q,lens,f): c.data.lens=lens; c.location=p; c.rotation_euler=(mathutils.Vector(q)-c.location).to_track_quat('-Z','Y').to_euler(); s.render.filepath=f; bpy.ops.render.render(write_still=True)
v((-3.6,.3,2.0),(0,.3,1.4),24,'/tmp/a/t1.png'); v((-.85,-.03,1.62),(0,-.25,1.1),20,'/tmp/a/t2.png')
