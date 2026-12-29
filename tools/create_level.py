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
}


def spawn(cls, x, y, z, yaw=0.0):
    return actor_sub.spawn_actor_from_class(
        cls, unreal.Vector(x, y, z), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw)
    )


cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
cylinder = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cylinder")
sphere = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Sphere")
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

for x, y in [(12000, 0), (-12000, 5000), (0, 14000)]:
    box(x, y, 800, 6, 6, 16, mesh=cylinder, mat="concrete2")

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

# Player start, looking toward vehicles
ps = spawn(unreal.PlayerStart, 0, 0, 300)
ps.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0), False)

saved = level_sub.save_current_level()
print("save_current_level:", saved)
print("CREATE_LEVEL_DONE")
