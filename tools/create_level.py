
# GameTest map v1.3 - every place individually designed.
# LAYOUT PLAN (cm, ground 400x400m, roads cross at 0,0):
#  Village center / spawn plaza (0,0) - vehicles + loot crates
#  Bazaar row: shops along east road north side (x 1500..6500, y 900)
#  Mosque + minaret: (-2600, 5200) white hall, green dome, minaret
#  Houses: two streets of compounds west + south, interiors enterable
#  Water tower: (3500, 6500) landmark NE
#  Fields: crop rows SE quadrant (x>5000, y<-5000), irrigation channel
#  River strip + bridge: far north (y=15000)
#  Hills ring boundary, rocks, palm + shade trees, grass tufts
import unreal, math, os, random, struct, zlib

LEVEL = "/Game/Maps/TestMap"
print("CREATE_LEVEL_START")
random.seed(786)
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()
if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
    unreal.EditorAssetLibrary.delete_asset(LEVEL)
print("new_level:", level_sub.new_level(LEVEL))

# ---------- procedural textures (generated PNGs, no external assets) ----------
def write_png(path, size, pixel_fn):
    raw = b""
    for y in range(size):
        raw += b"\x00"
        for x in range(size):
            r, g, b = pixel_fn(x, y, size)
            raw += bytes((max(0,min(255,int(r))), max(0,min(255,int(g))), max(0,min(255,int(b)))))
    def chunk(tag, data):
        c = struct.pack(">I", len(data)) + tag + data
        return c + struct.pack(">I", zlib.crc32(tag + data) & 0xffffffff)
    png = b"\x89PNG\r\n\x1a\n"
    png += chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 2, 0, 0, 0))
    png += chunk(b"IDAT", zlib.compress(raw, 6))
    png += chunk(b"IEND", b"")
    with open(path, "wb") as f:
        f.write(png)

def noise(x, y, s, seed=0):
    v = math.sin((x+seed*37)*12.9898 + (y+seed*91)*78.233) * 43758.5453
    return v - math.floor(v)

