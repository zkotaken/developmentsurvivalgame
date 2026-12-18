"""Builds the Phase 1 grey-box test map for V: /Game/V/Maps/L_GreyboxTest.

Run inside the Unreal Editor (Tools > Execute Python Script, or through remote execution).
Safe to re-run: it rebuilds the map from scratch each time.

Layout: a 400 m x 400 m flat ground, sun + sky + fog, a player start in the middle,
forest to the north, rocks to the east, berry bushes to the west, and a pond to the south.
Uses a fixed random seed so the layout is the same on every run.
"""

import math
import random

import unreal

MAP_PATH = "/Game/V/Maps/L_GreyboxTest"
SEED = 1337

level_subsystem = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)


def spawn(actor_class, location, rotation=unreal.Rotator(0.0, 0.0, 0.0), label=None, folder=None):
    actor = actor_subsystem.spawn_actor_from_class(actor_class, unreal.Vector(*location), rotation)
    if label:
        actor.set_actor_label(label)
    if folder:
        actor.set_folder_path(folder)
    return actor


def build_environment():
    # Ground: the engine cube scaled to 400 m x 400 m x 1 m, top face at Z = 0.
    ground = spawn(unreal.StaticMeshActor, (0.0, 0.0, -50.0), label="Ground", folder="Environment")
    mesh_component = ground.static_mesh_component
    mesh_component.set_static_mesh(unreal.load_asset("/Engine/BasicShapes/Cube.Cube"))
    ground.set_actor_scale3d(unreal.Vector(400.0, 400.0, 1.0))
    grid_material = unreal.load_asset("/Engine/EngineMaterials/WorldGridMaterial.WorldGridMaterial")
    if grid_material:
        mesh_component.set_material(0, grid_material)

    sun = spawn(unreal.DirectionalLight, (0.0, 0.0, 1000.0), unreal.Rotator(0.0, -40.0, -30.0), "Sun", "Environment")
    sun_component = sun.get_component_by_class(unreal.DirectionalLightComponent)
    sun_component.set_editor_property("atmosphere_sun_light", True)
    sun_component.set_editor_property("intensity", 10.0)

    spawn(unreal.SkyAtmosphere, (0.0, 0.0, 0.0), label="SkyAtmosphere", folder="Environment")
    sky_light = spawn(unreal.SkyLight, (0.0, 0.0, 500.0), label="SkyLight", folder="Environment")
    sky_light.get_component_by_class(unreal.SkyLightComponent).set_editor_property("real_time_capture", True)
    spawn(unreal.ExponentialHeightFog, (0.0, 0.0, 0.0), label="HeightFog", folder="Environment")
    spawn(unreal.VolumetricCloud, (0.0, 0.0, 0.0), label="Clouds", folder="Environment")
    spawn(unreal.PlayerStart, (0.0, 0.0, 120.0), label="PlayerStart", folder="Gameplay")


def scatter(rng, resource_type, count, center, radius, min_spacing, placed, folder, yaw_random=True):
    """Places `count` resource nodes inside a circle, keeping them apart and away from the spawn point."""
    resource_class = unreal.HarvestableResource
    made = 0
    attempts = 0
    while made < count and attempts < count * 50:
        attempts += 1
        angle = rng.uniform(0.0, math.tau)
        distance = radius * math.sqrt(rng.random())
        x = center[0] + math.cos(angle) * distance
        y = center[1] + math.sin(angle) * distance
        if math.hypot(x, y) < 800.0:
            continue  # keep the spawn area clear
        if any(math.hypot(x - px, y - py) < min_spacing for px, py in placed):
            continue
        yaw = rng.uniform(0.0, 360.0) if yaw_random else 0.0
        node = spawn(resource_class, (x, y, 0.0), unreal.Rotator(0.0, 0.0, yaw), folder=folder)
        # set_editor_property notifies the editor, which reruns the actor's construction (its look).
        node.set_editor_property("resource_type", resource_type)
        placed.append((x, y))
        made += 1
    node_label = resource_type.name
    unreal.log(f"[V] Placed {made} {node_label} nodes")


def build_resources():
    rng = random.Random(SEED)
    placed = []
    types = unreal.ResourceType
    scatter(rng, types.TREE, 60, (0.0, 4500.0), 3500.0, 450.0, placed, "Resources/Forest")
    scatter(rng, types.ROCK, 25, (4500.0, 0.0), 2500.0, 500.0, placed, "Resources/Rocks")
    scatter(rng, types.BERRY_BUSH, 20, (-4000.0, 0.0), 2000.0, 350.0, placed, "Resources/Berries")
    # A few of each near spawn so the loop can be tested straight away.
    scatter(rng, types.TREE, 4, (0.0, 1400.0), 500.0, 400.0, placed, "Resources/Starter")
    scatter(rng, types.ROCK, 3, (1400.0, 0.0), 400.0, 400.0, placed, "Resources/Starter")
    scatter(rng, types.BERRY_BUSH, 3, (-1400.0, 0.0), 400.0, 300.0, placed, "Resources/Starter")

    # Pond to the south: a ring of water nodes so it can be reached from any side.
    for i in range(6):
        angle = i * math.tau / 6.0
        node = spawn(unreal.HarvestableResource, (math.cos(angle) * 350.0, -3000.0 + math.sin(angle) * 350.0, 0.0), folder="Resources/Water")
        node.set_editor_property("resource_type", types.WATER)


def main():
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        # Rebuild in place: open the map and clear it, rather than deleting a level that may be open.
        if not level_subsystem.load_level(MAP_PATH):
            raise RuntimeError(f"Could not open {MAP_PATH}")
        for actor in actor_subsystem.get_all_level_actors():
            actor_subsystem.destroy_actor(actor)
    elif not level_subsystem.new_level(MAP_PATH):
        raise RuntimeError(f"Could not create {MAP_PATH}")
    build_environment()
    build_resources()
    level_subsystem.save_current_level()
    unreal.log(f"[V] Grey-box test map saved to {MAP_PATH}")


main()
