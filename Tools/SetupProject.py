"""Creates the meshes, textures, materials, sounds and levels made outside of Unreal. Run it with SetupProject.bat."""

import os
import traceback

import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
RESULT = os.path.join(PROJECT, "Saved", "SetupProject.txt")
MESHES = os.path.join(PROJECT, "RawMesh")
SOUNDS = os.path.join(PROJECT, "RawAudio")

# Folder, then longest side of each sculpted part in centimeters
SCULPTED = {
    "Monster": {"MonsterHead": 60, "MonsterBody": 170, "MonsterArm": 81},
    "Momo": {"MomoHead": 72, "MomoBody": 111, "MomoArms": 109, "MomoLeg": 75},
    "Den": {"BoarHead": 78, "BoarBody": 210, "BoarUpperArm": 61, "BoarForearm": 77,
            "PlayerGrip": 58, "PlayerSleeve": 66, "BoarGrip": 78,
            "BoarTorso": 129, "BoarLegs": 80, "PlayerScrub": 55},
}
HAIR_COLORS = {"Monster": (0.006, 0.005, 0.005), "Momo": (0.75, 0.72, 0.66), "Den": (0.035, 0.022, 0.015)}

# Material of the den: texture used twice, or color, roughness and metal
DEN_TEXTURES = {"Wood": "Planks", "Earth": "Earth", "Felt": "Felt", "Brick": "Brick", "Concrete": "Concrete",
                "Wallpaper": "Wallpaper"}
DEN_COLORS = {
    "Sofa": ((0.085, 0.12, 0.135), 0.95, 0.0),
    "Straw": ((0.42, 0.26, 0.10), 0.85, 0.0),
    "Sausage": ((0.30, 0.065, 0.028), 0.28, 0.0),
    "Fish": ((0.75, 0.20, 0.02), 0.35, 0.0),
    "Beam": ((0.045, 0.027, 0.015), 0.75, 0.0),
    "Red": ((0.22, 0.012, 0.012), 0.85, 0.0),
    "Black": ((0.012, 0.012, 0.013), 0.7, 0.0),
    "Green": ((0.01, 0.16, 0.05), 0.7, 0.0),
    "Gold": ((0.62, 0.40, 0.12), 0.32, 1.0),
    "Iron": ((0.09, 0.085, 0.08), 0.5, 1.0),
    "White": ((0.62, 0.58, 0.50), 0.3, 0.0),
    "Bottle": ((0.015, 0.06, 0.02), 0.12, 0.0),
    "Bottle2": ((0.12, 0.04, 0.008), 0.12, 0.0),
    "Bottle3": ((0.05, 0.012, 0.012), 0.12, 0.0),
    "ChipBlue": ((0.012, 0.05, 0.22), 0.4, 0.0),
    "ChipRed": ((0.35, 0.015, 0.015), 0.4, 0.0),
    "Water": ((0.03, 0.045, 0.04), 0.05, 0.0),
    "Root": ((0.05, 0.032, 0.02), 0.85, 0.0),
    "Glow": ((1.0, 0.55, 0.2), 0.5, 0.0),
    "Rust": ((0.13, 0.05, 0.025), 0.7, 0.4),
    "Blood": ((0.10, 0.004, 0.004), 0.25, 0.0),
    "Cloth": ((0.30, 0.27, 0.22), 0.95, 0.0),
    "Mirror": ((0.55, 0.57, 0.58), 0.04, 1.0),
    "Stone": ((0.11, 0.105, 0.095), 0.85, 0.0),
    "GlowScreen": ((0.25, 0.40, 0.55), 0.3, 0.0),
    "GlowRed": ((1.0, 0.03, 0.02), 0.5, 0.0),
    "GlowGreen": ((0.05, 1.0, 0.15), 0.5, 0.0),
    "GlowBlue": ((0.05, 0.35, 1.0), 0.5, 0.0),
    "Mustard": ((0.55, 0.30, 0.02), 0.45, 0.0),
    "Shirt": ((0.25, 0.02, 0.02), 0.8, 0.0),
    "Night": ((0.03, 0.05, 0.10), 0.12, 0.0),
    "TeamRed": ((0.42, 0.018, 0.016), 0.7, 0.0),
    "TeamYellow": ((0.66, 0.38, 0.02), 0.7, 0.0),
    "TeamBlue": ((0.012, 0.085, 0.42), 0.7, 0.0),
    "TeamGreen": ((0.015, 0.25, 0.045), 0.7, 0.0),
    "TeamPink": ((0.78, 0.13, 0.36), 0.7, 0.0),
    "Skin": ((0.62, 0.58, 0.50), 0.4, 0.0),
    "SkinPorcelain": ((0.62, 0.58, 0.50), 0.4, 0.0),
    "SkinPeach": ((0.64, 0.36, 0.23), 0.4, 0.0),
    "SkinTan": ((0.42, 0.215, 0.11), 0.4, 0.0),
    "SkinBrown": ((0.20, 0.088, 0.042), 0.4, 0.0),
    "SkinDark": ((0.085, 0.038, 0.02), 0.4, 0.0),
    "SkinGreen": ((0.24, 0.42, 0.13), 0.4, 0.0),
    "SkinBlue": ((0.20, 0.40, 0.60), 0.4, 0.0),
    "SkinPurple": ((0.33, 0.17, 0.50), 0.4, 0.0),
    "Hair": ((0.045, 0.027, 0.015), 0.75, 0.0),
    "HairBlack": ((0.012, 0.012, 0.013), 0.7, 0.0),
    "HairBlond": ((0.62, 0.40, 0.12), 0.75, 0.0),
    "HairOrange": ((0.50, 0.13, 0.018), 0.75, 0.0),
    "HairWhite": ((0.62, 0.60, 0.56), 0.75, 0.0),
    "HairPink": ((0.62, 0.11, 0.25), 0.75, 0.0),
}

