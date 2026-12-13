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
# ---------- the shamisen: square body skin side up, a long fretless neck, three strings, the bachi beside it
KARIN,_,_=mat("karin",(.16,.06,.03),.25,coat=.9)                     # the hardwood frame and neck, lacquer-polished
SKIN,_,_=mat("skin",(.86,.83,.74),.55,sheen=.2)                       # the stretched skin
STR,_,_=mat("string",(.92,.86,.62),.35,sheen=.4)
IVORY,_,_=mat("ivory",(.88,.83,.7),.3,coat=.5)
TORT,_,_=mat("tortoise",(.25,.12,.04),.2,coat=.8)
BZ=.0
# the body (dō): a slightly rounded square frame with skin on top
DX,DY,DH=.205,.19,.09
d_=box(DX,DY,DH,(-.2,0,BZ+DH/2),KARIN); bevel(d_,.012,4)
sk=box(DX*.97,DY*.97,.002,(-.2,0,BZ+DH+.0005),SKIN); bevel(sk,.004,3)
# a small leather patch on the skin where the bachi lands
lp=box(.05,.07,.0008,(-.26,-.035,BZ+DH+.0018),TORT)
# the bridge (koma) on the skin
kb=box(.012,.05,.008,(-.27,0,BZ+DH+.005),IVORY); bevel(kb,.002)
# neck (sao) and pegbox (tenjin), bent back
NX0,NX1=-.1,.6
nk=box(NX1-NX0,.026,.024,((NX0+NX1)/2,0,BZ+DH-.012),KARIN); bevel(nk,.004)
tj=box(.15,.032,.026,(NX1+.065,0,BZ+DH-.03),KARIN); tj.rotation_euler=(0,math.radians(26),0); bevel(tj,.004)
for k,(sy,px) in enumerate(((-1,NX1+.04),(1,NX1+.075),(-1,NX1+.11))):
    cyl(.006,.075,(px,sy*.035,BZ+DH-.03-(px-NX1)*.45),IVORY,16,rot=(math.pi/2,0,0))
# strings: from the tail at the body's end over the bridge, along the neck to the pegbox
strings=[]
for i,sy in enumerate((.007,0,-.007)):
    x0,x1=-.3,NX1+.01; z0,z1=BZ+DH+.011,BZ+DH+.004
    L_=math.hypot(x1-x0,z1-z0); ang=math.atan2(z1-z0,x1-x0)
    s_=cyl(.0011-.0002*i,L_,((x0+x1)/2,sy,(z0+z1)/2),STR,10,rot=(0,math.pi/2-ang,0)); strings.append(s_)
cyl(.004,.03,(-.305,0,BZ+DH+.004),KARIN,12,rot=(math.pi/2,0,0))   # the tail knob the strings tie to
# the Tsugaru bachi: a small, thick plectrum with a tortoiseshell edge
bpy.ops.mesh.primitive_cube_add(location=(0,0,0)); bc=bpy.context.object
for v in bc.data.vertices:
    v.co.x*=.07; v.co.z*=.004
    v.co.y*=(.01 if v.co.x<0 else .03)
bc.location=(-.17,-.2,BZ+.005); bc.rotation_euler=(0,0,math.radians(-25)); bc.data.materials.append(IVORY); bevel(bc,.002)
tip=box(.008,.062,.007,(0,0,0),TORT); tip.location=(-.17+.07*math.cos(math.radians(-25)),-.2+.07*math.sin(math.radians(-25)),BZ+.005); tip.rotation_euler=(0,0,math.radians(-25))
RUG,_,_=mat("rug",(.16,.022,.016),.85,sheen=.4)
bpy.ops.mesh.primitive_plane_add(size=2.2,location=(0,0,.001));rug=bpy.context.object;rug.scale=(1.1,.8,1);rug.data.materials.append(RUG)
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
tgt=Vector((.1,-.02,.06)); co.location=(.5,-.98,.88); cam.shift_x=.245; cam.shift_y=-.02
co.rotation_euler=(tgt-co.location).to_track_quat("-Z","Y").to_euler();cam.lens=30
cam.dof.use_dof=True;cam.dof.focus_distance=(tgt-co.location).length;cam.dof.aperture_fstop=5.6
pipes=strings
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
            for i,pp in enumerate(pipes):
                if o==pp: k=i+1
            o.data.materials.clear();o.data.materials.append(mats[k])
    sc.cycles.samples=1;sc.cycles.use_denoising=False;cam.dof.use_dof=False;sc.cycles.filter_width=0.01
    sc.view_settings.view_transform='Standard';sc.view_settings.look='None'
    sc.display_settings.display_device='None' if False else sc.display_settings.display_device
    sc.sequencer_colorspace_settings.name='Non-Color'
    w.node_tree.nodes["Background"].inputs[0].default_value=(0,0,0,1)
    for l in [o for o in sc.objects if o.type=='LIGHT']: l.hide_render=True
r.filepath=f"//shamisen_{MODE}.png"
bpy.ops.render.render(write_still=True)
