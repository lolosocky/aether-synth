import bpy, math, sys, random
from mathutils import Vector
W=int(sys.argv[-4]); Hh=int(sys.argv[-3]); SAMP=int(sys.argv[-2]); MODE=sys.argv[-1]  # MODE: beauty|ids
random.seed(3)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
def mat(name,col,rough=.5,metal=0,coat=0,sheen=0):
    m=bpy.data.materials.new(name);m.use_nodes=True
    b=m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value=(*col,1);b.inputs["Roughness"].default_value=rough
    b.inputs["Metallic"].default_value=metal;b.inputs["Coat Weight"].default_value=coat
    b.inputs["Sheen Weight"].default_value=sheen
    return m,b,m.node_tree
def link(t,a,b): t.links.new(a,b)
def cyl(r,d,loc,m,verts=48,rot=(0,0,0)):
    bpy.ops.mesh.primitive_cylinder_add(vertices=verts,radius=r,depth=d,location=loc,rotation=rot)
    o=bpy.context.object;o.data.materials.append(m);bpy.ops.object.shade_smooth();return o
def box(sx,sy,sz,loc,m):
    bpy.ops.mesh.primitive_cube_add(location=loc);o=bpy.context.object;o.scale=(sx/2,sy/2,sz/2)
    o.data.materials.append(m);return o
def bevel(o,w=.003,s=3):
    md=o.modifiers.new("b","BEVEL");md.width=w;md.segments=s
# ---------- materials
def bamboo(name,tint=1.0):
    m,b,t=mat(name,(.5,.33,.15),.38,coat=.4)
    n=t.nodes;tc=n.new("ShaderNodeTexCoord");mp=n.new("ShaderNodeMapping");mp.inputs["Scale"].default_value=(60,60,4)
    nz=n.new("ShaderNodeTexNoise");nz.inputs["Scale"].default_value=6;nz.inputs["Detail"].default_value=8
    cr=n.new("ShaderNodeValToRGB");e=cr.color_ramp.elements
    e[0].color=(.22*tint,.13*tint,.05*tint,1);e[1].color=(.62*tint,.43*tint,.2*tint,1)
    link(t,tc.outputs["Object"],mp.inputs[0]);link(t,mp.outputs[0],nz.inputs[0]);link(t,nz.outputs["Fac"],cr.inputs[0]);link(t,cr.outputs[0],b.inputs["Base Color"])
    return m
