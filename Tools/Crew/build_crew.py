"""Blender 5.1 background authoring script. Run from project root with --factory-startup."""
import bpy as b
import sys
from math import radians, pi, sin, cos
from pathlib import Path
from mathutils import Vector

out = Path(__file__).resolve().parents[2] / "Saved" / "ShiftCrew"
out.mkdir(parents=True, exist_ok=True)
parts = []
materials = {}

def part(bone, paint, xyz, size, radius=1, angle=(0,0,0), cylinder=False):
    if cylinder:
        b.ops.mesh.primitive_cylinder_add(vertices=24, radius=0.5, depth=1)
    else:
        b.ops.mesh.primitive_cube_add(size=1)
    obj = b.context.object
    obj.scale = size
    b.ops.object.transform_apply(location=False, rotation=False, scale=True)
    if radius:
        mod = obj.modifiers.new('Soft edges','BEVEL')
        mod.width = min(radius,min(size)*.48)
        mod.segments = 3 if radius<4 else 5
        b.ops.object.modifier_apply(modifier=mod.name)
    obj.location = xyz
    obj.rotation_euler = tuple(map(radians,angle))
    if paint not in materials:
        materials[paint]=b.data.materials.new(paint)
    obj.data.materials.append(materials[paint])
    group = obj.vertex_groups.new(name=bone)
    group.add(list(range(len(obj.data.vertices))),1,'REPLACE')
    parts.append(obj)

def disc(bone,paint,xyz,diameter,width,axis='X'):
    angle={'X':(0,90,0),'Y':(90,0,0),'Z':(0,0,0)}[axis]
    part(bone,paint,xyz,(diameter,diameter,width),.65,angle,True)