# How bright the materials that glow are
GLOWS = {"Glow": 8.0, "GlowScreen": 1.0, "GlowRed": 3.0, "GlowGreen": 2.0, "GlowBlue": 3.0}

DEN_MESHES = ["DenRoom", "Roulette", "RouletteWheel", "BoarTable", "DenSink", "Plate", "DenDoor", "Padlock", "Key",
              "Chip10", "Chip50", "Chair",
              "BeerMug", "Beer", "BlackjackTable", "SpyScreen", "Card", "CactusPot", "Cactus"]
DEN_MESHES += ["Sign" + name for name in ("ArmWrestling", "BeerDuel", "Blackjack", "Roulette", "Dishes", "Television", "WayOut")]

# The attic of the den, and the trapdoor that leads to it
DEN_MESHES += ["AtticRoom", "AtticPanel", "AtticHole", "AtticPiano", "AtticBroom", "AtticRope", "AtticPlank", "StunStar", "RescueHatch"]

# In the cellar: the objects of the rooms, then the building
DEN_MESHES += ["Cellar" + name for name in (
    "Clock", "Piano", "Bathtub", "Wheelchair", "Crib", "Mirror", "Coffin", "Barrels", "Washer", "Wardrobe", "Cage", "Fridge",
    "Gramophone", "Boiler", "Candles", "Dummy", "TV", "Well", "Bed",
    "Wall", "Arch", "Post", "Floor", "Ceiling", "Gate", "Lamp", "Lever", "Handle")]

# The living rooms of the glyph puzzle
DEN_MESHES += ["ManorWall", "ManorWallHalf", "ManorDoorway", "ManorWindow", "ManorFloor", "ManorCeiling", "ManorDoor", "Fireplace",
               "Chandelier", "Bookcase", "Armchair", "Rug", "CandleTable", "PictureFrame", "GlyphFrame", "ExitMat",
               "PictureBoar", "PictureMonster"]
DEN_MESHES += ["Chainsaw"]
DEN_MESHES += ["Salon" + name for name in ("Room", "Rug", "Flap", "Mat", "Table", "Sofa", "Chair", "Block", "Truck", "Yarn",
                                        "Slipper", "Paper", "Bowl", "Vacuum", "Climb", "Ropes",
                                        "PilesTable", "PilesArmchair", "PilesChair")]
DEN_MESHES += ["Item" + name for name in ("Sausage", "Mouse", "MouseKey", "Clock", "Box", "Lid", "Crank", "Spring", "Glove")]

# Pictures of the map of the cellar: the objects, then the rest
DEN_MESHES += ["Icon" + name for name in (
    "Clock", "Piano", "Bathtub", "Wheelchair", "Crib", "Mirror", "Coffin", "Barrels", "Washer", "Wardrobe", "Cage", "Fridge",
    "Gramophone", "Boiler", "Candles", "Dummy", "TV", "Well", "Bed", "Lever", "Key", "Creature", "DiscDecoy", "DiscHide",
    "DiscPassage", "DiscTrap", "DiscCreature", "Gate", "WayIn")]