BAM=bamboo("bamboo")
NODE,_,_=mat("node",(.18,.1,.04),.5,coat=.3)
SILV,_,_=mat("silver",(.85,.84,.8),.18,metal=1)
HOLE,_,_=mat("hole",(.01,.007,.005),.9)
# black lacquer with gold maki-e
LAC,b,t=mat("lacquer",(.012,.008,.006),.12,coat=1)
n=t.nodes;tc=n.new("ShaderNodeTexCoord");wv=n.new("ShaderNodeTexNoise");wv.inputs["Scale"].default_value=40;wv.inputs["Detail"].default_value=6
cr=n.new("ShaderNodeValToRGB");cr.color_ramp.elements[0].position=.68;cr.color_ramp.elements[1].position=.7
gold=n.new("ShaderNodeBsdfPrincipled");gold.inputs["Base Color"].default_value=(.9,.65,.25,1);gold.inputs["Metallic"].default_value=1;gold.inputs["Roughness"].default_value=.3
mx=n.new("ShaderNodeMixShader");out=n["Material Output"]
link(t,tc.outputs["Object"],wv.inputs[0]);link(t,wv.outputs["Fac"],cr.inputs[0]);link(t,cr.outputs[0],mx.inputs[0])
link(t,b.outputs[0],mx.inputs[1]);link(t,gold.outputs[0],mx.inputs[2]);link(t,mx.outputs[0],out.inputs[0])
# floor wood
FLR,b,t=mat("floor",(.3,.17,.08),.35,coat=.3)
n=t.nodes;tc=n.new("ShaderNodeTexCoord");br=n.new("ShaderNodeTexBrick");br.inputs["Scale"].default_value=1.2
br.inputs["Mortar Size"].default_value=.004;br.inputs["Color1"].default_value=(.34,.19,.09,1);br.inputs["Color2"].default_value=(.26,.14,.06,1);br.inputs["Mortar"].default_value=(.05,.03,.015,1)
br.offset=.5;br.squash=1;br.inputs["Brick Width"].default_value=1.6;br.inputs["Row Height"].default_value=.13
nz=n.new("ShaderNodeTexWave");nz.inputs["Scale"].default_value=3;nz.inputs["Distortion"].default_value=10;nz.wave_type='BANDS'
mp=n.new("ShaderNodeMapping");mp.inputs["Scale"].default_value=(.15,3,1)
mxc=n.new("ShaderNodeMix");mxc.data_type='RGBA';mxc.blend_type='MULTIPLY';mxc.inputs[0].default_value=.35
link(t,tc.outputs["Object"],br.inputs[0]);link(t,tc.outputs["Object"],mp.inputs[0]);link(t,mp.outputs[0],nz.inputs[0])
link(t,br.outputs["Color"],mxc.inputs[6]);link(t,nz.outputs["Color"],mxc.inputs[7]);link(t,mxc.outputs[2],b.inputs["Base Color"])
# brocade cloth
CLO,b,t=mat("cloth",(.35,.04,.03),.7,sheen=.15)
n=t.nodes;tc=n.new("ShaderNodeTexCoord");vo=n.new("ShaderNodeTexVoronoi");vo.inputs["Scale"].default_value=55;vo.feature='DISTANCE_TO_EDGE'
wv=n.new("ShaderNodeTexWave");wv.inputs["Scale"].default_value=70;wv.wave_type='RINGS';wv.inputs["Distortion"].default_value=2
cr=n.new("ShaderNodeValToRGB");e=cr.color_ramp.elements;e[0].position=0;e[0].color=(.55,.36,.1,1);e[1].position=1;e[1].color=(.22,.015,.012,1);ne=e.new(.035);ne.color=(.36,.03,.02,1)
cr2=n.new("ShaderNodeValToRGB");cr2.color_ramp.elements[0].position=.97;cr2.color_ramp.elements[0].color=(0,0,0,1);cr2.color_ramp.elements[1].position=.99
mxc=n.new("ShaderNodeMix");mxc.data_type='RGBA';mxc.inputs[7].default_value=(.75,.52,.18,1)
link(t,tc.outputs["Object"],vo.inputs[0]);link(t,vo.outputs["Distance"],cr.inputs[0]);link(t,tc.outputs["Object"],wv.inputs[0]);link(t,wv.outputs["Fac"],cr2.inputs[0])
link(t,cr.outputs[0],mxc.inputs[6]);link(t,cr2.outputs[0],mxc.inputs[0]);link(t,mxc.outputs[2],b.inputs["Base Color"])
VERM,_,_=mat("vermilion",(.55,.07,.03),.35,coat=.5)
WALL,_,_=mat("wall",(.09,.055,.03),.6)
SLAT,_,_=mat("slat",(.2,.12,.06),.45,coat=.2)
GOLDM,_,_=mat("goldm",(.85,.62,.25),.28,metal=1)
# ---------- the court drums: tsuridaiko in its ring frame, kakko on its stand, shōko hanging in its frame,
# san-no-tsuzumi and the shakubyōshi clappers on the rug
import bmesh
SKIN,b,t=mat("skin",(.78,.68,.5),.55,sheen=.2)
# painted mitsudomoe-like rings on the big drum's skin: gold and red bands
n=t.nodes;tc=n.new("ShaderNodeTexCoord");gr=n.new("ShaderNodeTexGradient");gr.gradient_type='SPHERICAL'
mp=n.new("ShaderNodeMapping");mp.inputs["Scale"].default_value=(3.3,3.3,3.3)
cr=n.new("ShaderNodeValToRGB");e=cr.color_ramp.elements;e[0].position=0;e[0].color=(.78,.68,.5,1);e[1].position=1;e[1].color=(.78,.68,.5,1)
for pos,col in ((.12,(.45,.05,.03,1)),(.16,(.78,.68,.5,1)),(.55,(.8,.58,.2,1)),(.6,(.78,.68,.5,1)),(.7,(.45,.05,.03,1)),(.74,(.78,.68,.5,1))):
    ee=e.new(pos);ee.color=col