def model(robot):
    b.ops.wm.read_factory_settings(use_empty=True)
    materials.clear()
    parts.clear()
    scene=b.context.scene
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=30
    arm=b.data.armatures.new('Rig')
    rig=b.data.objects.new('Armature',arm)
    scene.collection.objects.link(rig)
    rig.select_set(True)
    b.context.view_layer.objects.active=rig
    b.ops.object.mode_set(mode='EDIT')
    def joint(name, parent, xyz):
        bone=arm.edit_bones.new(name)
        bone.head=xyz
        bone.tail=Vector(xyz)+Vector((0,5,0))
        if parent:
            bone.parent=arm.edit_bones[parent]
    joint('root',None,(0,0,0))
    joint('hips','root',(0,0,89))
    joint('torso','hips',(0,0,103))
    joint('helmet','torso',(0,0,151))
    for sign,s in ((-1,'r'),(1,'l')):
        hip=(16 if robot else 11)*sign
        shoulder=(37 if robot else 25)*sign
        joint('thigh_'+s,'hips',(0,hip,89))
        joint('shin_'+s,'thigh_'+s,(2,hip,49))
        joint('boot_'+s,'shin_'+s,(0,hip,10))
        joint('arm_'+s,'torso',(0,shoulder,139))
        joint('elbow_'+s,'arm_'+s,(0,shoulder,108))
        joint('hand_'+s,'elbow_'+s,(0,shoulder,81))
    b.ops.object.mode_set(mode='OBJECT')
    # Cross sections describe the suit in centimetres from the soles up.
    def shell(bone,paint,sections,sides=16):
        verts=[]
        faces=[]
        for z,x,y,rx,ry in sections:
            for i in range(sides):
                a=2*pi*i/sides
                verts.append((x+rx*cos(a),y+ry*sin(a),z))
        for j in range(len(sections)-1):
            for i in range(sides):
                a=j*sides+i
                k=j*sides+(i+1)%sides
                faces.append((a,k,k+sides,a+sides))
        faces += [tuple(reversed(range(sides))),tuple(range(len(verts)-sides,len(verts)))]
        data=b.data.meshes.new(bone)
        data.from_pydata(verts,[],faces)
        obj=b.data.objects.new(bone,data)
        scene.collection.objects.link(obj)
        for p in data.polygons:
            p.use_smooth=len(p.vertices)==4
        data.materials.append(materials.setdefault(paint,materials.get(paint) or b.data.materials.new(paint)))
        obj.vertex_groups.new(name=bone).add(list(range(len(verts))),1,'REPLACE')
        parts.append(obj)
    def tube(bone,paint,y,rings):
        shell(bone,paint,[(z,x,y,r,r*.95) for z,x,r in rings])
    dark='Carbon'
    cloth='Olive'
    plate='Iron'
    trim='Sand'
    shell('hips',dark,[(80,0,0,11,16),(87,0,0,15,21),(98,0,0,13,18),(105,0,0,12,17)])
    shell('torso',cloth,[(97,0,0,13,17),(106,0,0,14,18),(124,0,0,16,22),(138,0,0,16,24),(147,-1,0,13,19),(151,0,0,10,11)])
    part('hips',dark,(0,0,99),(30,41,7),2)
    disc('torso',dark,(0,0,151),19,16,'Z')
    if robot:
        part('torso',plate,(0,0,130),(39,58,42),4,(0,-9,0))
        part('torso',dark,(18,0,131),(10,41,29),3,(0,-9,0))
        for i in range(4):
            part('torso',plate,(23,0,121+i*4),(4,29,1.8),.3)
        part('helmet',dark,(9,0,159),(34,37,24),4)
        part('helmet',plate,(8,0,170),(40,42,7),1.2,(0,12,0))
        part('helmet','Alert',(27,0,160),(3,29,4),.7)
        part('helmet','Hot',(29,-6,160),(2,8,4),.3)
        for j in [-1,1]:
            part('torso',dark,(-18,j*19,147),(19,13,41),2,(0,-16,0))
            part('torso','Oxide',(-19,j*19,162),(20,14,6),.5,(0,-16,0))
    else:
        # Fitted shell, swept visor, ear seals and a folded collar.
        shell('helmet',dark,[(151,4,0,8,8),(157,3,0,12,10),(168,1,0,13,11),(175,0,0,10,9),(178,0,0,4,5)])
        shell('helmet','Helmet',[(160,-2,0,12,12),(165,0,0,15,13),(171,-1,0,14,12),(176,-2,0,11,10),(179,-2,0,5,5)])
        part('helmet','Smoke',(11,0,165),(10,21,8),3,(0,-15,0))
        part('helmet',dark,(-14,0,165),(3,16,5),1)
        part('helmet',trim,(-15.7,-3,165),(1,5,1.8),.2)
        shell('torso',dark,[(143,-2,0,14,14),(148,-2,0,15,15),(152,-2,0,14,14),(154,-2,0,13,13)])
        part('torso',dark,(-13,0,127),(12,34,37),3)
        part('torso',cloth,(-19,0,126),(6,30,31),2)
        for z in (115,120,125,130):
            part('torso',dark,(-22,0,z),(1.4,28,3),.3)
            for k in [-10,-5,0,5,10]:
                part('torso',cloth,(-23,k,z),(1,1,3),.2)
        part('torso','Oxide',(-22.5,0,137),(1,26,7),.3)
        part('torso',trim,(-23.1,0,137),(1,19,1.4),.1)
        part('torso',dark,(-20,-15,137),(9,7,22),1.5)
        part('torso',dark,(-20,-16,153),(1,1,24),.3,(0,-9,0))
        part('torso',plate,(-24,-15,141),(2,5,6),.3)
        part('hips',cloth,(-15,6,99),(9,19,12),2)
        for j in [-1,1]:
            part('torso',dark,(-5,15*j,144),(25,7,10),3,(0,-15,0))
            disc('helmet',dark,(-2,12*j,163),13,5,'Y')
            disc('helmet',cloth,(-2,14*j,163),10,3,'Y')
            part('hips',dark,(0,j*20,94),(15,6,16),1)
    for sign,s in ((-1,'r'),(1,'l')):
        hip=(16 if robot else 11)*sign
        y=(37 if robot else 25)*sign
        thigh,shin,boot='thigh_'+s,'shin_'+s,'boot_'+s
        upper,lower,hand='arm_'+s,'elbow_'+s,'hand_'+s
        tube(thigh,dark,hip,[(46,2,7),(52,2,8),(60,2,9),(74,1,11),(84,0,11),(93,0,9)])
        tube(shin,dark,hip,[(10,0,7),(24,-1,8),(37,-1,9),(44,0,8),(51,2,8)])
        part(shin,plate,(8,hip,47),(9,16,17),3,(0,10,0))
        part(boot,dark,(5,hip,7),(30,16,13),4)
        part(boot,'Rubber',(4,hip,2),(31,17,4),1)
        tube(boot,'Rubber',hip,[(7,0,8),(16,0,9),(21,0,8)])
        tube(upper,dark,y,[(103,0,7),(115,0,8),(130,0,10),(140,0,10),(145,0,8)])
        tube(lower,dark,y,[(78,0,6),(90,0,7),(101,0,9),(111,0,7)])
        part(hand,'Rubber',(0,y,77),(12,11,15),3)
        if robot:
            part(upper,plate,(0,y,137),(32,24,31),2,(sign*12,0,0))
            part(upper,'Oxide',(16,y,138),(3,22,9),.6,(sign*12,0,0))
            part(lower,plate,(0,y,94),(24,20,32),3)
            part(shin,plate,(6,hip,31),(17,18,28),2,(0,9,0))
            part(shin,'Oxide',(14,hip,36),(4,18,6),1)
        else:
            part(upper,cloth,(0,y,136),(19,16,22),5)
            part(upper,'Oxide',(0,y,130),(20,17,5),1.5)
            part(upper,dark,(0,y+sign*8,138),(11,2,7),.8)
            part(lower,cloth,(1,y,98),(17,16,17),4)
            part(lower,'Rubber',(0,y,86),(15,14,6),1.3)
            part(thigh,cloth,(1,hip+sign*9,71),(16,6,20),1.8)
            part(thigh,dark,(1,hip+sign*12,76),(16,3,6),1)
            for z in [55,63]:
                part(thigh,'Rubber',(1,hip,z),(19,18,3),1)
    b.ops.object.select_all(action='DESELECT')
    for obj in parts:
        obj.select_set(True)
    b.context.view_layer.objects.active=parts[0]
    b.ops.object.join()
    mesh=b.context.object
    mesh.name='Warden' if robot else 'Courier'
    b.ops.object.transform_apply(location=True,rotation=True,scale=True)
    mesh.parent=rig
    mesh.modifiers.new('Rig','ARMATURE').object=rig
    rig.select_set(True)
    return rig