TEXDIR = "/work/GameTest/Saved/GenTex"
os.makedirs(TEXDIR, exist_ok=True)
TEXTURES = {
    "sand":   lambda x,y,s: (196+noise(x,y,s,1)*36, 164+noise(x,y,s,2)*30, 112+noise(x,y,s,3)*24),
    "grass":  lambda x,y,s: (52+noise(x,y,s,4)*36, 112+noise(x,y,s,5)*52, 38+noise(x,y,s,6)*26),
    "asphalt":lambda x,y,s: (52+noise(x,y,s,7)*22, 52+noise(x,y,s,8)*22, 56+noise(x,y,s,9)*22),
    "brick":  lambda x,y,s: (150,74,52) if ((y//16)%2==0 and (x+ (32 if (y//32)%2 else 0))%64<3) or y%16<2 else (168+noise(x,y,s,10)*30, 92+noise(x,y,s,11)*22, 64+noise(x,y,s,12)*18),
    "plaster":lambda x,y,s: (214+noise(x,y,s,13)*22, 196+noise(x,y,s,14)*20, 164+noise(x,y,s,15)*18),
    "concrete":lambda x,y,s: (158+noise(x,y,s,16)*26, 156+noise(x,y,s,17)*26, 148+noise(x,y,s,18)*24),
    "wood":   lambda x,y,s: (128+math.sin(y*0.55)*26+noise(x,y,s,19)*16, 82+math.sin(y*0.55)*18, 44),
    "leaf":   lambda x,y,s: (38+noise(x,y,s,20)*40, 104+noise(x,y,s,21)*58, 34+noise(x,y,s,22)*30),
    "bark":   lambda x,y,s: (96+math.sin(x*0.9)*30, 64+math.sin(x*0.9)*20, 38),
    "roof":   lambda x,y,s: (112+noise(x,y,s,23)*24, 92+noise(x,y,s,24)*20, 76+noise(x,y,s,25)*16),
    "water":  lambda x,y,s: (36+math.sin((x+y)*0.22)*18, 96+math.sin(x*0.3)*22, 148+math.sin(y*0.26)*26),
}
tex_assets = {}
for name, fn in TEXTURES.items():
    try:
        png = os.path.join(TEXDIR, name + ".png")
        write_png(png, 256, fn)
        task = unreal.AssetImportTask()
        task.set_editor_property("filename", png)
        task.set_editor_property("destination_path", "/Game/Textures")
        task.set_editor_property("destination_name", "T_" + name)
        task.set_editor_property("replace_existing", True)
        task.set_editor_property("automated", True)
        task.set_editor_property("save", True)
        asset_tools.import_asset_tasks([task])
        tex = unreal.EditorAssetLibrary.load_asset("/Game/Textures/T_" + name)
        if tex:
            tex.set_editor_property("srgb", True)
            tex_assets[name] = tex
            print("TEXTURE_OK", name)
        else:
            print("TEXTURE_MISSING", name)
    except Exception as e:
        print("TEXTURE_FAIL", name, e)

def make_material(name, r, g, b, roughness=0.85, tex_name=None, uv_scale=1.0):
    path = "/Game/Materials/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = asset_tools.create_asset(name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    tex = tex_assets.get(tex_name) if tex_name else None
    if tex:
        try:
            coord = unreal.MaterialEditingLibrary.create_material_expression(
                mat, unreal.MaterialExpressionTextureCoordinate, -600, 0)
            coord.set_editor_property("u_tiling", uv_scale)
            coord.set_editor_property("v_tiling", uv_scale)
            sample = unreal.MaterialEditingLibrary.create_material_expression(
                mat, unreal.MaterialExpressionTextureSample, -350, 0)
            sample.set_editor_property("texture", tex)
            unreal.MaterialEditingLibrary.connect_material_expressions(coord, "", sample, "UVs")
            unreal.MaterialEditingLibrary.connect_material_property(
                sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        except Exception as e:
            print("MAT_TEX_FAIL", name, e)
            tex = None
    if not tex:
        expr = unreal.MaterialEditingLibrary.create_material_expression(
            mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
        expr.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
        unreal.MaterialEditingLibrary.connect_material_property(
            expr, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -300, 220)
    rough.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    return mat

MAT = {
    "sand": make_material("M_Sand", .34,.26,.16, .95, "sand", 60),
    "grass": make_material("M_Grass", .07,.20,.045, .95, "grass", 24),
    "asphalt": make_material("M_Asphalt", .03,.03,.035, .95, "asphalt", 30),
    "brick": make_material("M_Brick", .32,.16,.10, .9, "brick", 3),
    "plaster": make_material("M_Plaster", .55,.48,.36, .9, "plaster", 2),
    "plaster2": make_material("M_Plaster2", .48,.40,.30, .9, "plaster", 2),
    "concrete": make_material("M_Concrete", .30,.29,.27, .9, "concrete", 2),
    "wood": make_material("M_Wood", .30,.16,.07, .85, "wood", 1),
    "leaf": make_material("M_Leaf", .045,.165,.035, .9, "leaf", 2),
    "trunk": make_material("M_Trunk", .15,.085,.045, .95, "bark", 1),
    "roof": make_material("M_Roof", .20,.16,.12, .9, "roof", 3),
    "water": make_material("M_Water", .05,.18,.30, .25, "water", 8),
    "black": make_material("M_Black", .04,.04,.045, .7),
    "white": make_material("M_White", .72,.72,.70, .6),
    "glass": make_material("M_Glass", .05,.10,.14, .15),
    "door": make_material("M_Door", .16,.08,.04, .8, "wood", 1),
    "tan": make_material("M_Tan", .55,.45,.30, .7),
    "red": make_material("M_Red", .55,.05,.05, .5),
    "green": make_material("M_Green", .05,.35,.18, .6),
    "blue": make_material("M_Blue", .06,.20,.55, .6),
    "orange": make_material("M_Orange", .85,.38,.06, .6),
    "chrome": make_material("M_Chrome", .75,.78,.80, .25),
    "rock": make_material("M_Rock", .24,.23,.22, .95, "concrete", 1),
    "seat": make_material("M_Seat", .06,.06,.07, .9),
}

def spawn(cls, x, y, z, yaw=0.0):
    return actor_sub.spawn_actor_from_class(cls, unreal.Vector(x,y,z),
        unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))

cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
cylinder = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cylinder")
sphere = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Sphere")
cone = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cone")

def box(x,y,z,sx,sy,sz,yaw=0.0,mesh=None,mat=None,pitch=0.0,roll=0.0,label=None):
    a = spawn(unreal.StaticMeshActor, x, y, z, yaw)
    if pitch or roll:
        a.set_actor_rotation(unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), False)
    c = a.get_editor_property("static_mesh_component")
    c.set_editor_property("static_mesh", mesh or cube)
    if mat: c.set_material(0, MAT[mat])
    a.set_actor_scale3d(unreal.Vector(sx,sy,sz))
    if label:
        try: a.set_actor_label(label)
        except Exception: pass
    return a

# ---------- ground, roads, plaza ----------
box(0,0,-50,400,400,1,mat="sand",label="Ground")
box(0,0,2,380,7,0.04,mat="asphalt",label="RoadEW")
box(0,0,2,7,380,0.04,mat="asphalt",label="RoadNS")
box(0,0,3,26,26,0.05,mat="concrete",label="SpawnPlaza")
for d in range(-18200,18201,1400):
    if abs(d) < 1500: continue
    box(d,0,6,3.0,0.25,0.04,mat="white"); box(0,d,6,0.25,3.0,0.04,mat="white")
# side streets
box(-6500,-3500,2,120,5,0.04,mat="asphalt"); box(6500,3500,2,120,5,0.04,mat="asphalt")

# grass patches + tufts
for x,y,sx,sy in [(1800,1400,14,9),(-1600,1800,11,8),(2400,-1600,12,10),(-2200,-1500,15,9),
    (5200,900,10,7),(-5400,-900,12,8),(900,5600,9,13),(-1100,-5800,10,12),
    (7600,4200,16,11),(-8200,5200,14,10),(8400,-3200,13,9),(-7600,-4200,15,12)]:
    box(x,y,3,sx,sy,0.06,mat="grass")
for i in range(140):
    x = random.uniform(-15000,15000); y = random.uniform(-15000,15000)
    if abs(x) < 600 or abs(y) < 600: continue
    s = random.uniform(0.5,1.1)
    box(x,y,28*s,s,s,0.55*s,mesh=cone,mat="leaf")

# ---------- houses with interiors ----------
def house(cx, cy, w, d, h, mat, label):
    t = 0.25  # wall thickness m
    # floor + roof slab + parapet
    box(cx,cy,10,w,d,0.2,mat="concrete",label=label+"Floor")
    box(cx,cy,h*100+15,w+0.5,d+0.5,0.3,mat="roof",label=label+"Roof")
    for dx,dy,sx,sy in [(0,-d/2,w,0.18),(0,d/2,w,0.18),(-w/2,0,0.18,d),(w/2,0,0.18,d)]:
        box(cx+dx*100,cy+dy*100,h*100+55,sx,sy,0.55,mat=mat)
    # back + side walls solid
    box(cx,cy+d*50,h*50,w,t,h,mat=mat)
    box(cx-w*50,cy,h*50,t,d,h,mat=mat)
    box(cx+w*50,cy,h*50,t,d,h,mat=mat)
    # front wall with door gap (1.4m) + two window holes (lintel+sill)
    fy = cy-d*50
    seg = (w-1.4)/2
    box(cx-(0.7+seg/2)*100,fy,h*50,seg,t,h,mat=mat)
    box(cx+(0.7+seg/2)*100,fy,h*50,seg,t,h,mat=mat)
    box(cx,fy,255,1.4,t,h-2.55,mat=mat)  # lintel above door
    # door leaf open + frame
    box(cx-85,fy-55,115,1.25,0.08,2.3,yaw=55,mat="door")
    box(cx-72,fy,120,0.12,0.34,2.4,mat="wood"); box(cx+72,fy,120,0.12,0.34,2.4,mat="wood")
    # windows: frame + glass + bars on front segments
    for wx in (cx-(0.7+seg/2)*100, cx+(0.7+seg/2)*100):
        box(wx,fy-14,190,1.5,0.10,1.4,mat="glass")
        box(wx,fy-18,262,1.7,0.10,0.12,mat="wood"); box(wx,fy-18,118,1.7,0.10,0.12,mat="wood")
        for bx in (-45,0,45):
            box(wx+bx,fy-20,190,0.05,0.05,1.4,mat="black")
    # interior: table, crates, bed, shelf
    box(cx-w*22,cy+d*20,55,1.8,0.9,0.12,mat="wood")
    for dx,dy in [(-75,-32),(-75,32),(75,-32),(75,32)]:
        box(cx-w*22+dx,cy+d*20+dy,27,0.09,0.09,0.55,mat="wood")
    box(cx+w*28,cy+d*24,40,1.1,1.1,0.8,mat="tan")
    box(cx+w*28,cy-d*18,32,2.1,1.0,0.35,mat="blue")
    box(cx-w*38,cy-d*10,110,0.35,1.8,2.2,mat="wood")
    # compound wall front with gate gap + pillars
    gy = cy-(d/2+3.2)*100
    box(cx-(w/4+1.1)*100,gy,75,w/2-1.0,0.18,1.5,mat="brick")
    box(cx+(w/4+1.1)*100,gy,75,w/2-1.0,0.18,1.5,mat="brick")
    box(cx-115,gy,95,0.35,0.35,1.9,mat="concrete"); box(cx+115,gy,95,0.35,0.35,1.9,mat="concrete")
    box(cx-115,gy,198,0.5,0.5,0.16,mat="concrete"); box(cx+115,gy,198,0.5,0.5,0.16,mat="concrete")

houses = [
    (-5200,-2200,11,9,3.4,"plaster","HouseW1"), (-8200,-2200,12,10,3.6,"brick","HouseW2"),
    (-5200,-5200,10,9,3.2,"plaster2","HouseW3"), (-8600,-5400,13,10,3.8,"plaster","HouseW4"),
    (2400,-4200,11,9,3.4,"brick","HouseS1"), (5800,-4400,12,10,3.6,"plaster","HouseS2"),
    (-2600,8600,11,9,3.4,"plaster2","HouseN1"), (1800,9200,12,10,3.6,"brick","HouseN2"),
    (9800,2400,11,9,3.4,"plaster","HouseE1"), (-10800,1800,12,10,3.6,"plaster","HouseW5"),
]
for cx,cy,w,d,h,m,lab in houses:
    house(cx,cy,w,d,h,m,lab)

# ---------- bazaar row (east road, north side) ----------
shop_colors = ["red","blue","green","orange","blue","red"]
for i in range(6):
    x = 2200 + i*1150; y = 1150; c = shop_colors[i]
    box(x,y,180,9,7,3.6,mat="plaster",label="Shop%d"%i)
    box(x,y,375,9.6,7.6,0.3,mat="roof")
    box(x,y-360,150,6.4,0.14,2.6,mat="glass")            # shopfront glass
    box(x,y-395,305,7.6,1.5,0.10,pitch=-16,mat=c)        # awning
    box(x,y-372,338,7.0,0.12,0.62,mat=c)                 # sign board
    box(x-320,y-430,55,1.0,0.8,1.1,mat="tan")            # crates outside
    box(x+320,y-430,40,0.8,0.8,0.8,mat="wood")
    box(x,y-520,45,0.14,0.14,0.9,mat="black")            # sign pole

# ---------- mosque + minaret ----------
mx,my = -2600,5200
box(mx,my,10,16,12,0.2,mat="concrete",label="MosqueFloor")
box(mx,my+600,210,16,0.3,4.2,mat="white"); box(mx-800,my,210,0.3,12,4.2,mat="white")
box(mx+800,my,210,0.3,12,4.2,mat="white")
box(mx-460,my-600,210,6.8,0.3,4.2,mat="white"); box(mx+460,my-600,210,6.8,0.3,4.2,mat="white")
box(mx,my-600,360,2.4,0.3,1.2,mat="white")
box(mx,my,440,17,13,0.35,mat="green",label="MosqueRoof")
box(mx,my,620,6.5,6.5,3.6,mesh=sphere,mat="green",label="MosqueDome")
box(mx,my,830,0.35,0.35,1.1,mesh=cylinder,mat="chrome")
box(mx,my,900,0.55,0.55,0.55,mesh=sphere,mat="chrome")
for dx in (-520,520):
    box(mx+dx,my-615,230,1.6,0.12,2.2,mat="glass")
    box(mx+dx,my-615,365,1.9,0.14,0.5,mesh=cone,mat="green")
# minaret
nx,ny = mx+1050,my-300
box(nx,ny,100,4.2,4.2,2.0,mat="white")
box(nx,ny,1200,1.8,1.8,22,mesh=cylinder,mat="white")
box(nx,ny,1850,3.1,3.1,0.45,mesh=cylinder,mat="concrete")
box(nx,ny,2050,1.5,1.5,3.6,mesh=cylinder,mat="white")
box(nx,ny,2600,2.7,2.7,7.5,mesh=cone,mat="green")
box(nx,ny,3000,0.75,0.75,0.75,mesh=sphere,mat="chrome")
box(nx,ny-216,105,0.9,0.12,2.1,mat="door")

# ---------- water tower ----------
wx,wy = 3500,6500
for dx,dy in [(-260,-260),(-260,260),(260,-260),(260,260)]:
    box(wx+dx,wy+dy,450,0.28,0.28,9,mat="black")
for bz in (300,650):
    box(wx,wy-260,bz,5.5,0.16,0.16,mat="black"); box(wx,wy+260,bz,5.5,0.16,0.16,mat="black")
    box(wx-260,wy,bz,0.16,5.5,0.16,mat="black"); box(wx+260,wy,bz,0.16,5.5,0.16,mat="black")
box(wx,wy,1125,7.2,7.2,4.5,mesh=cylinder,mat="chrome")
box(wx,wy,1525,7.8,7.8,3.5,mesh=cone,mat="brick")
box(wx,wy,450,0.35,0.35,9,mesh=cylinder,mat="chrome")

# ---------- fields SE + channel ----------
box(9500,-9500,3,110,80,0.06,mat="grass",label="Fields")
for i in range(14):
    box(5200+i*650,-9500,42,0.55,76,0.8,mat="leaf")
box(9500,-5200,4,112,2.2,0.08,mat="water")
# river north + bridge
box(0,15200,4,380,11,0.08,mat="water",label="River")
box(0,15200,55,8,13,0.35,mat="concrete",label="Bridge")
for dx in (-390,390):
    box(dx,15200,120,0.18,13,0.9,mat="concrete")

# ---------- trees (shade + palm), rocks, hills ----------
def tree(x,y,s):
    th = s*115
    box(x,y,th/2,0.45,0.45,th/100.0,mesh=cylinder,mat="trunk")
    box(x,y,th+s*32,s,s,s*0.82,mesh=sphere,mat="leaf")
    box(x+s*28,y-s*18,th+s*58,s*0.62,s*0.62,s*0.52,mesh=sphere,mat="leaf")
    box(x-s*30,y+s*14,th+s*50,s*0.55,s*0.55,s*0.48,mesh=sphere,mat="leaf")
def palm(x,y,s):
    box(x,y,s*160,0.32,0.32,s*3.2,mesh=cylinder,mat="trunk",pitch=6)
    for a in range(0,360,45):
        dx = math.cos(math.radians(a))*s*95; dy = math.sin(math.radians(a))*s*95
        box(x+dx,y+dy,s*335,2.6*s,0.5*s,0.10,yaw=a,pitch=-24,mat="leaf")
for x,y,s in [(1500,1100,4.2),(-1400,1500,3.6),(1900,-1300,4.6),(-1800,-1200,3.8),
    (4300,1300,4.0),(-4600,800,4.4),(1200,4300,3.7),(-900,-4600,4.3),(6800,3600,4.8),
    (-7000,4600,4.1),(7200,-2600,3.9),(-6600,-3400,4.5),(1800,8200,4.0),(-3000,9400,4.6),
    (2400,-6200,3.8),(-3800,-7200,4.2),(10400,1800,4.7),(-10800,-1800,4.0),
    (9800,-7600,4.4),(-10200,8000,3.9),(5600,-3800,3.6),(-5600,6600,4.3)]:
    tree(x,y,s)
for x,y,s in [(-2400,14200,1.2),(2600,14100,1.4),(-5200,14300,1.1),(5600,14200,1.3),(900,2600,1.0),(-1500,-2800,1.15)]:
    palm(x,y,s)
for x,y,s in [(1100,-2100,2.2),(-2500,900,1.6),(3300,-900,1.3),(-1200,2600,1.8),
    (5900,2400,2.6),(-6200,-1800,2.0),(900,-3400,1.4),(-3400,-2600,2.4),
    (8100,1200,1.7),(-9100,3400,2.8),(12600,-4200,3.0),(-13200,6200,2.5)]:
    box(x,y,s*18,s,s*0.85,s*0.55,mesh=sphere,mat="rock")
    box(x+s*55,y+s*30,s*12,s*0.55,s*0.5,s*0.38,mesh=sphere,mat="rock")
for x,y,sx,sy,sz in [(-18500,-12000,95,70,20),(-19000,0,80,95,24),(-18500,12000,95,70,19),
    (18500,-12000,95,70,22),(19000,0,80,95,20),(18500,12000,95,70,24),
    (-12000,-18500,70,95,21),(0,-19000,95,80,25),(12000,-18500,70,95,19),
    (-12000,18500,70,95,23),(0,19000,95,80,20),(12000,18500,70,95,22)]:
    box(x,y,0,sx,sy,sz,mesh=sphere,mat="sand")

# street lamps along main roads
for d in range(-12000,12001,3000):
    if abs(d) < 1800: continue
    for x,y in [(d,520),(520,d)]:
        box(x,y,260,0.14,0.14,5.2,mesh=cylinder,mat="black")
        box(x,y,535,0.55,0.55,0.28,mat="chrome")

# loot crates at named places
for gx,gy,yaw in [(900,900,20),(-900,900,-35),(3200,700,70),(-4200,-1400,10),
                  (2400,-3400,-60),(-2600,4200,45),(5200,700,15),(9500,1600,-20)]:
    box(gx,gy,35,1.1,0.7,0.7,yaw=yaw,mat="tan")
    box(gx,gy,78,0.95,0.09,0.13,yaw=yaw,mat="black")
    box(gx,gy,90,0.16,0.08,0.10,yaw=yaw,mat="black")
    box(gx,gy,62,0.12,0.07,0.22,yaw=yaw,mat="seat")

# ---------- sky / lighting ----------
# Inverted sky dome: unlit gradient material (deep blue top -> pale horizon).
# Reliable blue sky on mobile even if SkyAtmosphere renders black.
try:
    grad = {}
    def sky_pixel(x, y, s):
        t = y / float(s)  # sphere UV v: 0 top pole area .. 1 bottom
        if t < 0.5:
            k = t / 0.5
            return (38 + 70*k, 96 + 74*k, 205 + 35*k)
        k = (t - 0.5) / 0.5
        return (108 + 90*k, 170 + 55*k, 240 - 30*k)
    png = os.path.join(TEXDIR, "skygrad.png")
    write_png(png, 256, sky_pixel)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", png)
    task.set_editor_property("destination_path", "/Game/Textures")
    task.set_editor_property("destination_name", "T_skygrad")
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    asset_tools.import_asset_tasks([task])
    sky_tex = unreal.EditorAssetLibrary.load_asset("/Game/Textures/T_skygrad")
    sky_path = "/Game/Materials/M_SkyDome"
    if unreal.EditorAssetLibrary.does_asset_exist(sky_path):
        unreal.EditorAssetLibrary.delete_asset(sky_path)
    sky_mat = asset_tools.create_asset("M_SkyDome", "/Game/Materials",
        unreal.Material, unreal.MaterialFactoryNew())
    sky_mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    sky_mat.set_editor_property("two_sided", True)
    sample = unreal.MaterialEditingLibrary.create_material_expression(
        sky_mat, unreal.MaterialExpressionTextureSample, -350, 0)
    sample.set_editor_property("texture", sky_tex)
    unreal.MaterialEditingLibrary.connect_material_property(
        sample, "RGB", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(sky_mat)
    unreal.EditorAssetLibrary.save_asset(sky_path)
    dome = box(0, 0, 0, -620, 620, 620, mesh=sphere, label="SkyDome")
    dc = dome.get_editor_property("static_mesh_component")
    dc.set_material(0, sky_mat)
    dc.set_editor_property("cast_shadow", False)
    dc.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    print("SKY_DOME_OK")
except Exception as e:
    print("SKY_DOME_FAIL", e)
spawn(unreal.SkyAtmosphere,0,0,0)
sun = spawn(unreal.DirectionalLight,0,0,5000)
sun.set_actor_rotation(unreal.Rotator(roll=0.0,pitch=-50.0,yaw=30.0),False)
try:
    c = sun.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_editor_property("intensity",3.5); c.set_editor_property("atmosphere_sun_light",True)
    c.set_editor_property("cast_shadows",True)
except Exception as e: print("sun warning",e)
sky = spawn(unreal.SkyLight,0,0,3000)
try:
    c = sky.get_component_by_class(unreal.SkyLightComponent)
    c.set_editor_property("intensity",1.0)
    c.set_editor_property("source_type",unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
except Exception as e: print("sky warning",e)
fog = spawn(unreal.ExponentialHeightFog,0,0,0)
try:
    c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    c.set_editor_property("fog_density",0.00030); c.set_editor_property("fog_height_falloff",0.2)
    c.set_editor_property("fog_inscattering_color", unreal.LinearColor(0.55,0.72,0.95,1.0))
except Exception as e: print("fog warning",e)
# Lobby fill light so characters read clearly against the plaza
try:
    fill = spawn(unreal.PointLight, -650, 0, 420)
    fc = fill.get_component_by_class(unreal.PointLightComponent)
    fc.set_editor_property("intensity", 90000.0)
    fc.set_editor_property("attenuation_radius", 2600.0)
    fc.set_editor_property("cast_shadows", False)
    print("LOBBY_FILL_OK")
except Exception as e: print("fill warning",e)
# Fixed exposure volume (auto-exposure off in ini; bias lifts mobile image)
try:
    ppv = spawn(unreal.PostProcessVolume, 0, 0, 500)
    ppv.set_editor_property("unbound", True)
    st = ppv.get_editor_property("settings")
    st.set_editor_property("override_auto_exposure_bias", True)
    st.set_editor_property("auto_exposure_bias", 0.6)
    ppv.set_editor_property("settings", st)
    print("EXPOSURE_VOLUME_OK")
except Exception as e: print("ppv warning",e)

ps = spawn(unreal.PlayerStart,0,0,300)
ps.set_actor_rotation(unreal.Rotator(roll=0.0,pitch=0.0,yaw=0.0),False)
print("save:", level_sub.save_current_level())
print("CREATE_LEVEL_DONE")
