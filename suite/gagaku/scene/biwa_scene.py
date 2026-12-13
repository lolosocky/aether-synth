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
# ---------- the biwa: pear-shaped body face up on the rug, four tall frets, four strings, the bachi beside it
import bmesh
SHITAN,_,_=mat("shitan",(.12,.045,.025),.28,coat=.9)                 # mulberry back and sides, lacquered
FACE,b,t=mat("face",(.42,.26,.13),.45,coat=.3)                         # paulownia face with its grain
n=t.nodes;tc=n.new("ShaderNodeTexCoord");wv=n.new("ShaderNodeTexWave");wv.inputs["Scale"].default_value=7;wv.inputs["Distortion"].default_value=4;wv.wave_type='BANDS'
mp=n.new("ShaderNodeMapping");mp.inputs["Scale"].default_value=(.5,8,1)
cr=n.new("ShaderNodeValToRGB");e=cr.color_ramp.elements;e[0].color=(.3,.18,.09,1);e[1].color=(.5,.32,.16,1)
link(t,tc.outputs["Object"],mp.inputs[0]);link(t,mp.outputs[0],wv.inputs[0]);link(t,wv.outputs["Fac"],cr.inputs[0]);link(t,cr.outputs[0],b.inputs["Base Color"])
LEATH,_,_=mat("bachimen",(.08,.03,.02),.5,coat=.3)
FRET,_,_=mat("fret",(.07,.035,.018),.65,coat=0)
STR,_,_=mat("string",(.88,.78,.5),.35,sheen=.4)
IVORY,_,_=mat("ivory",(.86,.8,.66),.3,coat=.5)
BZ=.02   # the face sits this high off the rug
# body: a flattened, pear-shaped dome; long axis along x, the neck end toward +x
bpy.ops.mesh.primitive_uv_sphere_add(radius=1,segments=96,ring_count=48,location=(0,0,0))
body=bpy.context.object
for v in body.data.vertices:
    x,y,z=v.co
    w=0.205*(1-0.42*max(0,x)**1.6)          # narrows toward the neck
    v.co.x=x*0.24; v.co.y=y*w; v.co.z=(z*0.045 if z<0 else z*0.006)
body.location=(-.08,0,BZ+.045); body.data.materials.append(SHITAN); bpy.ops.object.shade_smooth()
# the face: a thin plate on top of the body, same outline
bpy.ops.mesh.primitive_uv_sphere_add(radius=1,segments=96,ring_count=48,location=(0,0,0))
face=bpy.context.object
for v in face.data.vertices:
    x,y,z=v.co
    w=0.2*(1-0.42*max(0,x)**1.6)
    v.co.x=x*0.235; v.co.y=y*w; v.co.z=z*0.004
face.location=(-.08,0,BZ+.052); face.data.materials.append(FACE); bpy.ops.object.shade_smooth()
FT=BZ+.056    # face top
# the bachimen: the dark leather band where the bachi strikes, across the face
bm_=box(.075,.3,.002,(-.12,0,FT+.0005),LEATH); bm_.scale=(.075/2,.2*.75,.001)
# two crescent sound holes (hangetsu)
for sy in (-1,1):
    bpy.ops.mesh.primitive_torus_add(major_radius=.016,minor_radius=.0018,location=(.05,sy*.085,FT+.0012),major_segments=32,minor_segments=8)
    c_=bpy.context.object; c_.scale=(1,.55,.3); c_.data.materials.append(LEATH)
# tailpiece (fukuju) holding the strings, near the bottom of the face
tp=box(.028,.13,.014,(-.24,0,FT+.007),SHITAN); bevel(tp,.003)
# neck and the bent-back pegbox
NX0,NX1=.14,.47
nk=box(NX1-NX0,.044,.03,((NX0+NX1)/2,0,BZ+.04),SHITAN); bevel(nk,.004)
pb=box(.17,.042,.028,(NX1+.075,0,BZ+.022),SHITAN); pb.rotation_euler=(0,math.radians(32),0); bevel(pb,.004)
for k,sy in enumerate((-1,1,-1,1)):
    px=NX1+.035+(k//2)*.07
    cyl(.0055,.09,(px,sy*.045,BZ+.03-(k//2)*.035),SHITAN,16,rot=(math.pi/2,0,0))
# four tall frets on the neck, rising toward the body
for k in range(4):
    fx=NX0+.04+k*.075; fh=.026-.004*k
    fr_=box(.012,.05,fh,(fx,0,BZ+.055+fh/2),FRET); bevel(fr_,.002)
# strings: from the tailpiece over the frets to the pegbox
strings=[]
for i,sy in enumerate((.022,.0075,-.0075,-.022)):
    x0,x1=-.235,NX1+.005; z0,z1=FT+.014,BZ+.083
    L_=math.hypot(x1-x0,z1-z0); ang=math.atan2(z1-z0,x1-x0)
    s_=cyl(.0009-.00012*i,L_,((x0+x1)/2,sy*(1-0.25*((x0+x1)/2-x0)/L_),(z0+z1)/2),STR,10,rot=(0,math.pi/2-ang,0)); strings.append(s_)
# the bachi: a broad plectrum, wide end fanned out, lying beside the body
bpy.ops.mesh.primitive_cube_add(location=(0,0,0)); bc=bpy.context.object
for v in bc.data.vertices:
    v.co.x*=.11; v.co.z*=.0025
    v.co.y*=(.012 if v.co.x<0 else .055)
bc.location=(-.03,-.235,BZ+.004); bc.rotation_euler=(0,0,math.radians(-20)); bc.data.materials.append(IVORY); bevel(bc,.002)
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
tgt=Vector((.08,-.02,.05)); co.location=(.5,-.98,.88); cam.shift_x=.2; cam.shift_y=-.02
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
r.filepath=f"//biwa_{MODE}.png"
bpy.ops.render.render(write_still=True)
