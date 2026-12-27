import unreal

LEVEL = "/Game/Maps/TestMap"
print("CREATE_LEVEL_START")

level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
    unreal.EditorAssetLibrary.delete_asset(LEVEL)
    print("deleted existing level")

ok = level_sub.new_level(LEVEL)
print("new_level result:", ok)


def spawn(cls, x, y, z, yaw=0.0):
    return actor_sub.spawn_actor_from_class(
        cls, unreal.Vector(x, y, z), unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw)
    )


cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
cylinder = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cylinder")
print("cube mesh:", cube)


def box(x, y, z, sx, sy, sz, yaw=0.0, mesh=None):
    actor = spawn(unreal.StaticMeshActor, x, y, z, yaw)
    comp = actor.get_editor_property("static_mesh_component")
    comp.set_editor_property("static_mesh", mesh or cube)
    actor.set_actor_scale3d(unreal.Vector(sx, sy, sz))
    return actor


# Ground: 400m x 400m test area (first proof; 2x2km map comes after pipeline works)
box(0, 0, -50, 400, 400, 1)

# Simple buildings / cover blocks scattered like a small town
buildings = [
    (3000, 2000, 600, 20, 15, 12),
    (-4000, 3000, 900, 25, 20, 18),
    (6000, -5000, 500, 15, 15, 10),
    (-7000, -6000, 750, 30, 18, 15),
    (1000, -9000, 600, 18, 25, 12),
    (-2000, 8000, 450, 12, 12, 9),
    (9000, 7000, 800, 22, 22, 16),
    (-10000, 1000, 550, 16, 14, 11),
    (5000, 11000, 650, 20, 16, 13),
    (-6000, -11000, 500, 14, 20, 10),
]
for x, y, z, sx, sy, sz in buildings:
    box(x, y, z, sx, sy, sz)

# Watch tower-ish cylinders
for x, y in [(12000, 0), (-12000, 5000), (0, 14000)]:
    box(x, y, 800, 6, 6, 16, mesh=cylinder)

# Lighting / sky
sun = spawn(unreal.DirectionalLight, 0, 0, 5000)
sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=30.0), False)
spawn(unreal.SkyLight, 0, 0, 3000)
try:
    spawn(unreal.SkyAtmosphere, 0, 0, 0)
except Exception as e:
    print("SkyAtmosphere failed:", e)
try:
    spawn(unreal.ExponentialHeightFog, 0, 0, 0)
except Exception as e:
    print("Fog failed:", e)

# Player start
spawn(unreal.PlayerStart, 0, 0, 300)

saved = level_sub.save_current_level()
print("save_current_level:", saved)
print("CREATE_LEVEL_DONE")