link(t,tc.outputs["Object"],mp.inputs[0]);link(t,mp.outputs[0],gr.inputs[0]);link(t,gr.outputs["Fac"],cr.inputs[0]);link(t,cr.outputs[0],b.inputs["Base Color"])
PLAIN,_,_=mat("plainskin",(.8,.72,.55),.55,sheen=.2)
CORD,_,_=mat("cord",(.55,.06,.04),.6,sheen=.3)
BRONZE,_,_=mat("bronze",(.62,.42,.2),.25,metal=1)
WOOD,_,_=mat("wood",(.45,.3,.16),.4,coat=.3)
STICK,_,_=mat("stick",(.3,.18,.08),.4,coat=.3)
parts=[[],[],[],[],[]]
# 1. tsuridaiko: drum hung in a ring frame on a stand, skins facing the camera (axis along y)
TX,TZ=.22,.62
d1=cyl(.3,.2,(TX,.15,TZ),LAC,96,rot=(math.pi/2,0,0))
s1=cyl(.31,.012,(TX,.045,TZ),SKIN,96,rot=(math.pi/2,0,0)); s1b=cyl(.31,.012,(TX,.255,TZ),PLAIN,96,rot=(math.pi/2,0,0))
for k in range(36):   # tacks round the skin
    a=k/36*2*math.pi; cyl(.008,.01,(TX+.295*math.cos(a),.04,TZ+.295*math.sin(a)),GOLDM,12,rot=(math.pi/2,0,0))
parts[0]+= [d1,s1,s1b]
bpy.ops.mesh.primitive_torus_add(major_radius=.43,minor_radius=.025,location=(TX,.15,TZ),rotation=(math.pi/2,0,0),major_segments=96,minor_segments=16)
rg=bpy.context.object; rg.data.materials.append(VERM); bpy.ops.object.shade_smooth()
for k in range(12):   # spokes holding the drum in the ring
    a=k/12*2*math.pi; L_=.12
    sp=cyl(.008,L_,(TX+.365*math.cos(a),.15,TZ+.365*math.sin(a)),GOLDM,10,rot=(0,math.pi/2-a,0)); sp.rotation_euler=(0,-a+math.pi/2,0)
# flame finial on top
bpy.ops.mesh.primitive_cone_add(radius1=.07,depth=.2,location=(TX,.15,TZ+.54)); fl=bpy.context.object; fl.scale=(1,.25,1); fl.data.materials.append(GOLDM)
box(.05,.1,.5,(TX,.15,.18),VERM).modifiers.new("b","BEVEL").width=.01
box(.5,.32,.06,(TX,.15,.03),LAC)
# 2. kakko: barrel on a low stand, heads wider than the body, laced with cords
KX,KY,KZ=-.48,.0,.26
kb=cyl(.07,.3,(KX,KY,KZ),LAC,48,rot=(0,math.pi/2,0))
bpy.ops.mesh.primitive_uv_sphere_add(radius=1,segments=48,ring_count=24,location=(KX,KY,KZ)); bulge=bpy.context.object
bulge.scale=(.15,.082,.082); bulge.data.materials.append(LAC); bpy.ops.object.shade_smooth()
kh1=cyl(.105,.012,(KX-.155,KY,KZ),PLAIN,48,rot=(0,math.pi/2,0)); kh2=cyl(.105,.012,(KX+.155,KY,KZ),PLAIN,48,rot=(0,math.pi/2,0))
for k in range(10):
    a=k/10*2*math.pi
    y0,z0=KY+.1*math.cos(a),KZ+.1*math.sin(a); y1,z1=KY+.1*math.cos(a+math.pi/10),KZ+.1*math.sin(a+math.pi/10)
    L_=math.sqrt(.31**2+(y1-y0)**2+(z1-z0)**2)
    c_=cyl(.004,L_,(KX,(y0+y1)/2,(z0+z1)/2),CORD,8); c_.rotation_euler=(0,math.pi/2,0)
