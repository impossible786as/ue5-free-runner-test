# GameTest Jan-1 Simple Test Map builder (drop-in replacement for tools/create_level.py)
# Base reference: tools/create_level.py (commit 01e133a, sha256 5bdfd09e28b970c04a191ad11acda56ac0d43e2b74d48b29c5d7363e8d532c8d)
# Scope (muse id797/id800): 44 houses + 1 hospital + 5 roads (3 paki asphalt + 2 kachi dirt)
# Aligned to GameTest flat 400x400m ground (Z=0, centered at 0,0), SpawnPlaza, 3 vehicles, and 7 GameMode bot spawns.
#
# Coordinate & Axis Convention (aligned with tools/create_level.py + GameTestGameMode.cpp):
#   - World centered at (0, 0), flat ground top Z = 0 cm, X/Y in [-20000, +20000] cm (400x400m)
#   - Offset applied from [0..400m] layout: UE_cm = (layout_m - 200.0) * 100.0 on both X and Y
#   - Y-axis: +Y = North (UE5 standard), NO Y-flip
#
# Modes (both ready per muse id824):
#   --mode replace        (default) Rebuild /Game/Maps/TestMap from scratch (drop-in for tools/create_level.py)
#   --mode clear_existing Open existing /Game/Maps/TestMap, preserve Ground/SpawnPlaza/SkyDome/Lights/Fog/PPV/PlayerStart,
#                         delete old level geometry (houses/shops/mosque/trees/river/bridge/hills/old roads), and spawn Jan-1 layout
#
# Offline verification (no UE5 needed):
#   python3 create_level_jan1_simple.py --selftest
# UE5 Editor run:
#   Run inside UE5 Editor Python (pass --mode clear_existing to preserve existing sky/ground)

import math
import os
import random
import struct
import sys
import zlib

LEVEL = "/Game/Maps/TestMap"

# Fixed GameTestGameMode.cpp spawns (cm) — verified unobstructed by --selftest
SPAWN_PLAZA_HALF_CM = 1500.0  # 30x30m safe zone around (0,0) covering PlayerStart + Female + 3 Vehicles
GAMEMODE_BOT_SPAWNS_CM = [
    (9500.0, 3500.0),
    (-9800.0, 4200.0),
    (10200.0, -5200.0),
    (-4200.0, -9800.0),
    (2800.0, -10200.0),
    (-3200.0, 10100.0),
    (10800.0, 7200.0),
]
GAMEMODE_VEHICLE_SPAWNS_CM = [
    (700.0, -500.0),
    (500.0, 350.0),
    (-650.0, -550.0),
]