# The photo studio: the figures with their accessories, then the room
DEN_MESHES += ["Figure" + name for name in ("Torso", "Head", "DummyHead", "UpperArm", "Forearm", "Thigh", "Shin")]
DEN_MESHES += ["Prop" + name for name in ("Hat", "Veil", "Moustache", "Duck", "Glasses", "Buoy")]
DEN_MESHES += ["Studio" + name for name in ("Camera", "Backdrop", "Curtain", "Mark", "Lamp", "Rack", "Crate", "Frame", "Canvas", "Photo")]
NUM_BACKDROPS = 5

# The faces of the players, their lamp, and the theater of the menus
NUM_LOOKS = {"Eyes": 8, "Mouth": 8, "Hair": 16}
DEN_MESHES += [f"Look{part}{index}" for part, count in NUM_LOOKS.items() for index in range(count)]
DEN_MESHES += ["LookHead", "LookNeck", "FigureLamp", "LobbyStage"]
PLAYER_ARMS = ("PlayerGrip", "PlayerSleeve", "PlayerScrub")

# Drawn on the screen
UI_TEXTURES = ("T_Key", "T_Dot", "T_Ring", "T_Coin",
               "T_Brush", "T_MouseLeft", "T_MouseRight", "T_LeverIcon",
               "T_MomoSleep", "T_MomoHalf", "T_MomoOpen", "T_MomoSees", "T_Edge",
               "T_FindSausage", "T_FindMouse", "T_FindClock", "T_FindBox", "T_HelpArm", "T_HelpBeer", "T_BoarEar")

DEN_SOUNDS = ["S_BoarGrunt", "S_BoarLaugh", "S_BoarRoar", "S_Coin", "S_Win", "S_Lose", "S_RouletteSpin", "S_Key",
              "S_Scrub", "S_Plate", "S_Unlock", "S_DenMusic", "S_ArmSlam", "S_ArmBlock", "S_ArmPush",
              "S_BoarTell", "S_BoarPant", "S_Tick", "S_BoarStrain1", "S_BoarStrain2", "S_BoarStrain3",
              "S_BoarSnort", "S_BoarPush", "S_BoarSqueal", "S_Chip",
              "S_RadioOn", "S_RadioOff", "S_RadioStatic", "S_CreatureStep", "S_CreatureGrowl", "S_CreatureChase",
              "S_Lever", "S_Gate", "S_Blip",
              "S_Cuckoo", "S_BadPiano", "S_Duck", "S_SlideUp", "S_SlideDown", "S_BabyCry", "S_Burp", "S_Cluck", "S_Honk",
              "S_LaughTrack", "S_Raspberry", "S_Boing", "S_Splat", "S_Squeak", "S_Tada", "S_Hiccup", "S_Giggle", "S_Steam",
              "S_Chairs", "S_Party", "S_Pop", "S_Flash", "S_Wood", "S_Photo",
              "S_Gulp", "S_Card", "S_DrumRoll", "S_Clink", "S_Pour", "S_Hmm",
              "S_MomoTease", "S_MomoAttack",
              "S_SawLoop", "S_SawCough", "S_SawStop", "S_SawStart", "S_MomoMrrp", "S_GiantStep", "S_Sizzle", "S_ToyRun",
              "S_AlarmRing", "S_Vacuum", "S_Slurp", "S_Throw", "S_MusicBox", "S_BoxPop",
              "S_PianoRoll", "S_CeilingCrack", "S_PianoCrash", "S_StunBirds", "S_Thud"]

# Only one of each in the whole house: they are in Lvl_House
SHARED_ACTORS = {"HouseAmbience", "DirectionalLight", "SkyLight", "SkyAtmosphere", "VolumetricCloud", "ExponentialHeightFog"}

HOUSE_LEVELS = ("Lvl_Puzzle_Glyphs", "Lvl_Puzzle_Cellar", "Lvl_Puzzle_Studio", "Lvl_Puzzle_Salon", "Lvl_Burrow", "Lvl_BoarDen")

# The den and its attic share the same doorstep, far enough from the house to hear nothing from it
DOORSTEP = unreal.Vector(20000.0, 500.0, 0.0)
CELLAR = unreal.Vector(0.0, 25000.0, 0.0)
STUDIO = unreal.Vector(0.0, 40000.0, 0.0)
SALON = unreal.Vector(0.0, 60000.0, 0.0)