parts[1]+=[kb,bulge,kh1,kh2]
for sx in (-.1,.1): box(.03,.16,.16,(KX+sx,KY,.08),VERM)
box(.32,.2,.03,(KX,KY,.015),LAC)
for k,sy in enumerate((-.15,-.18)):
    st=cyl(.005,.34,(KX+.05*k,KY+sy,.02),STICK,10,rot=(0,math.pi/2,math.radians(8)))
# 3. shōko: bronze dish hanging in a round frame on a stand
SX,SZ=-.86,.42
bpy.ops.mesh.primitive_uv_sphere_add(radius=1,segments=48,ring_count=24,location=(SX,.12,SZ)); dish=bpy.context.object
for v in dish.data.vertices:
    if v.co.y<0: v.co.y*=0.35
dish.scale=(.085,.03,.085); dish.data.materials.append(BRONZE); bpy.ops.object.shade_smooth()
parts[2]+=[dish]
bpy.ops.mesh.primitive_torus_add(major_radius=.16,minor_radius=.014,location=(SX,.12,SZ),rotation=(math.pi/2,0,0),major_segments=64,minor_segments=12)
fr=bpy.context.object; fr.data.materials.append(LAC); bpy.ops.object.shade_smooth()
for a in (math.pi/4,3*math.pi/4): cyl(.004,.08,(SX+.12*math.cos(a),.12,SZ+.12*math.sin(a)),CORD,8)
box(.035,.06,.27,(SX,.12,.135),LAC); box(.24,.16,.03,(SX,.12,.015),LAC)
for k in range(2): cyl(.006,.26,(SX+.12+.03*k,-.08,.012),STICK,10,rot=(0,math.pi/2,math.radians(-30)))
# 4. san-no-tsuzumi: hourglass drum lying on the rug, laced heads
NX,NY,NZ=.02,-.34,.115
h1=cyl(.11,.014,(NX-.16,NY,NZ),PLAIN,48,rot=(0,math.pi/2,0)); h2=cyl(.11,.014,(NX+.16,NY,NZ),PLAIN,48,rot=(0,math.pi/2,0))
bpy.ops.mesh.primitive_cylinder_add(vertices=48,radius=1,depth=1,location=(NX,NY,NZ),rotation=(0,math.pi/2,0)); hg=bpy.context.object
bm=bmesh.new(); bm.from_mesh(hg.data)
for v in bm.verts: pass
bm.free()
hg.scale=(.075,.075,.3); hg.data.materials.append(LAC); bpy.ops.object.shade_smooth()
sd=hg.modifiers.new("t","SIMPLE_DEFORM"); sd.deform_method='TAPER'; sd.factor=0
waist=cyl(.035,.12,(NX,NY,NZ),LAC,32,rot=(0,math.pi/2,0))
for sx in (-1,1):
    bpy.ops.mesh.primitive_cone_add(radius1=.075,radius2=.035,depth=.09,location=(NX+sx*.1,NY,NZ),rotation=(0,sx*math.pi/2*-1+math.pi if sx>0 else math.pi/2,0)); cn=bpy.context.object; cn.data.materials.append(LAC); bpy.ops.object.shade_smooth(); parts[3].append(cn)
bpy.data.objects.remove(hg)
for k in range(8):
    a=k/8*2*math.pi
    y0,z0=NY+.1*math.cos(a),NZ+.1*math.sin(a)
    c_=cyl(.0035,.33,(NX,y0,z0),CORD,8,rot=(0,math.pi/2,0))
parts[3]+=[h1,h2,waist]
# 5. shakubyōshi: two flat wooden clappers on the rug
CX,CY=-.5,-.34
for k in range(2):
    c_=box(.36,.03,.012,(CX+.02*k,CY+.05*k,.008+.012*k),WOOD); c_.rotation_euler=(0,0,math.radians(10+6*k)); bevel(c_,.003); parts[4].append(c_)