# (id, archetype, cx_cm, cy_cm, width_m, depth_m, height_m, yaw_deg, wall_mat)
HOUSES = [('House_01', 'House_Small_1F', -12000.0, -14200.0, 8.0, 8.0, 3.6, 0.0, 'plaster'), ('House_02', 'House_Med_1F', -12000.0, -11800.0, 10.0, 9.0, 3.8, 0.0, 'brick'), ('House_03', 'House_Courtyard_2F', -12000.0, -9200.0, 12.0, 10.0, 6.6, 0.0, 'plaster2'), ('House_04', 'House_Small_1F', -12000.0, -6600.0, 8.0, 8.0, 3.6, 0.0, 'concrete'), ('House_05', 'House_Med_1F', -12000.0, -4000.0, 10.0, 9.0, 3.8, 0.0, 'plaster'), ('House_06', 'House_Small_1F', -14600.0, -10800.0, 8.0, 8.0, 3.6, 90.0, 'brick'), ('House_07', 'House_Courtyard_2F', -14600.0, -5800.0, 12.0, 10.0, 6.6, 90.0, 'plaster2'), ('House_08', 'House_Med_1F', -6800.0, -13400.0, 10.0, 9.0, 3.8, 180.0, 'concrete'), ('House_09', 'House_Small_1F', -6800.0, -9000.0, 8.0, 8.0, 3.6, 180.0, 'plaster'), ('House_10', 'Shop_Row_1F', -6800.0, -4200.0, 9.0, 7.0, 3.8, 180.0, 'brick'), ('House_11', 'House_Courtyard_2F', -3200.0, -11200.0, 12.0, 10.0, 6.6, 270.0, 'plaster2'), ('House_12', 'Shop_Row_1F', -3200.0, -4200.0, 9.0, 7.0, 3.8, 270.0, 'concrete'), ('House_13', 'Shop_Row_1F', 2800.0, -11200.0, 9.0, 7.0, 3.8, 90.0, 'plaster'), ('House_14', 'House_Med_1F', 5400.0, -11200.0, 10.0, 9.0, 3.8, 90.0, 'brick'), ('House_15', 'House_Small_1F', 8000.0, -11200.0, 8.0, 8.0, 3.6, 90.0, 'plaster2'), ('House_16', 'House_Courtyard_2F', 10600.0, -11200.0, 12.0, 10.0, 6.6, 90.0, 'concrete'), ('House_17', 'House_Small_1F', 13400.0, -11200.0, 8.0, 8.0, 3.6, 90.0, 'plaster'), ('House_18', 'House_Small_1F', 4800.0, -14200.0, 8.0, 8.0, 3.6, 90.0, 'brick'), ('House_19', 'House_Med_1F', 9600.0, -14200.0, 10.0, 9.0, 3.8, 90.0, 'plaster2'), ('House_20', 'House_Med_1F', 11200.0, -5400.0, 10.0, 9.0, 3.8, 180.0, 'concrete'), ('House_21', 'Shop_Row_1F', 11200.0, -2600.0, 9.0, 7.0, 3.8, 270.0, 'plaster'), ('House_22', 'House_Courtyard_2F', 14200.0, -4000.0, 12.0, 10.0, 6.6, 180.0, 'brick'), ('House_23', 'House_Small_1F', -12200.0, 2600.0, 8.0, 8.0, 3.6, 0.0, 'plaster2'), ('House_24', 'House_Med_1F', -12200.0, 5400.0, 10.0, 9.0, 3.8, 0.0, 'concrete'), ('House_25', 'House_Small_1F', -12200.0, 7800.0, 8.0, 8.0, 3.6, 0.0, 'plaster'), ('House_26', 'Shop_Row_1F', -6800.0, 2800.0, 9.0, 7.0, 3.8, 180.0, 'brick'), ('House_27', 'House_Courtyard_2F', -6800.0, 6800.0, 12.0, 10.0, 6.6, 180.0, 'plaster2'), ('House_28', 'Shop_Row_1F', -3200.0, 2800.0, 9.0, 7.0, 3.8, 270.0, 'concrete'), ('House_29', 'House_Med_1F', -3200.0, 6800.0, 10.0, 9.0, 3.8, 270.0, 'plaster'), ('House_30', 'House_Med_1F', -12600.0, 12600.0, 10.0, 9.0, 3.8, 270.0, 'brick'), ('House_31', 'House_Small_1F', -6800.0, 12600.0, 8.0, 8.0, 3.6, 270.0, 'plaster2'), ('House_32', 'House_Courtyard_2F', -3200.0, 12600.0, 12.0, 10.0, 6.6, 270.0, 'concrete'), ('House_33', 'House_Small_1F', -5200.0, 15400.0, 8.0, 8.0, 3.6, 270.0, 'plaster'), ('House_34', 'Shop_Row_1F', 3000.0, 2800.0, 9.0, 7.0, 3.8, 90.0, 'brick'), ('House_35', 'House_Med_1F', 6000.0, 2800.0, 10.0, 9.0, 3.8, 90.0, 'plaster2'), ('House_36', 'House_Small_1F', 7800.0, 2800.0, 8.0, 8.0, 3.6, 90.0, 'concrete'), ('House_37', 'House_Courtyard_2F', 12200.0, 2800.0, 12.0, 10.0, 6.6, 90.0, 'plaster'), ('House_38', 'House_Small_1F', 3600.0, 6800.0, 8.0, 8.0, 3.6, 270.0, 'brick'), ('House_39', 'House_Courtyard_2F', 7200.0, 6800.0, 12.0, 10.0, 6.6, 270.0, 'plaster2'), ('House_40', 'House_Med_1F', 12800.0, 6800.0, 10.0, 9.0, 3.8, 270.0, 'concrete'), ('House_41', 'House_Med_1F', 3200.0, 12600.0, 10.0, 9.0, 3.8, 270.0, 'plaster'), ('House_42', 'House_Small_1F', 6600.0, 12600.0, 8.0, 8.0, 3.6, 270.0, 'brick'), ('House_43', 'House_Courtyard_2F', 10000.0, 12600.0, 12.0, 10.0, 6.6, 270.0, 'plaster2'), ('House_44', 'House_Small_1F', 13400.0, 12600.0, 8.0, 8.0, 3.6, 270.0, 'concrete')]