tools = unreal.AssetToolsHelpers.get_asset_tools()
materials = unreal.MaterialEditingLibrary
assets = unreal.EditorAssetLibrary
report = []
imported = set()


def import_file(path, folder, options=None):
    name = os.path.splitext(os.path.basename(path))[0]

    # Nothing to do if the file has not changed since the last time
    saved = os.path.join(PROJECT, "Content", folder[len("/Game/"):], name + ".uasset")
    if os.path.exists(saved) and os.path.getmtime(saved) > os.path.getmtime(path):
        return unreal.load_asset(f"{folder}/{name}")

    imported.add(name)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", path)
    task.set_editor_property("destination_path", folder)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])

    asset = unreal.load_asset(f"{folder}/{name}")
    if not asset:
        raise RuntimeError(f"{path} was not imported")
    return asset


def import_texture(folder, name, never_stream):
    is_normal = name.endswith("_Normal")
    is_mask = name.endswith("_Mask")
    texture = import_file(os.path.join(MESHES, folder, name + ".png"), f"/Game/{folder}")
    if name not in imported:
        return texture
    texture.set_editor_property("srgb", not is_normal and not is_mask)
    if is_normal:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    # The monster is only seen for a second: it must be sharp right away
    texture.set_editor_property("never_stream", never_stream)
    return texture


def import_mesh(folder, name, solid):
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_mesh", True)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    data = options.get_editor_property("static_mesh_import_data")
    data.set_editor_property("combine_meshes", True)
    data.set_editor_property("auto_generate_collision", False)
    data.set_editor_property("generate_lightmap_u_vs", False)
    data.set_editor_property("normal_import_method", unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    mesh = import_file(os.path.join(MESHES, folder, f"SM_{name}.fbx"), f"/Game/{folder}", options)

    if solid and mesh.get_name() in imported:
        body = mesh.get_editor_property("body_setup")
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    return mesh


def assign_materials(mesh, get_slot_material):
    slots = [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
    if mesh.get_name() not in imported:
        return slots
    for index, slot in enumerate(slots):
        mesh.set_material(index, get_slot_material(slot))
    return slots


def get_material(folder, name):
    """New material, or None if there is already one with this name"""
    path = f"/Game/{folder}/{name}"
    if assets.does_asset_exist(path):
        return None
    return tools.create_asset(name, f"/Game/{folder}", unreal.Material, unreal.MaterialFactoryNew())


def finish_material(material):
    # Some walls are instances
    material.set_editor_property("used_with_instanced_static_meshes", True)
    materials.recompile_material(material)
    return material


def create_textured(folder, name, color, normal):
    material = get_material(folder, name)
    if not material:
        return unreal.load_asset(f"/Game/{folder}/{name}")

    sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 0)
    sample.set_editor_property("texture", color)
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    materials.connect_material_property(sample, "A", unreal.MaterialProperty.MP_ROUGHNESS)

    sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 300)
    sample.set_editor_property("texture", normal)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_NORMAL)
    return finish_material(material)


def create_picture(name, texture, cut_out=False, parameter=None, glow=0.35):
    """Matte picture. With a parameter, the game can change the picture. When it is cut out, its transparent parts are holes, and it is bright enough to be read in the dark"""
    material = get_material("Den", name)
    if not material:
        return unreal.load_asset(f"/Game/Den/{name}")

    if parameter:
        sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSampleParameter2D, -600, 0)
        sample.set_editor_property("parameter_name", parameter)
    else:
        sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -600, 0)
    sample.set_editor_property("texture", texture)
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    roughness = materials.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 300)
    roughness.set_editor_property("r", 0.6)
    materials.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    if cut_out:
        material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
        materials.connect_material_property(sample, "A", unreal.MaterialProperty.MP_OPACITY_MASK)
    if cut_out or parameter:
        multiply = materials.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 500)
        multiply.set_editor_property("const_b", glow)
        materials.connect_material_expressions(sample, "RGB", multiply, "A")
        materials.connect_material_property(multiply, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish_material(material)


def create_writing():
    """Letters painted by the game. Where nothing was painted, the picture is at -1"""
    material = get_material("Den", "M_Writing")
    if not material:
        return

    def add(node_class, x, y):
        return materials.create_material_expression(material, node_class, x, y)

    sample = add(unreal.MaterialExpressionTextureSampleParameter2D, -800, 0)
    sample.set_editor_property("parameter_name", "Writing")
    sample.set_editor_property("texture", unreal.load_asset("/Game/Den/T_PortraitBoar"))
    color = add(unreal.MaterialExpressionSaturate, -500, 0)
    materials.connect_material_expressions(sample, "RGB", color, "")
    materials.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Visible from -0.5
    mask = add(unreal.MaterialExpressionAdd, -500, 200)
    mask.set_editor_property("const_b", 0.8333)
    materials.connect_material_expressions(sample, "G", mask, "A")
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_MASKED)
    materials.connect_material_property(mask, "", unreal.MaterialProperty.MP_OPACITY_MASK)

    glow = add(unreal.MaterialExpressionMultiply, -300, 400)
    glow.set_editor_property("const_b", 0.3)
    materials.connect_material_expressions(color, "", glow, "A")
    materials.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    roughness = add(unreal.MaterialExpressionConstant, -300, 300)
    roughness.set_editor_property("r", 0.8)
    materials.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish_material(material)


