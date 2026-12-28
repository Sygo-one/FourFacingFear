"""Creates the meshes, textures and materials of the apparition in /Game/Monster. Run it with ImportMonster.bat."""

import os
import traceback

import unreal

PROJECT = unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())
SOURCE = os.path.join(PROJECT, "RawMesh", "Monster")
RESULT = os.path.join(PROJECT, "Saved", "ImportMonster.txt")
FOLDER = "/Game/Monster"

# Longest side of each part, in centimeters
PARTS = {"MonsterHead": 60, "MonsterBody": 170, "MonsterArm": 81}

tools = unreal.AssetToolsHelpers.get_asset_tools()
materials = unreal.MaterialEditingLibrary


def import_file(name, extension, options=None):
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", os.path.join(SOURCE, name + extension))
    task.set_editor_property("destination_path", FOLDER)
    task.set_editor_property("destination_name", name)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", False)
    if options:
        task.set_editor_property("options", options)
    tools.import_asset_tasks([task])

    asset = unreal.load_asset(f"{FOLDER}/{name}")
    if not asset:
        raise RuntimeError(f"{name}{extension} was not imported")
    return asset


def import_texture(name, is_normal):
    texture = import_file(name, ".png")
    texture.set_editor_property("srgb", not is_normal)
    if is_normal:
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    # It is only seen for a second: it must be sharp right away
    texture.set_editor_property("never_stream", True)
    return texture


def import_mesh(name):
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
    return import_file(name, ".fbx", options)


def get_material(name):
    path = f"{FOLDER}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        material = unreal.load_asset(path)
        materials.delete_all_material_expressions(material)
        return material
    return tools.create_asset(name, FOLDER, unreal.Material, unreal.MaterialFactoryNew())


def create_skin(name, color, normal):
    material = get_material(name)

    sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 0)
    sample.set_editor_property("texture", color)
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    materials.connect_material_property(sample, "A", unreal.MaterialProperty.MP_ROUGHNESS)

    sample = materials.create_material_expression(material, unreal.MaterialExpressionTextureSample, -400, 300)
    sample.set_editor_property("texture", normal)
    sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    materials.connect_material_property(sample, "RGB", unreal.MaterialProperty.MP_NORMAL)

    materials.recompile_material(material)
    return material


def create_hair(name):
    material = get_material(name)

    color = materials.create_material_expression(material, unreal.MaterialExpressionConstant3Vector, -400, 0)
    color.set_editor_property("constant", unreal.LinearColor(0.006, 0.005, 0.005, 1.0))
    materials.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)

    # Looks wet
    roughness = materials.create_material_expression(material, unreal.MaterialExpressionConstant, -400, 200)
    roughness.set_editor_property("r", 0.32)
    materials.connect_material_property(roughness, "", unreal.MaterialProperty.MP_ROUGHNESS)

    materials.recompile_material(material)
    return material


def run():
    lines = []
    hair = create_hair("M_MonsterHair")

    for part, expected_size in PARTS.items():
        color = import_texture(f"T_{part}_Color", False)
        normal = import_texture(f"T_{part}_Normal", True)
        skin = create_skin(f"M_{part}", color, normal)
        mesh = import_mesh(f"SM_{part}")

        slots = [str(slot.get_editor_property("material_slot_name")) for slot in mesh.get_editor_property("static_materials")]
        for index, slot in enumerate(slots):
            mesh.set_material(index, hair if "Hair" in slot else skin)

        box = mesh.get_bounding_box()
        size = box.max - box.min
        lines.append(f"{part}: slots {slots}, min {box.min}, max {box.max}")
        if abs(max(size.x, size.y, size.z) / expected_size - 1.0) > 0.1:
            raise RuntimeError(f"Wrong size. {lines[-1]}")

    if not unreal.EditorAssetLibrary.save_directory(FOLDER, only_if_is_dirty=False):
        raise RuntimeError("The assets could not be saved")
    return lines


try:
    result = "OK\n" + "\n".join(run())
except Exception:
    result = "FAILED\n" + traceback.format_exc()

unreal.log(result)
with open(RESULT, "w", encoding="utf-8") as file:
    file.write(result)