# (id, cx_cm, cy_cm, width_m, depth_m, height_m, yaw_deg)
HOSPITAL = ('Hospital_01', 6800.0, -5200.0, 28.0, 18.0, 8.2, 0.0)

# (id, surface, width_m, start_x_cm, start_y_cm, end_x_cm, end_y_cm)
ROADS = [('Road_1_Main_Paki_EW', 'paki_asphalt', 8.0, -18000.0, 0.0, 18000.0, 0.0), ('Road_2_Main_Paki_NS', 'paki_asphalt', 8.0, 0.0, -18000.0, 0.0, 18000.0), ('Road_3_Hospital_Paki_Link', 'paki_asphalt', 6.5, 0.0, -8500.0, 15500.0, -8500.0), ('Road_4_West_Kachi_Track', 'kachi_dirt', 5.5, -9500.0, -16500.0, -9500.0, 16500.0), ('Road_5_South_Kachi_Lane', 'kachi_dirt', 5.5, -16500.0, 10000.0, 16500.0, 10000.0)]


def _seg_dist_cm(px, py, ax, ay, bx, by):
    vx, vy = bx - ax, by - ay
    wx, wy = px - ax, py - ay
    c1 = vx * wx + vy * wy
    if c1 <= 0.0:
        return math.hypot(px - ax, py - ay)
    c2 = vx * vx + vy * vy
    if c2 <= c1:
        return math.hypot(px - bx, py - by)
    t = c1 / c2
    return math.hypot(px - (ax + t * vx), py - (ay + t * vy))


def run_selftest():
    errors = []
    paki = [r for r in ROADS if r[1] == "paki_asphalt"]
    kachi = [r for r in ROADS if r[1] == "kachi_dirt"]
    if not (40 <= len(HOUSES) <= 50):
        errors.append(f"House count {len(HOUSES)} outside 40..50")
    if len(ROADS) not in (4, 5):
        errors.append(f"Road count {len(ROADS)} outside 4..5")

    all_b = [(h[0], h[2], h[3], h[4] * 100.0, h[5] * 100.0) for h in HOUSES]
    all_b.append((HOSPITAL[0], HOSPITAL[1], HOSPITAL[2], HOSPITAL[3] * 100.0, HOSPITAL[4] * 100.0))

    min_bb_gap = 1e9
    min_br_gap = 1e9
    min_bot_gap = 1e9

    for i, (bid, cx, cy, w, d) in enumerate(all_b):
        # World bounds inside 400x400m ground ([-19000..+19000] cm)
        if abs(cx) + w / 2.0 > 19000.0 or abs(cy) + d / 2.0 > 19000.0:
            errors.append(f"{bid} exceeds ground bounds")
        # SpawnPlaza + 3 vehicles exclusion
        if abs(cx) < SPAWN_PLAZA_HALF_CM + w / 2.0 and abs(cy) < SPAWN_PLAZA_HALF_CM + d / 2.0:
            errors.append(f"{bid} overlaps SpawnPlaza")
        # Bot spawn clearance (>= 400cm from building edges)
        for bi, (bx, by) in enumerate(GAMEMODE_BOT_SPAWNS_CM):
            dx = max(0.0, abs(cx - bx) - w / 2.0)
            dy = max(0.0, abs(cy - by) - d / 2.0)
            bgap = math.hypot(dx, dy)
            min_bot_gap = min(min_bot_gap, bgap)
            if bgap < 400.0:
                errors.append(f"{bid} too close to Bot_{bi} ({bgap:.1f}cm < 400cm)")
        # Building-building gap (>= 300cm)
        for j in range(i + 1, len(all_b)):
            bid2, cx2, cy2, w2, d2 = all_b[j]
            dx = max(0.0, abs(cx - cx2) - (w + w2) / 2.0)
            dy = max(0.0, abs(cy - cy2) - (d + d2) / 2.0)
            gap = math.hypot(dx, dy)
            min_bb_gap = min(min_bb_gap, gap)
            if gap < 300.0:
                errors.append(f"{bid} vs {bid2} gap {gap:.1f}cm < 300cm")
        # Building-road clearance (>= 250cm from road edge)
        rad = math.hypot(w / 2.0, d / 2.0)
        for rid, surf, rw_m, sx, sy, ex, ey in ROADS:
            dist = _seg_dist_cm(cx, cy, sx, sy, ex, ey) - rad - (rw_m * 50.0)
            min_br_gap = min(min_br_gap, dist)
            if dist < 250.0:
                errors.append(f"{bid} vs {rid} clearance {dist:.1f}cm < 250cm")

    print(f"HOUSES={len(HOUSES)} HOSPITAL=1 ROADS={len(ROADS)} (paki={len(paki)}, kachi={len(kachi)})")
    print(f"MIN_BLD_BLD_GAP_M={min_bb_gap/100.0:.2f} MIN_BLD_ROAD_CLEAR_M={min_br_gap/100.0:.2f} MIN_BOT_CLEAR_M={min_bot_gap/100.0:.2f}")
    if errors:
        for e in errors:
            print("FAIL:", e)
        sys.exit(1)
    print("ORIGIN=(0,0) FLAT_Z_CM=0 Y_AXIS=+Y_NORTH_NO_FLIP MODES=replace,clear_existing")
    print("CREATE_LEVEL_JAN1_SIMPLE SELFTEST: ALL PASS (offline geometry check only — UNVERIFIED IN UE5 EDITOR)")