def create_ghost():
    """See-through pictures of the map, for a gate that is not closed yet"""
    material = get_material("Den", "M_MapGhost")
    if not material:
        return

    sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -600, 0)
    sample.set_editor_property("texture", unreal.load_asset("/Game/Den/T_MapIcons"))
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    for output, factor, target in (("A", 0.5, unreal.MaterialProperty.MP_OPACITY), ("RGB", 0.3, unreal.MaterialProperty.MP_EMISSIVE_COLOR)):
        multiply = materials.create_material_expression(material, unreal.MaterialExpressionMultiply, -300, 200 if output == "A" else 400)
        multiply.set_editor_property("const_b", factor)
        materials.connect_material_expressions(sample, output, multiply, "A")
        materials.connect_material_property(multiply, "", target)
    finish_material(material)


def create_glass(name, color, opacity):
    material = get_material("Den", f"M_{name}")
    if not material:
        return unreal.load_asset(f"/Game/Den/M_{name}")

    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("two_sided", True)
    tint = materials.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 0)
    tint.set_editor_property("constant", unreal.LinearColor(*color, 1.0))
    materials.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
    for index, (value, target) in enumerate(((opacity, unreal.MaterialProperty.MP_OPACITY), (0.08, unreal.MaterialProperty.MP_ROUGHNESS))):
        node = materials.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 200 + 100 * index)
        node.set_editor_property("r", value)
        materials.connect_material_property(node, "", target)
    return finish_material(material)


def create_cards(texture):
    """13 cards on each line of the picture, one line per suit, then the back. The game picks the column and the row"""
    material = get_material("Den", "M_Card")
    if not material:
        return unreal.load_asset("/Game/Den/M_Card")

    def add(node_class, x, y):
        return materials.create_material_expression(material, node_class, x, y)

    corner = add(unreal.MaterialExpressionAppendVector, -900, 200)
    for index, name in enumerate(("Column", "Row")):
        parameter = add(unreal.MaterialExpressionScalarParameter, -1150, 200 + 120 * index)
        parameter.set_editor_property("parameter_name", name)
        materials.connect_material_expressions(parameter, "", corner, "AB"[index])
    total = add(unreal.MaterialExpressionAdd, -700, 0)
    materials.connect_material_expressions(add(unreal.MaterialExpressionTextureCoordinate, -900, 0), "", total, "A")
    materials.connect_material_expressions(corner, "", total, "B")
    size = add(unreal.MaterialExpressionConstant2Vector, -700, 200)
    size.set_editor_property("r", 1.0 / 13.0)
    size.set_editor_property("g", 1.0 / 5.0)
    place = add(unreal.MaterialExpressionMultiply, -550, 0)
    materials.connect_material_expressions(total, "", place, "A")
    materials.connect_material_expressions(size, "", place, "B")

    sample = add(unreal.MaterialExpressionTextureSample, -400, 0)
    sample.set_editor_property("texture", texture)
    materials.connect_material_expressions(place, "", sample, "UVs")
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)

    # Always easy to read
    glow = add(unreal.MaterialExpressionMultiply, -200, 300)
    glow.set_editor_property("const_b", 0.12)
    materials.connect_material_expressions(sample, "RGB", glow, "A")
    materials.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    material.set_editor_property("two_sided", True)
    return finish_material(material)


