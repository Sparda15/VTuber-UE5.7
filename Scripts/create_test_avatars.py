"""Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>."""
import unreal

tools = unreal.AssetToolsHelpers.get_asset_tools()
base = '/Game/VTuberTests'
unreal.EditorAssetLibrary.make_directory(base + '/Materials')
for name, unlit in [('M_Flat', True), ('M_Soft', False)]:
    path = base + '/Materials/' + name
    material = unreal.load_asset(path)
    if material is None:
        material = tools.create_asset(name, base + '/Materials', unreal.Material, unreal.MaterialFactoryNew())
    unreal.MaterialEditingLibrary.delete_all_material_expressions(material)
    material.set_editor_property('shading_model', unreal.MaterialShadingModel.MSM_UNLIT if unlit else unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    color = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionVectorParameter, -300, 0)
    color.set_editor_property('parameter_name', 'Color')
    color.set_editor_property('default_value', unreal.LinearColor(.1, .6, .7, 1))
    unreal.MaterialEditingLibrary.connect_material_property(color, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR if unlit else unreal.MaterialProperty.MP_BASE_COLOR)
    if not unlit:
        rough = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionConstant, -300, 180)
        rough.set_editor_property('r', .55)
        unreal.MaterialEditingLibrary.connect_material_property(rough, '', unreal.MaterialProperty.MP_ROUGHNESS)
        fill = unreal.MaterialEditingLibrary.create_material_expression(material, unreal.MaterialExpressionMultiply, -100, 300)
        fill.set_editor_property('const_b', .16)
        unreal.MaterialEditingLibrary.connect_material_expressions(color, '', fill, 'A')
        unreal.MaterialEditingLibrary.connect_material_property(fill, '', unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    unreal.MaterialEditingLibrary.recompile_material(material)
    unreal.EditorAssetLibrary.save_loaded_asset(material)

parent = unreal.load_class(None, '/Script/VTuberLab.VTuberTestAvatar')
for name, flat in [('BP_TestPuppet2D', True), ('BP_TestPuppet3D', False)]:
    path = base + '/' + name
    blueprint = unreal.load_asset(path)
    if blueprint is None:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property('parent_class', parent)
        blueprint = tools.create_asset(name, base, unreal.Blueprint, factory)
    unreal.BlueprintEditorLibrary.compile_blueprint(blueprint)
    cdo = unreal.get_default_object(blueprint.generated_class())
    cdo.set_editor_property('bFlat2D', flat)
    unreal.EditorAssetLibrary.save_loaded_asset(blueprint)

level = base + '/L_ExpressionGallery'
subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not unreal.EditorAssetLibrary.does_asset_exist(level):
    subsystem.new_level(level)
else:
    subsystem.load_level(level)
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
world.get_world_settings().set_editor_property('default_game_mode', unreal.load_class(None, '/Script/VTuberLab.VTuberGalleryGameMode'))
subsystem.save_current_level()
unreal.log('VTUBER_GALLERY_ASSETS_READY')
