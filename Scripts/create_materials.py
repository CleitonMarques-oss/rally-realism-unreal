import unreal

TOOLS = unreal.AssetToolsHelpers.get_asset_tools()
MEL = unreal.MaterialEditingLibrary
PATH = "/Game/Rally"


def make(name, vertex_color, translucent=False):
    full = f"{PATH}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(full):
        return unreal.load_asset(full)
    mat = TOOLS.create_asset(name, PATH, unreal.Material, unreal.MaterialFactoryNew())
    if translucent:
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    if vertex_color:
        node = MEL.create_material_expression(mat, unreal.MaterialExpressionVertexColor, -600, 0)
        MEL.connect_material_property(node, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        if translucent:
            MEL.connect_material_property(node, "A", unreal.MaterialProperty.MP_OPACITY)
    else:
        color = MEL.create_material_expression(mat, unreal.MaterialExpressionVectorParameter, -600, -200)
        color.set_editor_property("parameter_name", "Color")
        color.set_editor_property("default_value", unreal.LinearColor(1, 1, 1, 1))
        MEL.connect_material_property(color, "", unreal.MaterialProperty.MP_BASE_COLOR)
        inst = MEL.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -600, 100)
        inst.set_editor_property("data_index", 0)
        for index, channel in ((1, "G"), (2, "B")):
            extra = MEL.create_material_expression(mat, unreal.MaterialExpressionPerInstanceCustomData, -600, 100 + index * 160)
            extra.set_editor_property("data_index", index)
            append = MEL.create_material_expression(mat, unreal.MaterialExpressionAppendVector, -350, index * 120)
            MEL.connect_material_expressions(inst if index == 1 else append, "" if index == 1 else "", append, "A")
            MEL.connect_material_expressions(extra, "", append, "B")
            if index == 2:
                multiply = MEL.create_material_expression(mat, unreal.MaterialExpressionMultiply, -150, 0)
                MEL.connect_material_expressions(color, "", multiply, "A")
                MEL.connect_material_expressions(append, "", multiply, "B")
                MEL.connect_material_property(multiply, "", unreal.MaterialProperty.MP_BASE_COLOR)
    rough = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 500)
    rough.set_editor_property("parameter_name", "Roughness")
    rough.set_editor_property("default_value", 0.85)
    MEL.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    metal = MEL.create_material_expression(mat, unreal.MaterialExpressionScalarParameter, -600, 650)
    metal.set_editor_property("parameter_name", "Metallic")
    metal.set_editor_property("default_value", 0.0)
    MEL.connect_material_property(metal, "", unreal.MaterialProperty.MP_METALLIC)
    MEL.recompile_material(mat)
    unreal.EditorAssetLibrary.save_loaded_asset(mat)
    return mat


make("M_Rally", False)
make("M_RallyVC", True)
make("M_Dust", True, True)
unreal.log("Rally: materiais criados em /Game/Rally")
