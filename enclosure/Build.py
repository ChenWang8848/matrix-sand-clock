import bpy as b, math, bmesh
from pathlib import Path
from mathutils import Vector
out=Path(__file__).resolve().parent
s=b.context.scene
for o in list(s.objects): b.data.objects.remove(o,do_unlink=True)
s.unit_settings.system='METRIC'
s.unit_settings.scale_length=.001
s.unit_settings.length_unit='MILLIMETERS'
def group(n):
 global col
 col=b.data.collections.new(n);s.collection.children.link(col)
def mat(n,c):
 m=b.data.materials.new(n);m.diffuse_color=(*c,1);return m
iv=mat('Porcelain',(.78,.74,.62));dk=mat('Graphite',(.023,.035,.055));pcb=mat('PCB',(.01,.19,.24));orange=mat('Signal',(.99,.18,.025));silver=mat('Foil',(.52,.59,.63));led=mat('LED',(.105,.12,.14))
def obj(n,p,d,m=iv,r=0,round=False):
 if round:b.ops.mesh.primitive_cylinder_add(vertices=40,radius=d[0]/2,depth=d[1],rotation=(math.pi/2,0,0),location=p)
 else:b.ops.mesh.primitive_cube_add(size=1,location=p)
 a=b.context.object;a.name=n
 if not round:a.dimensions=d
 b.ops.object.transform_apply(location=False,rotation=True,scale=True)
 for c in list(a.users_collection):c.objects.unlink(a)
 col.objects.link(a);a.data.materials.append(m)
 if r:
  q=a.modifiers.new('R','BEVEL');q.width=r;q.segments=5;b.ops.object.modifier_apply(modifier=q.name)
 return a
def bool(a,t,op='DIFFERENCE'):
 b.context.view_layer.objects.active=a
 q=a.modifiers.new('cut','BOOLEAN');q.operation=op;q.object=t;b.ops.object.modifier_apply(modifier=q.name);b.data.objects.remove(t,do_unlink=True)
def cut(a,p,d,r=0):bool(a,obj('tool',p,d,iv,r,len(d)==2))
def add(a,p,d):bool(a,obj('tool',p,d,iv,0,len(d)==2),'UNION')
W,H=152,38
DX,DZ=76,45
group('01  Front')
f=obj('Face',(0,.5,0),(184,5,62),iv,1.4)
cut(f,(0,1,0),(W+.8,12,H+.6),.6)
for x in [-DX/2,DX/2]:
 for z in [-DZ/2,DZ/2]:
  add(f,(x,5.15,z),(2.6,4.7))
group('02  Body')
a=obj('Body',(0,31.5,0),(184,57,62),iv,2.5)
cut(a,(0,31,0),(180,66,58),1.5)
cut(a,(54,40,28),(26,26,3.8),.6)
cut(a,(91,54,0),(10,3.4,8),.8)
cut(a,(88.4,54,0),(6,5.6,10.8),.5)
group('03  Back')
h=obj('Back',(0,61.5,0),(184,3,62),mat("Slate",(.14,.18,.22)),1.4)
for x in [-85,85]:
 for z in [-24,24]:
  add(a,(x,31.5,z),(10.4,57))
  add(f,(x,8.4,z),(6.4,11.2))
  cut(f,(x,10,z),(2.1,12))
  cut(a,(x,31,z),(3.15,66))
  cut(a,(x,8,z),(7.1,13.2))
  cut(h,(x,61.5,z),(3.2,7))
  cut(h,(x,63,z),(6.4,3))
cut(h,(-12,61,0),(9.4,10,3.6),1.7)
cut(h,(-12,59.4,0),(12.2,6,5.8),.5)
cut(h,(6,61,0),(10,8,5),.6)
for i in [-1,0,1]:cut(h,(-83,61,i*3),(1.7,8))
for i in range(8):cut(h,(25+i*6,61,22),(2.2,8,9),1)
for z in [-17.25,17.25]:add(h,(-50,57,z),(51,6.4,2))
for z in [-16.5,16.5]:add(h,(60,55,z),(45,10.4,2))
add(h,(-12,52,-5),(18,16.4,2))
add(a,(4,38,-28),(25,22,2.4))
for x in [-4,12]:
 add(a,(x,33,-25.5),(4,4,3))
 b.ops.mesh.primitive_cylinder_add(vertices=36,radius=1.05,depth=7,location=(x,33,-26));bool(a,b.context.object)