def export(name,animated):
    b.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,
        object_types={'ARMATURE'} if animated else {'MESH','ARMATURE'},
        add_leaf_bones=False, mesh_smooth_type='FACE', bake_anim=animated, bake_anim_use_all_actions=False,
        bake_anim_use_nla_strips=False, bake_anim_simplify_factor=0,
        axis_forward='-Y',axis_up='Z',use_mesh_modifiers=True)

def stride(pose, side, sign, phase, direction, bob, distance, clearance):
    # Solve a two-link leg in the rig's rest space. Blender -Y is UE right.
    swing = max(0.0,sign*cos(phase))
    travel = distance*sign*sin(phase)
    lateral = -sin(direction)*travel
    # Keep the crossing foot clear of the opposite shin during a sidestep.
    lateral = sign*max(-6.5,sign*lateral)
    target = Vector((cos(direction)*travel,lateral,-79-bob+clearance*swing**2))
    upper, lower = Vector((2,0,-40)), Vector((-2,0,-39))
    axis = target.normalized()
    length = min(target.length,upper.length+lower.length-.05)
    pole = Vector((1,0,0))
    pole = (pole-axis*pole.dot(axis)).normalized()
    along = (upper.length_squared-lower.length_squared+length**2)/(2*length)
    knee = axis*along + pole*max(0,upper.length_squared-along**2)**.5
    first = upper.rotation_difference(knee)
    second = lower.rotation_difference(axis*length-knee)
    for joint, rotation in [('thigh_',first),('shin_',first.inverted()@second),('boot_',second.inverted())]:
        pose[joint+side].rotation_euler=rotation.to_euler('XYZ')

