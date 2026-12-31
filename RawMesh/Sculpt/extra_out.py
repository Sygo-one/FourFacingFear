from studio import *; import manor, props_out as P; from props_out import *; from manor_out import export
P.TEX.update(Brick='Brick',Concrete='Concrete',Wallpaper='Wallpaper'); clean()
for n,f in dict(ManorDoor=manor.mdoor,StudioCurtain=curtain).items(): o=build(n,f()); export(n,o); print('OUT',n,len(o.data.polygons),[m.name for m in o.data.materials],[round(x*100) for x in o.dimensions])