for x in [-1,13]:add(h,(x,57.7,0),(1.4,5,8))
for z in [-3.5,3.5]:add(h,(6,57.7,z),(13,5,1.4))
from mathutils import Matrix
for part in [f,a,h]:
 bm=bmesh.new();bm.from_mesh(part.data);print(part.name,len(bm.faces),sum(not e.is_manifold for e in bm.edges),bm.calc_volume());bm.free()
 q=part.copy();q.data=part.data.copy();col.objects.link(q)
 q.data.transform(Matrix.Rotation((1 if part==f else -1)*math.pi/2,4,'X')@part.matrix_world)
 q.matrix_world=Matrix.Identity(4)
 q.data.transform(Matrix.Translation(-Vector([min(v.co[i] for v in q.data.vertices) for i in range(3)])))
 b.ops.object.select_all(action='DESELECT')
 q.select_set(True)
 b.ops.wm.stl_export(filepath=str(out/(part.name+'.stl')),export_selected_objects=True,use_scene_unit=False)
 b.data.objects.remove(q,do_unlink=True)
group('04  Display')
obj('LY PCB',(0,12.8,0),(W,1.6,H),pcb)
for x in [-DX/2,DX/2]:
 for z in [-DZ/2,DZ/2]:
  t=obj('Ear',(x,12.8,z),(8,1.6,8),pcb,.65);cut(t,(x,13,z),(3.2,5))
obj('6P provisional',(-71,18,0),(8,8.8,17),iv)
for k in range(4):obj('Tile',((k-1.5)*38,7.65,0),(37.95,8.7,38),dk,.35)
for i in range(32):
 for j in range(8):
  obj('Pixel',((i-15.5)*4.75,3.2,(j-3.5)*4.75),(3.65,.2),orange if j< [2,3,5,4,2,1,3,6,7,4,3,2,4,5,3,1,2,4,6,5,3,2,1,3,5,7,6,4,3,1,2,3][i] else led,0,True)
for item in list(col.objects):item.location.y-=5.4
group('05  Modules | estimates')
obj('Battery placeholder',(-50,54,0),(50,10,32),silver,2)
obj('NodeMCU',(60,51,0),(59,1.6,30),pcb)
obj('MicroUSB',(87.8,54,0),(7,4.4,8),silver,.6)
obj('ESP',(48,53.6,0),(16,3.6,16),silver)
obj('Antenna',(35,52.1,0),(8,.6,16),orange)
for z in [-12.7,12.7]:obj('Dupont',(62,40,z),(38,20,2.5),silver)
obj('TTP223',(54,40,29),(23,20,1.6),pcb)
obj('Touch mark',(54,40,31.06),(11,2,.12),orange)
imu=obj('MPU6050',(4,38,-23.2),(20,15,1.6),pcb)
for x in [-4,12]:cut(imu,(x,33,-23),(3.2,3.2,4))
obj('Power',(-12,52,-3),(11,16,2),pcb)
obj('Type C',(-12,58.8,0),(9,7,3.6),silver,.8)
obj('Switch reserved',(6,57.75,0),(12,4.5,5),orange)
obj('Slider',(4.5,62,0),(3,4,3),orange)
obj('MAX9814',(-83,52,-5),(13,1.6,23),pcb)
obj('Mic',(-83,56.4,0),(9.7,7.2),silver,0,True)
group('06  View')
b.ops.object.camera_add();cam=b.context.object;s.camera=cam;cam.data.type='ORTHO';cam.data.ortho_scale=230
s.render.engine='BLENDER_WORKBENCH';s.display.shading.color_type='MATERIAL';s.display.shading.show_cavity=True
s.render.resolution_x=1200;s.render.resolution_y=590;s.render.resolution_percentage=100
for n,p in [('rear',(-80,330,160)),('inside',(45,-370,145)),('front',(110,-370,145))]:
 cam.location=p;cam.rotation_euler=(Vector((0,31,0))-cam.location).to_track_quat('-Z','Y').to_euler()
 a.hide_render=f.hide_render=n=='inside'
 b.data.collections['04  Display'].hide_render=n=='inside'
 s.render.filepath=str(out/(n+'.png'));b.ops.render.render(write_still=True)
for area in b.context.screen.areas:
 if area.type=='VIEW_3D':
  v=area.spaces.active;v.shading.color_type='MATERIAL';v.overlay.show_overlays=False;v.region_3d.view_perspective='CAMERA'
b.ops.object.select_all(action='DESELECT')
b.context.preferences.filepaths.save_version=0
b.ops.wm.save_as_mainfile(filepath=str(out/'Matrix.blend'))