PRESERVE_LABELS = {"Ground", "SpawnPlaza", "SkyDome"}
PRESERVE_CLASS_NAMES = {
    "SkyAtmosphere", "DirectionalLight", "SkyLight",
    "ExponentialHeightFog", "PointLight", "PostProcessVolume", "PlayerStart",
}


def build_in_ue5(mode="replace"):
    import unreal

    if mode not in ("replace", "clear_existing"):
        raise ValueError(f"Unsupported mode: {mode} (use 'replace' or 'clear_existing')")

    print(f"CREATE_LEVEL_JAN1_SIMPLE_START mode={mode}")
    random.seed(786)
    level_sub = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    actor_sub = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    asset_tools = unreal.AssetToolsHelpers.get_asset_tools()

    if mode == "replace":
        if unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
            unreal.EditorAssetLibrary.delete_asset(LEVEL)
        print("new_level:", level_sub.new_level(LEVEL))
    else:
        if not unreal.EditorAssetLibrary.does_asset_exist(LEVEL):
            raise RuntimeError(f"clear_existing requires existing level {LEVEL}")
        print("load_level:", level_sub.load_level(LEVEL))
        removed = 0
        for act in list(actor_sub.get_all_level_actors()):
            try:
                cls_name = act.get_class().get_name()
                lbl = act.get_actor_label()
            except Exception:
                continue
            if lbl in PRESERVE_LABELS or cls_name in PRESERVE_CLASS_NAMES:
                continue
            if cls_name == "StaticMeshActor":
                if actor_sub.destroy_actor(act):
                    removed += 1
        print(f"clear_existing_removed_static_meshes={removed}")

    def write_png(path, size, pixel_fn):
        raw = b""
        for y in range(size):
            raw += b"\x00"
            for x in range(size):
                r, g, b = pixel_fn(x, y, size)
                raw += bytes((max(0, min(255, int(r))), max(0, min(255, int(g))), max(0, min(255, int(b)))))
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
        v = math.sin((x + seed * 37) * 12.9898 + (y + seed * 91) * 78.233) * 43758.5453
        return v - math.floor(v)

    try:
        texdir = os.path.join(unreal.Paths.project_saved_dir(), "GenTex")
    except Exception:
        texdir = "/work/GameTest/Saved/GenTex"
    os.makedirs(texdir, exist_ok=True)

    TEXTURES = {
        "sand":     lambda x, y, s: (196 + noise(x, y, s, 1) * 36, 164 + noise(x, y, s, 2) * 30, 112 + noise(x, y, s, 3) * 24),
        "dirt":     lambda x, y, s: (152 + noise(x, y, s, 31) * 32, 118 + noise(x, y, s, 32) * 26, 78 + noise(x, y, s, 33) * 20),
        "asphalt":  lambda x, y, s: (52 + noise(x, y, s, 7) * 22, 52 + noise(x, y, s, 8) * 22, 56 + noise(x, y, s, 9) * 22),
        "brick":    lambda x, y, s: (150, 74, 52) if ((y // 16) % 2 == 0 and (x + (32 if (y // 32) % 2 else 0)) % 64 < 3) or y % 16 < 2 else (168 + noise(x, y, s, 10) * 30, 92 + noise(x, y, s, 11) * 22, 64 + noise(x, y, s, 12) * 18),
        "plaster":  lambda x, y, s: (214 + noise(x, y, s, 13) * 22, 196 + noise(x, y, s, 14) * 20, 164 + noise(x, y, s, 15) * 18),
        "concrete": lambda x, y, s: (158 + noise(x, y, s, 16) * 26, 156 + noise(x, y, s, 17) * 26, 148 + noise(x, y, s, 18) * 24),
        "wood":     lambda x, y, s: (128 + math.sin(y * 0.55) * 26 + noise(x, y, s, 19) * 16, 82 + math.sin(y * 0.55) * 18, 44),
        "roof":     lambda x, y, s: (112 + noise(x, y, s, 23) * 24, 92 + noise(x, y, s, 24) * 20, 76 + noise(x, y, s, 25) * 16),
    }
    tex_assets = {}
    for name, fn in TEXTURES.items():
        try:
            png = os.path.join(texdir, name + ".png")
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
        "sand":     make_material("M_Sand", .34, .26, .16, .95, "sand", 60),
        "dirt":     make_material("M_Dirt", .28, .20, .12, .96, "dirt", 30),
        "asphalt":  make_material("M_Asphalt", .03, .03, .035, .95, "asphalt", 30),
        "brick":    make_material("M_Brick", .32, .16, .10, .9, "brick", 3),
        "plaster":  make_material("M_Plaster", .55, .48, .36, .9, "plaster", 2),
        "plaster2": make_material("M_Plaster2", .48, .40, .30, .9, "plaster", 2),
        "concrete": make_material("M_Concrete", .30, .29, .27, .9, "concrete", 2),
        "roof":     make_material("M_Roof", .20, .16, .12, .9, "roof", 3),
        "white":    make_material("M_White", .72, .72, .70, .6),
        "glass":    make_material("M_Glass", .05, .10, .14, .15),
        "door":     make_material("M_Door", .16, .08, .04, .8, "wood", 1),
        "red":      make_material("M_Red", .55, .05, .05, .5),
    }

    def spawn(cls, x, y, z, yaw=0.0):
        return actor_sub.spawn_actor_from_class(cls, unreal.Vector(x, y, z),
            unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))

    cube = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Cube")
    sphere = unreal.EditorAssetLibrary.load_asset("/Engine/BasicShapes/Sphere")

    def box(x, y, z, sx, sy, sz, yaw=0.0, mesh=None, mat=None, label=None, folder=None, collide=True):
        a = spawn(unreal.StaticMeshActor, x, y, z, yaw)
        c = a.get_editor_property("static_mesh_component")
        c.set_editor_property("static_mesh", mesh or cube)
        if not collide:
            c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        if mat:
            c.set_material(0, MAT[mat])
        a.set_actor_scale3d(unreal.Vector(sx, sy, sz))
        if label:
            try:
                a.set_actor_label(label)
            except Exception:
                pass
        if folder:
            try:
                a.set_folder_path(folder)
            except Exception:
                pass
        return a

    # ---------- 1) Flat Ground & SpawnPlaza (only in replace mode; preserved in clear_existing) ----------
    if mode == "replace":
        box(0, 0, -50, 400, 400, 1, mat="sand", label="Ground", folder="Jan1_Ground")
        box(0, 0, 0, 26, 26, 0.05, mat="concrete", label="SpawnPlaza", folder="Jan1_Ground")

    # ---------- 2) 5 Roads (3 Paki asphalt + 2 Kachi dirt) ----------
    for rid, surf, rw_m, sx, sy, ex, ey in ROADS:
        mx = (sx + ex) * 0.5
        my = (sy + ey) * 0.5
        length_m = math.hypot(ex - sx, ey - sy) / 100.0
        yaw = math.degrees(math.atan2(ey - sy, ex - sx))
        is_paki = (surf == "paki_asphalt")
        z_cm = 2.0 if is_paki else 1.5
        mat_key = "asphalt" if is_paki else "dirt"
        folder = "Jan1_Roads_Paki" if is_paki else "Jan1_Roads_Kachi"
        box(mx, my, z_cm, length_m, rw_m, 0.04, yaw=yaw, mat=mat_key, label=rid, folder=folder, collide=False)
        if is_paki:
            # Dashed white centerlines skipping SpawnPlaza
            ux = (ex - sx) / max(1.0, math.hypot(ex - sx, ey - sy))
            uy = (ey - sy) / max(1.0, math.hypot(ex - sx, ey - sy))
            total_cm = math.hypot(ex - sx, ey - sy)
            d_cm = 1000.0
            while d_cm < total_cm - 1000.0:
                dx = sx + ux * d_cm
                dy = sy + uy * d_cm
                if abs(dx) > 1500.0 or abs(dy) > 1500.0:
                    box(dx, dy, 4.5, 3.0, 0.22, 0.03, yaw=yaw, mat="white", folder=folder, collide=False)
                d_cm += 1400.0

    # ---------- 3) 44 Houses (compact realistic blockout: body + roof + door + 2 windows) ----------
    for hid, arch, cx, cy, w, d, ht, yaw, wall_mat in HOUSES:
        rad = math.radians(yaw)
        cos_y, sin_y = math.cos(rad), math.sin(rad)
        def loc(lx_cm, ly_cm, lz_cm):
            return (cx + lx_cm * cos_y - ly_cm * sin_y,
                    cy + lx_cm * sin_y + ly_cm * cos_y, lz_cm)

        # Main structure + roof slab
        box(cx, cy, ht * 50.0, w, d, ht, yaw=yaw, mat=wall_mat, label=hid, folder="Jan1_Houses")
        box(cx, cy, ht * 100.0 + 18.0, w + 0.4, d + 0.4, 0.36, yaw=yaw, mat="roof", label=hid + "_Roof", folder="Jan1_Houses")
        # Front door + 2 front windows (local -Y face)
        fy = -(d * 50.0 + 6.0)
        dx, dy, dz = loc(0.0, fy, 115.0)
        box(dx, dy, dz, 1.3, 0.14, 2.3, yaw=yaw, mat="door", folder="Jan1_Houses")
        for wx in (-w * 28.0, w * 28.0):
            gx, gy, gz = loc(wx, fy, 190.0)
            box(gx, gy, gz, 1.5, 0.12, 1.3, yaw=yaw, mat="glass", folder="Jan1_Houses")

    # ---------- 4) 1 Hospital (white plaster + red cross on roof & front + parking forecourt) ----------
    hid, hx, hy, hw, hd, hh, hyaw = HOSPITAL
    box(hx, hy, hh * 50.0, hw, hd, hh, yaw=hyaw, mat="white", label=hid, folder="Jan1_Hospital")
    box(hx, hy, hh * 100.0 + 20.0, hw + 0.6, hd + 0.6, 0.4, yaw=hyaw, mat="concrete", label=hid + "_Roof", folder="Jan1_Hospital")
    # Roof red cross (clearly visible from overhead/street)
    box(hx, hy, hh * 100.0 + 46.0, 9.0, 2.4, 0.16, yaw=hyaw, mat="red", label=hid + "_CrossX", folder="Jan1_Hospital")
    box(hx, hy, hh * 100.0 + 46.0, 2.4, 9.0, 0.16, yaw=hyaw, mat="red", label=hid + "_CrossY", folder="Jan1_Hospital")
    # Front red cross sign + entrance glass + north forecourt pad
    box(hx, hy + hd * 50.0 + 10.0, hh * 72.0, 3.6, 0.2, 1.0, yaw=hyaw, mat="red", label=hid + "_SignX", folder="Jan1_Hospital")
    box(hx, hy + hd * 50.0 + 10.0, hh * 72.0, 1.0, 0.2, 3.6, yaw=hyaw, mat="red", label=hid + "_SignY", folder="Jan1_Hospital")
    box(hx, hy + hd * 50.0 + 8.0, 150.0, 4.6, 0.2, 3.0, yaw=hyaw, mat="glass", label=hid + "_Entry", folder="Jan1_Hospital")
    box(hx, hy + hd * 50.0 + 600.0, 2.5, 22.0, 10.0, 0.05, yaw=hyaw, mat="concrete", label=hid + "_Forecourt", folder="Jan1_Hospital", collide=False)

    # ---------- 5) SkyDome, Lighting, Fog, Exposure, PlayerStart (preserved 1:1 from tools/create_level.py) ----------
    if mode == "replace":
        try:
            def sky_pixel(x, y, s):
                t = y / float(s)
                if t < 0.5:
                    k = t / 0.5
                    return (38 + 70 * k, 96 + 74 * k, 205 + 35 * k)
                k = (t - 0.5) / 0.5
                return (108 + 90 * k, 170 + 55 * k, 240 - 30 * k)
            png = os.path.join(texdir, "skygrad.png")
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

        spawn(unreal.SkyAtmosphere, 0, 0, 0)
        sun = spawn(unreal.DirectionalLight, 0, 0, 5000)
        sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=30.0), False)
        try:
            c = sun.get_component_by_class(unreal.DirectionalLightComponent)
            c.set_editor_property("intensity", 3.5)
            c.set_editor_property("atmosphere_sun_light", True)
            c.set_editor_property("cast_shadows", True)
        except Exception as e:
            print("sun warning", e)
        sky = spawn(unreal.SkyLight, 0, 0, 3000)
        try:
            c = sky.get_component_by_class(unreal.SkyLightComponent)
            c.set_editor_property("intensity", 1.0)
            c.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_CAPTURED_SCENE)
        except Exception as e:
            print("sky warning", e)
        fog = spawn(unreal.ExponentialHeightFog, 0, 0, 0)
        try:
            c = fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
            c.set_editor_property("fog_density", 0.00030)
            c.set_editor_property("fog_height_falloff", 0.2)
            c.set_editor_property("fog_inscattering_color", unreal.LinearColor(0.55, 0.72, 0.95, 1.0))
        except Exception as e:
            print("fog warning", e)
        try:
            fill = spawn(unreal.PointLight, -650, 0, 420)
            fc = fill.get_component_by_class(unreal.PointLightComponent)
            fc.set_editor_property("intensity", 90000.0)
            fc.set_editor_property("attenuation_radius", 2600.0)
            fc.set_editor_property("cast_shadows", False)
        except Exception as e:
            print("fill warning", e)
        try:
            ppv = spawn(unreal.PostProcessVolume, 0, 0, 500)
            ppv.set_editor_property("unbound", True)
            st = ppv.get_editor_property("settings")
            st.set_editor_property("override_auto_exposure_bias", True)
            st.set_editor_property("auto_exposure_bias", 0.6)
            ppv.set_editor_property("settings", st)
        except Exception as e:
            print("ppv warning", e)

        ps = spawn(unreal.PlayerStart, 0, 0, 300)
        ps.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=0.0, yaw=0.0), False)

    print(f"HOUSES={len(HOUSES)} HOSPITAL=1 ROADS={len(ROADS)}")
    print("save:", level_sub.save_current_level())
    print("CREATE_LEVEL_JAN1_SIMPLE_DONE")


def _parse_mode(argv):
    for i, arg in enumerate(argv):
        if arg == "--mode" and i + 1 < len(argv):
            return argv[i + 1]
        if arg.startswith("--mode="):
            return arg.split("=", 1)[1]
    return "replace"


if __name__ == "__main__":
    mode = _parse_mode(sys.argv[1:])
    if "--selftest" in sys.argv:
        if mode not in ("replace", "clear_existing"):
            print(f"FAIL: invalid --mode {mode}")
            sys.exit(1)
        run_selftest()
    else:
        build_in_ue5(mode=mode)