def create_ui():
    for name in UI_TEXTURES:
        texture = import_file(os.path.join(MESHES, "UI", name + ".png"), "/Game/UI")
        if name in imported:
            texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
            texture.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
            texture.set_editor_property("mip_gen_settings", unreal.TextureMipGenSettings.TMGS_NO_MIPMAPS)
            texture.set_editor_property("never_stream", True)


def create_plain(folder, name, color, roughness, metallic=0.0, glow=0.0):
    material = get_material(folder, name)
    if not material:
        return unreal.load_asset(f"/Game/{folder}/{name}")

    def add_constant(value, target, y):
        node = materials.create_material_expression(material, unreal.MaterialExpressionConstant, -400, y)
        node.set_editor_property("r", value)
        materials.connect_material_property(node, "", target)

    def add_color(scale, target, y):
        node = materials.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, y)
        node.set_editor_property("constant", unreal.LinearColor(color[0] * scale, color[1] * scale, color[2] * scale, 1.0))
        materials.connect_material_property(node, "", target)

    add_color(1.0, unreal.MaterialProperty.MP_BASE_COLOR, 0)
    add_constant(roughness, unreal.MaterialProperty.MP_ROUGHNESS, 200)
    add_constant(metallic, unreal.MaterialProperty.MP_METALLIC, 300)
    if name.startswith("M_Team"):
        # Also on the arms in first person
        material.set_editor_property("used_with_skeletal_mesh", True)
    if glow > 0.0:
        add_color(glow, unreal.MaterialProperty.MP_EMISSIVE_COLOR, 400)
    return finish_material(material)


