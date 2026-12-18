"""PIE test helper: puts the player next to the nearest resource node of a type, facing it,
and prints the player's stats and inventory. Usage (set TYPE below or via ue_run -c)."""
import math
import unreal

TYPE = globals().get("TYPE", "ROCK")

world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
assert world, "Start Play In Editor first"
pc = unreal.GameplayStatics.get_player_controller(world, 0)
pawn = pc.get_controlled_pawn()
assert pawn, "No pawn yet (pick male/female first)"

nodes = [a for a in unreal.GameplayStatics.get_all_actors_of_class(world, unreal.HarvestableResource)
         if a.get_editor_property("resource_type") == getattr(unreal.ResourceType, TYPE) and not a.is_depleted()]
here = pawn.get_actor_location()
target = min(nodes, key=lambda a: (a.get_actor_location() - here).length())
t = target.get_actor_location()
d = unreal.Vector(here.x - t.x, here.y - t.y, 0.0)
d.normalize()
stand = unreal.Vector(t.x + d.x * 220.0, t.y + d.y * 220.0, here.z)
yaw = math.degrees(math.atan2(-d.y, -d.x))
pawn.set_actor_location_and_rotation(stand, unreal.Rotator(0.0, 0.0, yaw), False, True)
pc.set_control_rotation(unreal.Rotator(0.0, -12.0, yaw))
print("Facing", TYPE, target.get_name(), "at", t)
