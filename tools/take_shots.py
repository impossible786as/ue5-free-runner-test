# Render verification screenshots of the code-built scene for side-by-side
# comparison against approved designs. Run in editor with -RenderOffScreen.
import unreal, os
print("TAKE_SHOTS_START")
level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_sub.load_level("/Game/Maps/TestMap")
os.makedirs("/work/shots", exist_ok=True)

char_cls = unreal.load_class(None, "/Script/GameTest.GameTestCharacter")
veh_cls = unreal.load_class(None, "/Script/GameTest.GameTestVehicle")
print("classes:", char_cls, veh_cls)

def spawn_actor(cls, x, y, z, yaw=0.0):
    return actor_sub.spawn_actor_from_class(cls, unreal.Vector(x,y,z),
        unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))

# Hero lineup at spawn plaza for character/gun/vehicle shots
male = spawn_actor(char_cls, 0, -250, 95, 180) if char_cls else None
female = spawn_actor(char_cls, 0, 250, 95, 180) if char_cls else None
if female:
    try: female.build_female_look()
    except Exception as e: print("female look fail", e)
for i, (t, x, y, yaw) in enumerate([(0, 900, -700, 200), (1, 900, 0, 200), (2, 900, 700, 200)]):
    if veh_cls:
        v = spawn_actor(veh_cls, x, y, 60, yaw)
        try: v.setup_vehicle(t)
        except Exception as e: print("vehicle setup fail", t, e)

SHOTS = [
    # name, camera pos, look target
    ("01_lobby_characters", (-650, 0, 260), (200, 0, 120)),
    ("02_character_close", (-320, -250, 210), (0, -250, 150)),
    ("03_vehicles", (-350, 0, 420), (950, 0, 80)),
    ("04_bazaar_street", (1600, -500, 300), (5200, 1100, 200)),
    ("05_mosque", (-2600, 1800, 500), (-2600, 5400, 500)),
    ("06_map_aerial", (-9000, -9000, 14000), (1500, 1500, 0)),
    ("07_house_street", (-5200, -600, 320), (-5200, -2400, 180)),
    ("08_fields_river", (6000, -12500, 900), (10000, -8000, 60)),
]
for name, cam_pos, target in SHOTS:
    try:
        cam = spawn_actor(unreal.CineCameraActor, *cam_pos)
        rot = unreal.MathLibrary.find_look_at_rotation(
            unreal.Vector(*cam_pos), unreal.Vector(*target))
        cam.set_actor_rotation(rot, False)
        comp = cam.get_cine_camera_component()
        comp.set_editor_property("current_focal_length", 24.0)
        path = "/work/shots/%s.png" % name
        unreal.AutomationLibrary.take_high_res_screenshot(1280, 720, path, cam)
        print("SHOT_OK", name, os.path.exists(path))
    except Exception as e:
        print("SHOT_FAIL", name, e)
print("TAKE_SHOTS_DONE")
