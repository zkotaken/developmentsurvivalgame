"""Spawn a MetaHuman Character preview in the editor level and capture front/side/back PNGs.
Set CAPTURE_ASSET and CAPTURE_OUT globals before exec, or edit defaults."""
import unreal, os
ASSET = globals().get("CAPTURE_ASSET", "/Game/V/Characters/_Probe._Probe")
OUT = globals().get("CAPTURE_OUT", "C:/SurvivalGame/Saved/CharacterQA")
VIEWS = globals().get("CAPTURE_VIEWS", {"front": (0, 0), "side": (90, 0), "back": (180, 0), "threeq": (35, 0)})
FOCUS = globals().get("CAPTURE_FOCUS", (0, 0, 95))   # cm, look-at point
DIST = globals().get("CAPTURE_DIST", 330.0)
FOV = globals().get("CAPTURE_FOV", 40.0)
os.makedirs(OUT, exist_ok=True)

ch = unreal.load_asset(ASSET)
unreal.get_editor_subsystem(unreal.AssetEditorSubsystem).open_editor_for_assets([ch])
mhs = unreal.get_editor_subsystem(unreal.MetaHumanCharacterEditorSubsystem)
actor = mhs.spawn_meta_human_actor(character=ch)
actor.set_actor_location(unreal.Vector(0, 0, 0), False, True)
actor.set_actor_rotation(unreal.Rotator(0, 0, 0), True)  # roll,pitch,yaw
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)

rt = unreal.RenderingLibrary.create_render_target2d(world, 1024, 1536, unreal.TextureRenderTargetFormat.RTF_RGBA8_SRGB)
cap = eas.spawn_actor_from_class(unreal.SceneCapture2D, unreal.Vector(0, 0, 0))
cc = cap.capture_component2d
cc.texture_target = rt
cc.fov_angle = FOV
cc.capture_source = unreal.SceneCaptureSource.SCS_FINAL_COLOR_LDR
cc.capture_every_frame = False
light = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 500))
light.set_actor_rotation(unreal.Rotator(0, -40, 200), True)
sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 300))
sky.light_component.set_editor_property("source_type", unreal.SkyLightSourceType.SLS_SPECIFIED_CUBEMAP)
cube = unreal.load_asset("/MetaHumanCharacter/LightingEnvironments/Dependencies/T_PortraitSkyLightCubeMap")
sky.light_component.set_cubemap(cube)
sky.light_component.set_intensity(1.5)
sky.light_component.recapture_sky()
import math
fx, fy, fz = FOCUS
files = []
for name, (yaw, pitch) in VIEWS.items():
    # camera placed in front of character (+X is character forward? MetaHumans face +Y)
    a = math.radians(yaw + 90)
    loc = unreal.Vector(fx + DIST * math.cos(a), fy + DIST * math.sin(a), fz + pitch)
    look = unreal.MathLibrary.find_look_at_rotation(loc, unreal.Vector(fx, fy, fz))
    cap.set_actor_location_and_rotation(loc, look, False, True)
    cc.capture_scene()
    unreal.RenderingLibrary.export_render_target(world, rt, OUT, f"{name}.png")
    files.append(f"{OUT}/{name}.png")
for a in (cap, light, sky):
    eas.destroy_actor(a)
print("CAPTURED", files)
