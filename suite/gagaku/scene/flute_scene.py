import bpy, math, sys, random
from mathutils import Vector
INST=sys.argv[-5]; W=int(sys.argv[-4]); Hh=int(sys.argv[-3]); SAMP=int(sys.argv[-2]); MODE=sys.argv[-1]  # INST: ryuteki|komabue  MODE: beauty|ids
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
# ---------- the flute: lacquered bamboo bound with cherry bark, lying on a cradle stand
# ryūteki about 40 cm, 7 finger holes; komabue shorter and slimmer, 6 holes
L,R,NH={'ryuteki':(.40,.0068,7),'komabue':(.36,.0058,6),'hichiriki':(.18,.0088,7),'shakuhachi':(.545,.0145,4)}[INST]
FZ=.162   # height of the flute's axis
BARK,_,_=mat("bark",(.035,.016,.008),.3,coat=.8)
REDL,_,_=mat("redlac",(.32,.025,.015),.25,coat=.6)
BROC,b2,t2=mat("brocade",(.6,.42,.12),.45,metal=.6)
BODY,_,_=mat("body",(.05,.024,.012),.22,coat=1) if INST!='shakuhachi' else (bamboo("shakubody",.8),0,0)
FL=cyl(R,L,(0,0,FZ),BODY,64,rot=(0,math.pi/2,0)); FL.name="flute"
if INST=='shakuhachi':   # madake bamboo: slightly wider toward the root end (right)
    for v in FL.data.vertices:
        t=(v.co.z+L/2)/L; sc_=0.92+0.14*t; v.co.x*=sc_; v.co.y*=sc_
if INST=='hichiriki':   # the hichiriki widens toward the reed end
    for v in FL.data.vertices:
        t=(v.co.z+L/2)/L   # local z runs along the pipe; 0 = head (left after rotation)
        sc_=1.0+0.16*(1-t); v.co.x*=sc_; v.co.y*=sc_
hx0=-L/2  # head end (left)
if INST=='hichiriki':
    emb=hx0-.045   # the reed's tip stands in for the mouth hole
    holes=[hx0+.03+k*.0195 for k in range(NH)]
elif INST=='shakuhachi':
    emb=hx0+.006   # the blowing edge (utaguchi) at the top end
    holes=[hx0+L*.59+k*L*.068 for k in range(NH)]
else:
    emb=hx0+(.085 if INST=='ryuteki' else .075)
    holes=[hx0+L*(.43 if INST=='ryuteki' else .45)+k*(L*(.06 if INST=='ryuteki' else .062)) for k in range(NH)]
# cherry-bark bindings: fine bands everywhere except at the holes
xs=[hx0+.006+k*.0062 for k in range(int((L-.012)/.0062))]
if INST=='shakuhachi': xs=[]   # no bark: bare bamboo with its nodes
for x in xs:
    if INST=='hichiriki':
        if x<hx0+.014 or any(abs(x-h)<.0058 for h in holes): continue
        rr=R*(1.0+0.16*(1-(x-hx0)/L))
        cyl(rr*1.04,.0036,(x,0,FZ),BARK,40,rot=(0,math.pi/2,0)); continue
    if abs(x-emb)<.012 or any(abs(x-h)<.0085 for h in holes): continue
    cyl(R*1.045,.0036,(x,0,FZ),BARK,40,rot=(0,math.pi/2,0))
if INST=='shakuhachi':
    # nodes along the bamboo, the root end's bulge and root nubs, the horn utaguchi and a lacquered inside
    for f in (.12,.3,.47,.69,.86):
        x=hx0+L*f; rr=R*(0.92+0.14*f)
        cyl(rr*1.06,.007,(x,0,FZ),NODE,64,rot=(0,math.pi/2,0))
    bpy.ops.mesh.primitive_uv_sphere_add(radius=R*1.35,location=(L/2-.012,0,FZ),segments=48,ring_count=24)
    bulb=bpy.context.object; bulb.scale=(1.3,1,1); bulb.data.materials.append(BAM); bpy.ops.object.shade_smooth()
    random.seed(7)
    for k in range(26):
        a_=random.uniform(0,2*math.pi); x=L/2+random.uniform(-.026,.004)
        bpy.ops.mesh.primitive_uv_sphere_add(radius=.0016,location=(x,math.cos(a_)*R*1.55,FZ+math.sin(a_)*R*1.55),segments=10,ring_count=6)
        bpy.context.object.data.materials.append(NODE)
    HORN,_,_=mat("horn",(.03,.025,.02),.25,coat=.8)
    cyl(R*.62,.003,(hx0-.0012,0,FZ),REDL,40,rot=(0,math.pi/2,0))
