import unreal

LEVEL = "/Game/Maps/TestMap"
print("CREATE_LEVEL_START")

level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
    unreal.EditorAssetLibrary.delete_asset(LEVEL)
    print("deleted existing level")

ok = level_sub.new_level(LEVEL)
print("new_level result:", ok)


def make_material(name, r, g, b, roughness=0.85):
    path = "/Game/Materials/" + name
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        unreal.EditorAssetLibrary.delete_asset(path)
    mat = asset_tools.create_asset(name, "/Game/Materials", unreal.Material, unreal.MaterialFactoryNew())
    expr = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant3Vector, -300, 0)
    expr.set_editor_property("constant", unreal.LinearColor(r, g, b, 1.0))
    unreal.MaterialEditingLibrary.connect_material_property(
        expr, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = unreal.MaterialEditingLibrary.create_material_expression(
        mat, unreal.MaterialExpressionConstant, -300, 200)
    rough.set_editor_property("r", roughness)
    unreal.MaterialEditingLibrary.connect_material_property(
        rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    unreal.MaterialEditingLibrary.recompile_material(mat)
    unreal.EditorAssetLibrary.save_asset(path)
    return mat


MAT = {
    "sand": make_material("M_Sand", 0.34, 0.26, 0.16),
    "concrete": make_material("M_Concrete", 0.30, 0.29, 0.27),
    "concrete2": make_material("M_Concrete2", 0.38, 0.33, 0.25),
    "brick": make_material("M_Brick", 0.32, 0.16, 0.10),
    "tan": make_material("M_BuggyTan", 0.55, 0.45, 0.30, 0.6),
    "black": make_material("M_Black", 0.04, 0.04, 0.045, 0.7),
    "tire": make_material("M_Tire", 0.02, 0.02, 0.02, 0.95),
    "red": make_material("M_BikeRed", 0.55, 0.05, 0.05, 0.35),
    "chrome": make_material("M_Chrome", 0.75, 0.78, 0.80, 0.25),
    "white": make_material("M_CarWhite", 0.65, 0.65, 0.63, 0.35),
    "glass": make_material("M_Glass", 0.05, 0.08, 0.10, 0.15),
    "seat": make_material("M_Seat", 0.06, 0.06, 0.07, 0.9),
    "asphalt": make_material("M_Asphalt", 0.030, 0.030, 0.035, 0.95),
    "grass": make_material("M_Grass", 0.070, 0.200, 0.045, 0.95),
    "leaf": make_material("M_Leaf", 0.045, 0.165, 0.035, 0.90),
    "trunk": make_material("M_Trunk", 0.150, 0.085, 0.045, 0.95),
    "rock": make_material("M_Rock", 0.210, 0.205, 0.195, 0.95),
    "door": make_material("M_Door", 0.095, 0.045, 0.025, 0.80),
}


def spawn(cls, x, y, z, yaw=0.0):
    return actor_sub.spawn_actor_from_class(
        cls, unreal.Vector(x, y, z), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw)
    )


cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
cylinder = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cylinder")
sphere = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Sphere")
cone = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cone")
print("cube mesh:", cube)


def box(x, y, z, sx, sy, sz, yaw=0.0, mesh=None, mat=None, pitch=0.0, roll=0.0):
    actor = spawn(unreal.StaticMeshActor, x, y, z, yaw)
    if pitch or roll:
        actor.set_actor_rotation(unreal.Rotator(roll=roll, pitch=pitch, yaw=yaw), False)
    comp = actor.get_editor_property("static_mesh_component")
    comp.set_editor_property("static_mesh", mesh or cube)
    if mat:
        comp.set_material(0, MAT[mat])
    actor.set_actor_scale3d(unreal.Vector(sx, sy, sz))
    return actor


# Ground: 400m x 400m, sandy realistic tone
box(0, 0, -50, 400, 400, 1, mat="sand")

# --- Village roads: dark asphalt strips crossing at spawn (0, 0) ---
# 7m wide, raised 4cm above the sand so there is no z-fighting.
box(0, 0, 2, 380, 7, 0.04, mat="asphalt")   # east-west road
box(0, 0, 2, 7, 380, 0.04, mat="asphalt")   # north-south road
# Lighter centre-line dashes, skipped through the central intersection.
for d in range(-18200, 18201, 1400):
    if abs(d) < 700:
        continue
    box(d, 0, 6, 3.0, 0.25, 0.04, mat="white")
    box(0, d, 6, 0.25, 3.0, 0.04, mat="white")

# --- Grass patches: flat green slabs just above the sand, kept off the
# roads (|x| and |y| both > 700) and clear of the building footprints. ---
grass_patches = [
    (1800, 1400, 14, 9), (-1600, 1800, 11, 8), (2400, -1600, 12, 10),
    (-2200, -1500, 15, 9), (5200, 900, 10, 7), (-5400, -900, 12, 8),
    (900, 5600, 9, 13), (-1100, -5800, 10, 12), (7600, 4200, 16, 11),
    (-8200, 5200, 14, 10), (8400, -3200, 13, 9), (-7600, -4200, 15, 12),
    (2600, 9400, 12, 9), (-3800, 10600, 13, 10), (3200, -7200, 11, 14),
    (-4600, -8200, 14, 11), (11800, 2600, 15, 10), (-12400, -2600, 13, 12),
    (11200, -8800, 16, 12), (-11800, 9200, 14, 11),
]
for x, y, sx, sy in grass_patches:
    box(x, y, 3, sx, sy, 0.06, mat="grass")

# Buildings with realistic concrete/brick tones + roofs
buildings = [
    (3000, 2000, 600, 20, 15, 12, "concrete"),
    (-4000, 3000, 900, 25, 20, 18, "brick"),
    (6000, -5000, 500, 15, 15, 10, "concrete2"),
    (-7000, -6000, 750, 30, 18, 15, "concrete"),
    (1000, -9000, 600, 18, 25, 12, "brick"),
    (-2000, 8000, 450, 12, 12, 9, "concrete2"),
    (9000, 7000, 800, 22, 22, 16, "concrete"),
    (-10000, 1000, 550, 16, 14, 11, "brick"),
    (5000, 11000, 650, 20, 16, 13, "concrete2"),
    (-6000, -11000, 500, 14, 20, 10, "concrete"),
]
for x, y, z, sx, sy, sz, m in buildings:
    box(x, y, z, sx, sy, sz, mat=m)
    box(x, y, z + sz * 50 + 25, sx + 0.6, sy + 0.6, 0.5, mat="black")  # roof slab
    # Front face (-Y side): dark door panel centred, window panels either
    # side, each a thin box offset 6cm proud of the wall.
    front_y = y - sy * 50 - 6
    box(x, front_y, 115, 1.3, 0.12, 2.3, mat="door")
    for dx in (-sx * 27, sx * 27):
        box(x + dx, front_y, 340, 1.5, 0.12, 1.5, mat="glass")
    if sz >= 13:  # taller houses get a second row of windows
        for dx in (-sx * 27, 0, sx * 27):
            box(x + dx, front_y, 740, 1.5, 0.12, 1.5, mat="glass")

for x, y in [(12000, 0), (-12000, 5000), (0, 14000)]:
    box(x, y, 800, 6, 6, 16, mesh=cylinder, mat="concrete2")

# --- Trees: brown cylinder trunk + green sphere canopy, 25 fixed spots
# scattered around the village, kept off the roads and out of buildings.
# (x, y, canopy scale) -- varied sizes so they do not all look identical. ---
trees = [
    (1500, 1100, 4.2), (-1400, 1500, 3.6), (1900, -1300, 4.6),
    (-1800, -1200, 3.8), (4300, 1300, 4.0), (-4600, 800, 4.4),
    (1200, 4300, 3.7), (-900, -4600, 4.3), (6800, 3600, 4.8),
    (-7000, 4600, 4.1), (7200, -2600, 3.9), (-6600, -3400, 4.5),
    (1800, 8200, 4.0), (-3000, 9400, 4.6), (2400, -6200, 3.8),
    (-3800, -7200, 4.2), (10400, 1800, 4.7), (-10800, -1800, 4.0),
    (9800, -7600, 4.4), (-10200, 8000, 3.9), (5600, -3800, 3.6),
    (-5600, 6600, 4.3), (8600, 9800, 4.5), (-8800, -9800, 4.1),
    (1400, -11800, 4.6),
]
for x, y, s in trees:
    trunk_h = s * 115  # trunk height in cm, taller tree = taller trunk
    box(x, y, trunk_h / 2, 0.45, 0.45, trunk_h / 100.0, mesh=cylinder, mat="trunk")
    box(x, y, trunk_h + s * 32, s, s, s * 0.82, mesh=sphere, mat="leaf")
    box(x + s * 28, y - s * 18, trunk_h + s * 58, s * 0.62, s * 0.62, s * 0.52,
        mesh=sphere, mat="leaf")  # smaller offset blob for a fuller canopy

# --- Mosque minaret near the village at (-1500, 5200): tall white shaft,
# balcony ring, green cone top and a small dome sphere finial. ---
mx, my = -1500, 5200
box(mx, my, 100, 4.2, 4.2, 2.0, mat="concrete2")                    # square base
box(mx, my, 1200, 1.8, 1.8, 22, mesh=cylinder, mat="concrete2")     # shaft
box(mx, my, 1850, 3.1, 3.1, 0.45, mesh=cylinder, mat="concrete")    # balcony ring
box(mx, my, 2050, 1.5, 1.5, 3.6, mesh=cylinder, mat="concrete2")    # upper shaft
box(mx, my, 2600, 2.7, 2.7, 7.5, mesh=cone, mat="leaf")             # green cone top
box(mx, my, 3000, 0.75, 0.75, 0.75, mesh=sphere, mat="chrome")      # dome sphere finial
box(mx, my - 216, 105, 0.9, 0.12, 2.1, mat="door")                  # minaret door

# --- Water tower at (3500, 6500): 4 legs with cross braces, cylinder
# tank, cone roof and a down-pipe. ---
wx, wy = 3500, 6500
for dx, dy in [(-260, -260), (-260, 260), (260, -260), (260, 260)]:
    box(wx + dx, wy + dy, 450, 0.28, 0.28, 9, mat="black")
for brace_z in (300, 650):
    box(wx, wy - 260, brace_z, 5.5, 0.16, 0.16, mat="black")
    box(wx, wy + 260, brace_z, 5.5, 0.16, 0.16, mat="black")
    box(wx - 260, wy, brace_z, 0.16, 5.5, 0.16, mat="black")
    box(wx + 260, wy, brace_z, 0.16, 5.5, 0.16, mat="black")
box(wx, wy, 1125, 7.2, 7.2, 4.5, mesh=cylinder, mat="chrome")       # tank
box(wx, wy, 1525, 7.8, 7.8, 3.5, mesh=cone, mat="brick")            # tank roof
box(wx, wy, 450, 0.35, 0.35, 9, mesh=cylinder, mat="chrome")        # down-pipe

# --- Rocks: gray squashed spheres, half-buried, fixed spots off-road. ---
rocks = [
    (1100, -2100, 2.2), (-2500, 900, 1.6), (3300, -900, 1.3),
    (-1200, 2600, 1.8), (5900, 2400, 2.6), (-6200, -1800, 2.0),
    (900, -3400, 1.4), (-3400, -2600, 2.4), (8100, 1200, 1.7),
    (-9100, 3400, 2.8), (4600, -10400, 2.1), (-4800, 12400, 1.9),
    (12600, -4200, 3.0), (-13200, 6200, 2.5),
]
for x, y, s in rocks:
    box(x, y, s * 18, s, s * 0.85, s * 0.55, mesh=sphere, mat="rock")

# --- Boundary hills: large squashed sand spheres ringing the map edges
# (ground half-extent is 20000cm), half-buried so they read as dunes. ---
hills = [
    (-18500, -12000, 95, 70, 20), (-19000, 0, 80, 95, 24),
    (-18500, 12000, 95, 70, 19), (18500, -12000, 95, 70, 22),
    (19000, 0, 80, 95, 20), (18500, 12000, 95, 70, 24),
    (-12000, -18500, 70, 95, 21), (0, -19000, 95, 80, 25),
    (12000, -18500, 70, 95, 19), (-12000, 18500, 70, 95, 23),
    (0, 19000, 95, 80, 20), (12000, 18500, 70, 95, 22),
]
for x, y, sx, sy, sz in hills:
    box(x, y, 0, sx, sy, sz, mesh=sphere, mat="sand")

# --- Vehicles near spawn (static props for now, approved realistic designs) ---
def wheel(x, y, z, radius, width, yaw=0.0):
    # cylinder axis is Z; roll 90 to make axle along Y
    box(x, y, z, radius * 2 / 100.0, radius * 2 / 100.0, width / 100.0,
        yaw=yaw, mesh=cylinder, mat="tire", roll=90.0)


# Registan Buggy at (700, -500), facing +X
bx, by = 700, -500
box(bx, by, 65, 3.4, 1.7, 0.55, mat="tan")                    # body tub
box(bx + 130, by, 80, 1.1, 1.5, 0.35, mat="tan")              # hood
box(bx - 40, by - 45, 95, 0.7, 0.55, 0.7, mat="seat")         # seats
box(bx - 40, by + 45, 95, 0.7, 0.55, 0.7, mat="seat")
for dx, dy in [(120, -85), (120, 85), (-120, -85), (-120, 85)]:
    wheel(bx + dx, by + dy, 48, 48, 34)
# roll cage bars
for dy in (-75, 75):
    box(bx - 90, by + dy, 130, 0.08, 0.08, 1.5, mat="black")
    box(bx + 60, by + dy, 130, 0.08, 0.08, 1.5, mat="black")
    box(bx - 15, by + dy, 205, 1.7, 0.08, 0.08, mat="black")
box(bx - 90, by, 205, 0.08, 1.58, 0.08, mat="black")
box(bx + 60, by, 205, 0.08, 1.58, 0.08, mat="black")
box(bx + 185, by - 50, 70, 0.15, 0.3, 0.3, mat="chrome")      # headlights
box(bx + 185, by + 50, 70, 0.15, 0.3, 0.3, mat="chrome")

# SATTAR-70 bike at (500, 350), facing +X
kx, ky = 500, 350
wheel(kx + 75, ky, 33, 33, 9)
wheel(kx - 75, ky, 33, 33, 9)
box(kx + 10, ky, 78, 0.75, 0.30, 0.32, mesh=sphere, mat="red")   # tank
box(kx - 45, ky, 82, 0.85, 0.28, 0.12, mat="seat")               # long seat
box(kx - 5, ky, 45, 0.55, 0.30, 0.40, mat="chrome")              # engine
box(kx + 68, ky, 70, 0.07, 0.07, 0.85, mat="chrome", pitch=18.0) # front fork
box(kx + 55, ky, 112, 0.07, 0.62, 0.07, mat="black")             # handlebar
box(kx + 78, ky, 95, 0.16, 0.22, 0.22, mesh=sphere, mat="chrome")  # headlamp
box(kx - 30, ky - 18, 32, 0.9, 0.09, 0.09, mat="chrome")         # exhaust

# RAJA-800 hatchback at (-650, -550), facing +X
cx, cy = -650, -550
box(cx, cy, 62, 3.3, 1.45, 0.62, mat="white")                 # body
box(cx - 15, cy, 122, 1.7, 1.32, 0.58, mat="glass")           # cabin glass
box(cx - 15, cy, 155, 1.8, 1.38, 0.08, mat="white")           # roof
box(cx + 168, cy, 45, 0.18, 1.5, 0.32, mat="black")           # front bumper
box(cx - 168, cy, 45, 0.18, 1.5, 0.32, mat="black")           # rear bumper
box(cx + 166, cy - 48, 78, 0.08, 0.34, 0.20, mat="chrome")    # headlights
box(cx + 166, cy + 48, 78, 0.08, 0.34, 0.20, mat="chrome")
for dx, dy in [(110, -72), (110, 72), (-110, -72), (-110, 72)]:
    wheel(cx + dx, cy + dy, 31, 31, 18)

# Lighting / sky: SkyAtmosphere for blue sky (black sky fix), tuned sun+skylight
# intensities so ground is not washed-out white. Mobile-safe defaults.
spawn(unreal.SkyAtmosphere, 0, 0, 0)
sun = spawn(unreal.DirectionalLight, 0, 0, 5000)
sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=30.0), False)
try:
    sun_comp = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_comp.set_editor_property("intensity", 2.5)
    sun_comp.set_editor_property("atmosphere_sun_light", True)
    sun_comp.set_editor_property("cast_shadows", True)
