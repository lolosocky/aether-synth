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
parts=[[],[]]
BRONZEB,b,t=mat("bronzebell",(.2,.16,.09),.4,metal=1)
n=t.nodes;nz=n.new("ShaderNodeTexNoise");nz.inputs["Scale"].default_value=18;nz.inputs["Detail"].default_value=8
cr=n.new("ShaderNodeValToRGB");e=cr.color_ramp.elements;e[0].color=(.12,.16,.12,1);e[1].color=(.36,.27,.14,1)
link(t,nz.outputs["Fac"],cr.inputs[0]);link(t,cr.outputs[0],b.inputs["Base Color"])
CUSH,_,_=mat("cushion",(.45,.05,.04),.7,sheen=.4)
ROPE,_,_=mat("rope",(.75,.62,.38),.8,sheen=.3)
# 1. bonsho hanging in its frame, the shumoku beam on ropes beside it
BX,BZ=.05,.72
bpy.ops.mesh.primitive_cylinder_add(vertices=96,radius=1,depth=1,location=(BX,.3,BZ)); bell=bpy.context.object
for v in bell.data.vertices:
    z=v.co.z+0.5   # 0 bottom .. 1 top
    r=.34*(1-0.12*z**2)
    v.co.x*=r; v.co.y*=r; v.co.z*=.8
bell.data.materials.append(BRONZEB); bpy.ops.object.shade_smooth()
bpy.ops.mesh.primitive_uv_sphere_add(radius=.3,segments=64,ring_count=32,location=(BX,.3,BZ+.4)); cap=bpy.context.object; cap.scale=(1,1,.35); cap.data.materials.append(BRONZEB); bpy.ops.object.shade_smooth()
# raised bands and nipples (chi) on the bell
for zz in (-.15,.1): 
    bpy.ops.mesh.primitive_torus_add(major_radius=.34*(1-0.12*((zz/0.8)+0.5)**2)+.005,minor_radius=.012,location=(BX,.3,BZ+zz),major_segments=96,minor_segments=10); tb=bpy.context.object; tb.data.materials.append(BRONZEB); parts[0].append(tb)
for row in range(3):
    for k in range(10):
        a=-math.pi/2+(k-4.5)*0.13; zz=.2+row*.05
        bpy.ops.mesh.primitive_uv_sphere_add(radius=.012,location=(BX+.325*math.cos(a),.3+.325*math.sin(a),BZ+zz)); nip=bpy.context.object; nip.data.materials.append(BRONZEB); parts[0].append(nip)
parts[0]+=[bell,cap]
for sx in (-1,1): box(.09,.09,1.6,(BX+sx*.62,.3,.8),VERM)
box(1.4,.12,.1,(BX,.3,1.42),VERM); box(1.5,.14,.05,(BX,.3,1.48),LAC)
cyl(.02,.18,(BX,.3,1.3),ROPE,10)
beam=cyl(.07,.7,(BX-.72,.0,BZ),WOOD,32,rot=(0,math.pi/2,0)); beam.location=(BX-.75,.3,BZ-.05)
for dx in (-.25,.25): cyl(.008,.6,(BX-.75+dx,.3,BZ+.25),ROPE,8)
# 2. rin: bowl on its cushion, front right, with the striker
RX,RY=-.3,-.42
bpy.ops.mesh.primitive_cube_add(location=(RX,RY,.05)); cu=bpy.context.object; cu.scale=(.13,.13,.05); cu.data.materials.append(CUSH); bevel(cu,.03,4)
bpy.ops.mesh.primitive_uv_sphere_add(radius=1,segments=64,ring_count=32,location=(RX,RY,.16)); rb=bpy.context.object
for v in rb.data.vertices:
    if v.co.z>0.55: v.co.z=0.55
rb.scale=(.11,.11,.09); rb.data.materials.append(BRONZE); bpy.ops.object.shade_smooth()
sol=rb.modifiers.new("s","SOLIDIFY"); sol.thickness=.04
parts[1]+=[rb]
cyl(.008,.2,(RX-.2,RY-.05,.02),WOOD,12,rot=(0,math.pi/2,math.radians(20)))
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
tgt=Vector((.05,0,.62)); co.location=(.2,-3.1,1.15); cam.shift_x=-.04; cam.shift_y=.0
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
r.filepath=f"//temple_{MODE}.png"
bpy.ops.render.render(write_still=True)
