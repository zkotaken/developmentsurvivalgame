"""Apply BODY dict {constraint name: value} to ASSET (only those constraints active), then close any open editor."""
import unreal
ASSET = globals()["ASSET"]; BODY = globals()["BODY"]
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).close_all_editors_for_asset(unreal.load_asset(ASSET))
s = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
c = unreal.load_asset(ASSET)
if not s.try_add_object_to_edit(c): raise RuntimeError("busy")
try:
    cs = list(s.get_body_constraints(c))  # list(): iterating the unreal.Array yields copies
    for k in cs:
        n = str(k.name)
        k.is_active = n in BODY
        if k.is_active: k.target_measurement = BODY[n]
    s.set_body_constraints(c, cs)
    s.commit_body_state(c)
finally:
    s.remove_object_to_edit(c)
unreal.EditorAssetLibrary.save_loaded_asset(c)
print("BODY SET", ASSET, BODY)