def create_player_arm(part):
    """Arm whose sleeve and skin are painted by the game. The mask has the light of the sleeve, the light of the skin, then the rest"""
    mask = import_texture("Den", f"T_{part}_Mask", False)
    material = get_material("Den", f"M_{part}Paint")
    if not material:
        return

    def add_sample(texture, y, sampler):
        sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -900, y)
        sample.set_editor_property("texture", unreal.load_asset(texture) if isinstance(texture, str) else texture)
        sample.set_editor_property("sampler_type", sampler)
        return sample

    def multiply(first, first_output, second, second_output, y):
        node = materials.create_material_expression(material, unreal.MaterialExpressionMultiply, -350, y)
        materials.connect_material_expressions(first, first_output, node, "A")
        materials.connect_material_expressions(second, second_output, node, "B")
        return node

    def add(first, second, y):
        node = materials.create_material_expression(material, unreal.MaterialExpressionAdd, -150, y)
        materials.connect_material_expressions(first, "", node, "A")
        materials.connect_material_expressions(second, "", node, "B")
        return node

    def paint(name, output, scale, y):
        color = materials.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -900, y)
        color.set_editor_property("parameter_name", name)
        color.set_editor_property("default_value", unreal.LinearColor(0.5, 0.5, 0.5, 1.0))
        light = materials.create_material_expression(material, unreal.MaterialExpressionMultiply, -600, y)
        light.set_editor_property("const_b", scale)
        materials.connect_material_expressions(masks, output, light, "A")
        return multiply(color, "", light, "", y)

    colors = add_sample(f"/Game/Den/T_{part}_Color", 0, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    normals = add_sample(f"/Game/Den/T_{part}_Normal", 300, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    masks = add_sample(mask, 600, unreal.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
    rest = multiply(colors, "RGB", masks, "B", 0)
    painted = add(paint("Sleeve", "R", 1.5, 900), paint("Skin", "G", 1.25, 1200), 900)
    materials.connect_material_property(add(rest, painted, 0), "", unreal.MaterialProperty.MP_BASE_COLOR)
    materials.connect_material_property(colors, "A", unreal.MaterialProperty.MP_ROUGHNESS)
    materials.connect_material_property(normals, "RGB", unreal.MaterialProperty.MP_NORMAL)
    finish_material(material)


def create_sculpted():
    for folder, parts in SCULPTED.items():
        hair = create_plain(folder, f"M_{'Boar' if folder == 'Den' else folder}Hair", HAIR_COLORS[folder], 0.7 if folder == "Den" else 0.32)

        for part, expected_size in parts.items():
            color = import_texture(folder, f"T_{part}_Color", folder != "Den")
            normal = import_texture(folder, f"T_{part}_Normal", folder != "Den")
            skin = create_textured(folder, f"M_{part}", color, normal)
            mesh = import_mesh(folder, part, part == "BoarBody")
            slots = assign_materials(mesh, lambda slot: hair if "Hair" in slot else skin)

            box = mesh.get_bounding_box()
            size = box.max - box.min
            longest = max(size.x, size.y, size.z)
            report.append(f"{part}: {longest:.0f} cm, {slots}")
            if abs(longest / expected_size - 1.0) > 0.2:
                raise RuntimeError(f"Wrong size. {report[-1]}")

    for part in PLAYER_ARMS:
        create_player_arm(part)


def create_den():
    den_materials = {}
    for name, texture in DEN_TEXTURES.items():
        color = import_texture("Den", f"T_{texture}_Color", False)
        normal = import_texture("Den", f"T_{texture}_Normal", False)
        den_materials[name] = create_textured("Den", f"M_{name}", color, normal)
    for name, (color, roughness, metallic) in DEN_COLORS.items():
        den_materials[name] = create_plain("Den", f"M_{name}", color, roughness, metallic, GLOWS.get(name, 0.0))

    for name in ("PortraitBoar", "PortraitMonster", "MapIcons"):
        texture = import_texture("Den", f"T_{name}", name == "MapIcons")
        den_materials[name] = create_picture(f"M_{name}", texture, name == "MapIcons")

    for index in range(1, NUM_BACKDROPS + 1):
        texture = import_texture("Den", f"T_Backdrop{index}", True)
        den_materials[f"Backdrop{index}"] = create_picture(f"M_Backdrop{index}", texture)
    den_materials["Backdrop"] = den_materials["Backdrop1"]
    den_materials["Photo"] = create_picture("M_Photo", unreal.load_asset("/Game/Den/T_PortraitBoar"), parameter="Photo", glow=0.15)

    create_writing()
    create_ghost()
    den_materials["Glass"] = create_glass("Glass", (0.6, 0.75, 0.8), 0.22)
    den_materials["Aqua"] = create_glass("Aqua", (0.05, 0.28, 0.45), 0.6)
    den_materials["DenSigns"] = create_picture("M_DenSigns", import_texture("Den", "T_DenSigns", True), True, glow=0.6)
    den_materials["Card"] = create_cards(import_texture("Den", "T_Cards", True))

    for name in DEN_MESHES:
        mesh = import_mesh("Den", name, True)
        slots = assign_materials(mesh, lambda slot: den_materials[slot])
        report.append(f"{name}: {slots}")

    for name in DEN_SOUNDS:
        import_file(os.path.join(SOUNDS, name + ".wav"), "/Game/Audio")


def spawn(class_name, location, yaw=0.0):
    actor_class = unreal.load_class(None, class_name)
    actor = unreal.get_editor_subsystem(unreal.EditorActorSubsystem).spawn_actor_from_class(
        actor_class, location, unreal.Rotator(roll=0.0, pitch=0.0, yaw=yaw))
    if not actor:
        raise RuntimeError(f"{class_name} was not spawned")
    return actor


def get_world():
    return unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()


def create_level(name, fill):
    """Never touches a level that already exists"""
    path = f"/Game/Maps/{name}"
    if assets.does_asset_exist(path):
        report.append(f"{name}: kept")
        return

    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if not editor.new_level(path):
        raise RuntimeError(f"{path} was not created")
    try:
        fill()
        if not editor.save_current_level():
            raise RuntimeError(f"{path} was not saved")
    except Exception:
        # A half made level would be kept the next time
        editor.load_level("/Game/Maps/Lvl_MainMenu")
        assets.delete_asset(path)
        raise
    report.append(f"{name}: created")


def create_glyph_level():
    """Copy of the first level, without what belongs to the whole house"""
    path = "/Game/Maps/Lvl_Puzzle_Glyphs"
    editor = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    is_new = not assets.does_asset_exist(path)

    if is_new:
        if not editor.load_level("/Game/Maps/Lvl_Greybox"):
            raise RuntimeError("Lvl_Greybox was not found")
        if not unreal.EditorLoadingAndSavingUtils.save_map(get_world(), path):
            raise RuntimeError(f"{path} was not created")

    # Saving a copy does not open it: without this, the original would be changed instead
    if not editor.load_level(path):
        raise RuntimeError(f"{path} was not opened")

    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    shared = [actor for actor in actors.get_all_level_actors()
              if actor.get_class().get_name() in SHARED_ACTORS or "SkySphere" in actor.get_actor_label()]
    for actor in shared:
        actors.destroy_actor(actor)
    if shared and not editor.save_current_level():
        raise RuntimeError(f"{path} was not saved")
    report.append(f"Lvl_Puzzle_Glyphs: {'created' if is_new else 'kept'}, {len(shared)} shared actors removed")


def fill_den():
    spawn("/Script/FourFacingFear.BoarDen", DOORSTEP)
    spawn("/Script/FourFacingFear.RouletteTable", DOORSTEP + unreal.Vector(330.0, -250.0, 0.0))
    spawn("/Script/FourFacingFear.BoarTable", DOORSTEP + unreal.Vector(760.0, 0.0, 0.0))
    spawn("/Script/FourFacingFear.Boar", DOORSTEP + unreal.Vector(846.0, 0.0, 0.0), 180.0)
    spawn("/Script/FourFacingFear.DenSink", DOORSTEP + unreal.Vector(430.0, 400.0, 0.0), 90.0)


def fill_attic():
    spawn("/Script/FourFacingFear.Attic", DOORSTEP)


def fill_cellar():
    spawn("/Script/FourFacingFear.CellarPuzzle", CELLAR)
    spawn("/Script/FourFacingFear.EscapeZone", CELLAR + unreal.Vector(-1250.0, 0.0, 0.0))


def fill_studio():
    spawn("/Script/FourFacingFear.StudioPuzzle", STUDIO)


def fill_salon():
    spawn("/Script/FourFacingFear.SalonPuzzle", SALON)


def fill_house():
    spawn("/Script/FourFacingFear.HouseAmbience", unreal.Vector(0.0, 500.0, 0.0))

    # Only used in the editor, the ambience removes them in game
    sun = spawn("/Script/Engine.DirectionalLight", unreal.Vector(0.0, 0.0, 800.0))
    sun.set_actor_rotation(unreal.Rotator(roll=0.0, pitch=-50.0, yaw=30.0), False)
    spawn("/Script/Engine.SkyAtmosphere", unreal.Vector(0.0, 0.0, 0.0))
    spawn("/Script/Engine.SkyLight", unreal.Vector(0.0, 0.0, 900.0))

    unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).save_current_level()


def add_levels_to_house():
    """Puts every part of the house in Lvl_House, without changing the ones that are already there"""
    path = "/Game/Maps/Lvl_House"
    if not unreal.get_editor_subsystem(unreal.LevelEditorSubsystem).load_level(path):
        raise RuntimeError(f"{path} was not opened")

    world = get_world()
    present = [level.get_path_name().split(".")[0] for level in unreal.EditorLevelUtils.get_levels(world)]
    missing = [name for name in HOUSE_LEVELS if f"/Game/Maps/{name}" not in present]
    for name in missing:
        if not unreal.EditorLevelUtils.add_level_to_world(world, f"/Game/Maps/{name}", unreal.LevelStreamingAlwaysLoaded):
            raise RuntimeError(f"{name} was not added to Lvl_House")
    if missing and not unreal.EditorLoadingAndSavingUtils.save_map(world, path):
        raise RuntimeError("Lvl_House was not saved")
    report.append(f"Lvl_House: {len(present) - 1} levels, added {missing}")


def save_folder(folder):
    if not assets.save_directory(folder, only_if_is_dirty=True):
        raise RuntimeError(f"{folder} was not saved")


def run():
    create_sculpted()
    create_den()
    create_ui()
    save_folder("/Game/Monster")
    save_folder("/Game/Momo")
    save_folder("/Game/Den")
    save_folder("/Game/Audio")
    save_folder("/Game/UI")

    create_glyph_level()
    create_level("Lvl_BoarDen", fill_den)
    create_level("Lvl_Burrow", fill_attic)
    create_level("Lvl_Puzzle_Cellar", fill_cellar)
    create_level("Lvl_Puzzle_Studio", fill_studio)
    create_level("Lvl_Puzzle_Salon", fill_salon)
    create_level("Lvl_House", fill_house)
    add_levels_to_house()


try:
    run()
    result = "OK\n" + "\n".join(report)
except Exception:
    result = "FAILED\n" + traceback.format_exc() + "\n".join(report)

unreal.log(result)
with open(RESULT, "w", encoding="utf-8") as file:
    file.write(result)