def clip(rig,robot,name,frames,heading=None):
    scene=b.context.scene
    scene.frame_start=1
    scene.frame_end=frames+1
    rig.animation_data_clear()
    for f in range(frames+1):
        scene.frame_set(f+1)
        t=f/frames
        phase=2*pi*t
        pose=rig.pose.bones
        def turn(bone,pitch=0,roll=0,yaw=0):
            item=pose[bone]
            item.rotation_mode='XYZ'
            item.rotation_euler=tuple(map(radians,(roll,-pitch,yaw)))
        for bone in pose:
            turn(bone.name)
            bone.location=(0,0,0)
        gait=name.split('_')[0]
        moving=gait in ['Walk','Run','Sprint','Pursue']
        fast=gait=='Sprint'
        lift=sin(pi*t)**2
        strike=min(1,t/.56)*max(0,1-(t-.59)/.3)
        lunge=max(0,1-abs(t-.61)/.13)
        kick=max(0,1-abs(t-.22)/.3)
        bob=sin(phase)*1.15
        lean=9 if robot else 11
        if moving:
            bob=(4 if fast else 3)*cos(phase*2)-3
            lean=18 if robot or fast else 10
        if heading is not None:
            distance,clearance={'Walk':(18,10),'Pursue':(26,17),'Run':(30,20),'Sprint':(36,26)}[gait]
            bob=-3-.5*(distance**2/79)*sin(phase)**2
            lean=10 if robot else 11
        if name=='Smash':
            lean+=38*lunge-18*strike
            bob-=11*lunge
        if name=='Stagger':
            lean-=22*lift
        if name=='Pulse':
            lean-=5*kick
        if name=='Service':
            lean+=10*lift
        pose['hips'].location.z=bob
        turn('torso',-lean,1.1*sin(phase),(4 if robot else 1.2)*sin(phase) if moving else 0)
        turn('helmet',lean*.75+sin(phase),0,2*sin(phase) if name=='Idle' else 0)
        for sign,s in ((-1,'r'),(1,'l')):
            wave=sign*sin(phase)
            thigh=5
            bend=9
            if moving:
                thigh=12+(49 if fast else 37)*wave
                bend=13+(66 if fast else 46)*max(0,sign*cos(phase))**2
            if name in ['Rise','Drop']:
                thigh=(54 if sign==1 else 21) if name=='Rise' else (18 if sign==1 else 44)
                bend=56+6*sin(phase)
            if name=='Smash':
                thigh+=25*lunge
                bend+=44*lunge
            turn('thigh_'+s,thigh,sign*3)
            turn('shin_'+s,-bend)
            turn('boot_'+s,bend-thigh)
            if heading is not None:
                stride(pose,s,sign,phase,radians(heading),bob,distance,clearance)
            upper=10-32*wave if moving else 9
            elbow=20
            roll=sign*9
            yaw=0
            if not robot:
                if s=='r':
                    upper=70+lean
                    elbow=24
                    roll=-7
                    yaw=-3
                    if name=='Pulse':
                        upper+=2*kick
                        elbow+=4*kick
                    if name=='Service':
                        upper-=38*lift
                        elbow+=65*lift
                        yaw+=27*lift
                else:
                    upper=68+lean
                    elbow=34
                    yaw=-48
                    roll=-6
                    if name=='Service':
                        upper-=20*lift
                        yaw+=21*lift
            if name=='Volley':
                upper=84+lean+6*kick
                elbow=15
                yaw=-sign*8
            if name=='Smash':
                upper+=148*strike-49*lunge
                elbow+=28*strike
                yaw=-sign*16*strike
            turn('arm_'+s,upper,roll,yaw)
            turn('elbow_'+s,elbow)
        for bone in pose:
            bone.keyframe_insert(data_path='rotation_euler',frame=f+1)
            bone.keyframe_insert(data_path='location',frame=f+1)
    export('AS_'+('Warden_' if robot else 'Courier_')+name,True)

for robot in [False,True]:
    rig=model(robot)
    if '--directions-only' in sys.argv:
        gaits={'Walk':25,'Pursue':21} if robot else {'Walk':29,'Run':19,'Sprint':16}
        for gait,frames in gaits.items():
            for i,label in enumerate(('F','FR','R','BR','B','BL','L','FL')):
                clip(rig,robot,gait+'_'+label,frames,45*i)
        continue
    export('SK_Sentry' if robot else 'SK_Operator',False)
    motions={'Idle':72,'Pursue':22,'Smash':35,'Stagger':10,'Volley':24} if robot else {
        'Idle':72,'Run':19,'Sprint':16,'Rise':15,'Drop':18,'Pulse':8,'Service':36}
    for name,frames in motions.items():
        clip(rig,robot,name,frames)