RUG,_,_=mat("rug",(.16,.022,.016),.85,sheen=.4)
bpy.ops.mesh.primitive_plane_add(size=2.2,location=(0,-.05,.001));rug=bpy.context.object;rug.scale=(1.0,.45,1);rug.data.materials.append(RUG)
bpy.ops.mesh.primitive_plane_add(size=12,location=(0,1.6,3),rotation=(math.pi/2,0,0));bpy.context.object.data.materials.append(WALL)
for k in range(-30,31):
    box(.05,.03,3.2,(k*.09,1.58,1.6),SLAT)
for sx in (-1.15,1.15):
    cyl(.09,3.2,(sx,1.2,1.6),VERM,48)
    cyl(.12,.12,(sx,1.2,.06),LAC,48)
box(2.6,.06,.12,(0,1.2,1.15),VERM)
box(2.6,.05,.04,(0,1.17,1.22),GOLDM)
# ---------- camera & light
cam=bpy.data.cameras.new("c");co=bpy.data.objects.new("c",cam);sc.collection.objects.link(co);sc.camera=co
tgt=Vector((-.12,0,.46)); co.location=(.15,-2.75,1.35); cam.shift_x=.02; cam.shift_y=.02
co.rotation_euler=(tgt-co.location).to_track_quat("-Z","Y").to_euler();cam.lens=27
cam.dof.use_dof=True;cam.dof.focus_distance=(tgt-co.location).length;cam.dof.aperture_fstop=5.6
def area(loc,energy,size,col,tg=(0,0,.3)):
    l=bpy.data.lights.new("a",'AREA');l.energy=energy;l.size=size;l.color=col
    o=bpy.data.objects.new("a",l);sc.collection.objects.link(o);o.location=loc
    o.rotation_euler=(Vector(tg)-Vector(loc)).to_track_quat('-Z','Y').to_euler()
area((-.9,-.8,1.2),14,.9,(1,.82,.6))
area((.9,-.5,.7),3,.8,(1,.9,.8))
area((.2,.7,.9),9,.5,(1,.75,.45))
area((0,0,2.6),20,2.5,(1,.85,.65),(0,.8,0))
w=bpy.data.worlds.new("w");sc.world=w;w.use_nodes=True;w.node_tree.nodes["Background"].inputs[0].default_value=(.02,.012,.008,1)
r=sc.render;r.engine='CYCLES';r.resolution_x=W;r.resolution_y=Hh;r.resolution_percentage=100
sc.cycles.samples=SAMP;sc.cycles.use_denoising=True;sc.cycles.device='CPU'
sc.view_settings.view_transform='AgX';sc.view_settings.look='AgX - Medium High Contrast'
if MODE=='ids':
    mats=[]
    for k in range(18):
        mm=bpy.data.materials.new(f"id{k}");mm.use_nodes=True;nt=mm.node_tree;nt.nodes.remove(nt.nodes["Principled BSDF"])
        em=nt.nodes.new("ShaderNodeEmission");v=(k*12)/255.0;em.inputs[0].default_value=(v,v,v,1);em.inputs[1].default_value=1
        nt.links.new(em.outputs[0],nt.nodes["Material Output"].inputs[0]);mats.append(mm)
    for o in sc.objects:
        if o.type=='MESH':
            k=0
            for i,grp in enumerate(parts):
                if o in grp: k=i+1
            o.data.materials.clear();o.data.materials.append(mats[k])
    sc.cycles.samples=1;sc.cycles.use_denoising=False;cam.dof.use_dof=False;sc.cycles.filter_width=0.01
    sc.view_settings.view_transform='Standard';sc.view_settings.look='None'
    sc.display_settings.display_device='None' if False else sc.display_settings.display_device
    sc.sequencer_colorspace_settings.name='Non-Color'
    w.node_tree.nodes["Background"].inputs[0].default_value=(0,0,0,1)
    for l in [o for o in sc.objects if o.type=='LIGHT']: l.hide_render=True
r.filepath=f"//drums_{MODE}.png"
bpy.ops.render.render(write_still=True)
