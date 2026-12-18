"""Create V's male and female base MetaHuman characters.

Run inside the Unreal Editor (Python) with the MetaHumanCharacter plugin enabled.
Steps per character: create asset -> body proportions -> auto-rig face -> assemble.
Only touches /Game/V/Characters/.
"""
import unreal

ROOT = "/Game/V/Characters"

# Target measurements in cm. Medieval survivors: athletic, not bodybuilders.
CHARACTERS = {
    "MH_V_Male": {"height": 182.0},
    "MH_V_Female": {"height": 168.0},
}

subsystem = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
asset_tools = unreal.AssetToolsHelpers.get_asset_tools()


def get_or_create(name):
    path = f"{ROOT}/{name}.{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        return unreal.load_asset(path)
    return asset_tools.create_asset(
        asset_name=name,
        package_path=ROOT,
        asset_class=unreal.MetaHumanCharacter,
        factory=unreal.new_object(type=unreal.MetaHumanCharacterFactoryNew),
    )


def set_body(character, measurements):
    constraints = subsystem.get_body_constraints(character)
    by_name = {str(c.name).lower().replace(" ", "_"): c for c in constraints}
    for key, value in measurements.items():
        by_name[key].is_active = True
        by_name[key].target_measurement = value
    subsystem.set_body_constraints(character, list(by_name.values()))
    subsystem.commit_body_state(character)


def auto_rig(character):
    req = unreal.MetaHumanCharacterAutoRiggingRequestParams()
    req.blocking = True
    req.report_progress = False
    req.rig_type = unreal.MetaHumanRigType.JOINTS_AND_BLENDSHAPES
    subsystem.request_auto_rigging(character, req)


def assemble(character):
    params = unreal.MetaHumanCharacterEditorBuildParameters()
    params.pipeline_type = unreal.MetaHumanDefaultPipelineType.OPTIMIZED
    params.pipeline_quality = unreal.MetaHumanQualityLevel.HIGH
    params.absolute_build_path = f"{ROOT}/Built"
    params.common_folder_path = f"{ROOT}/Built/Common"
    subsystem.build_meta_human(character=character, params=params)


def run(build=True):
    for name, body in CHARACTERS.items():
        character = get_or_create(name)
        if not subsystem.try_add_object_to_edit(character):
            raise RuntimeError(f"{name} is already open for edit")
        try:
            set_body(character, body)
            if build:
                auto_rig(character)
                assemble(character)
        finally:
            if subsystem.is_object_added_for_editing(character):
                subsystem.remove_object_to_edit(character)
        unreal.EditorAssetLibrary.save_loaded_asset(character)
        unreal.log(f"[V] {name} done")


if __name__ == "__main__":
    run()