elif INST!='hichiriki':
    # head: brocade-wrapped cap and a red lacquered end
    cyl(R*1.12,.03,(hx0+.015,0,FZ),BROC,48,rot=(0,math.pi/2,0))
    cyl(R*1.13,.003,(hx0+.0315,0,FZ),GOLDM,48,rot=(0,math.pi/2,0))
    cyl(R*1.13,.003,(hx0+.0005,0,FZ),GOLDM,48,rot=(0,math.pi/2,0))
else:
    # the reed (rōzetsu): a big flattened cane reed in the head, with its cane ring (seme) and a paper wrap
    REED,_,_=mat("reed",(.46,.32,.14),.5,coat=.2)
    rd=cyl(.0058,.058,(hx0-.026,0,FZ),REED,40,rot=(0,math.pi/2,0))
    for v in rd.data.vertices:
        t=(v.co.z+.029)/.058      # 0 at the tip (left), 1 where it enters the pipe
        flat=.32+.68*min(1,t*1.6); v.co.x*=flat   # local x is vertical here: the reed lies flat, wide face up
    cyl(.0062,.0035,(hx0-.036,0,FZ),BARK,40,rot=(0,math.pi/2,0))
    cyl(.0075,.012,(hx0+.002,0,FZ),REDL,40,rot=(0,math.pi/2,0))
cyl(R*.72,.002,(L/2+.0005,0,FZ),REDL,32,rot=(0,math.pi/2,0))
cyl(R*1.05,.006,(L/2-.003,0,FZ),BARK,40,rot=(0,math.pi/2,0))
# embouchure and finger holes (oval, on top, red lacquer inside)
def hole(x,rx,ry):
    rr=R*(1.0+0.16*(1-(x-hx0)/L)) if INST=='hichiriki' else R*(0.92+0.14*(x-hx0)/L) if INST=='shakuhachi' else R
    o=cyl(1,.004,(x,0,FZ+rr*.93),REDL,24); o.scale=(rx,ry,1); return o
if INST=='hichiriki':
    EMB=cyl(1,.004,(emb,0,FZ),REED,24,rot=(0,math.pi/2,0)); EMB.scale=(.0055,.0022,1)   # the reed's lips
elif INST=='shakuhachi':
    EMB=box(.012,.014,.004,(hx0+.006,0,FZ+R*.9),HORN); bevel(EMB,.0015)   # the horn insert on the blowing edge
else:
    EMB=hole(emb,.0052,.0042)
HO=[hole(h,.0041,.0037) if INST not in ('hichiriki','shakuhachi') else hole(h,.0036,.0034) if INST=='hichiriki' else hole(h,.0052,.0052) for h in holes]
# cradle stand
for x in ((-L*.32,L*.32) if INST not in ('hichiriki','shakuhachi') else (-L*.3,L*.36) if INST=='hichiriki' else (-L*.33,L*.25)):
    s_=box(.03,.05,.04,(x,0,.128),LAC);bevel(s_,.004)
    c_=cyl(.011,.05,(x,0,FZ-R-.006),CLO,32,rot=(math.pi/2,0,0))
pipes=HO+[rd if INST=='hichiriki' else EMB]   # ids: holes 1..NH, then the mouth hole (the whole reed on the hichiriki)
# ---------- stand, cloth, room
SL={'hichiriki':.62,'shakuhachi':1.3}.get(INST,1.0)
d=box(.5*SL,.15*SL,.1,(-.03*(SL<1),0,.05),LAC);bevel(d,.006)
for sx in (-1,1):
    for sy in (-1,1):
        box(.03,.03,.016,(sx*.235*SL-.03*(SL<1),sy*.06*SL,.104),GOLDM)
cl=box(.44*SL,.11*SL,.01,(-.03*(SL<1),0,.105),CLO);bevel(cl,.003)
bpy.ops.mesh.primitive_plane_add(size=12,location=(0,0,0));bpy.context.object.data.materials.append(FLR)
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
co.location=(0.0,-.5,.37);tgt=Vector((0.0,0,.15));cam.shift_x=.14;cam.shift_y=-.05
if INST=='hichiriki':
    tgt=Vector((-.03,0,.15)); co.location=tgt+(Vector((0.0,-.5,.37))-Vector((0,0,.15)))*.62
if INST=='shakuhachi':
    tgt=Vector((0.0,0,.15)); co.location=tgt+(Vector((0.0,-.5,.37))-Vector((0,0,.15)))*1.3
co.rotation_euler=(tgt-co.location).to_track_quat('-Z','Y').to_euler();cam.lens=30
cam.dof.use_dof=True;cam.dof.focus_distance=(tgt-co.location).length;cam.dof.aperture_fstop=4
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
r.filepath=f"//{INST}_{MODE}.png"
bpy.ops.render.render(write_still=True)