except Exception as e:
    print("sun setup warning:", e)
sky_light = spawn(unreal.SkyLight, 0, 0, 3000)
try:
    sky_comp = sky_light.get_component_by_class(unreal.SkyLightComponent)
    sky_comp.set_editor_property("intensity", 0.6)
    sky_comp.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
except Exception as e:
    print("skylight setup warning:", e)
fog = spawn(unreal.ExponentialHeightFog, 0, 0, 0)
try:
    fog_comp = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    fog_comp.set_editor_property("fog_density", 0.0004)
    fog_comp.set_editor_property("fog_height_falloff", 0.2)
except Exception as e:
    print("fog setup warning:", e)


# Gun loot crates near houses (SHIKARI-X4 / TOOFAN-47 / BAAZ-98 props on crates)
for gx, gy, yaw in [(2600, 1500, 20), (-3600, 2400, -35), (5600, -4200, 70),
                    (-1600, 7200, 10), (1200, -8200, -60), (-6400, -5200, 45)]:
    box(gx, gy, 35, 1.1, 0.7, 0.7, yaw=yaw, mat="tan")            # crate
    box(gx, gy, 78, 0.95, 0.09, 0.13, yaw=yaw, mat="black")      # rifle body
    box(gx, gy, 90, 0.16, 0.08, 0.10, yaw=yaw, mat="black")      # sight
    box(gx, gy, 62, 0.12, 0.07, 0.22, yaw=yaw, mat="seat")       # magazine

# Player start, looking toward vehicles
ps = spawn(unreal.PlayerStart, 0, 0, 300)
ps.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0), False)

saved = level_sub.save_current_level()
print("save_current_level:", saved)
print("CREATE_LEVEL_DONE")
