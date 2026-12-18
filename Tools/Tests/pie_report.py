"""PIE test helper: prints the player's stats, inventory and nearby state."""
import unreal
world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pc = unreal.GameplayStatics.get_player_controller(world, 0)
pawn = pc.get_controlled_pawn()
print("pawn:", pawn.get_name() if pawn else None)
if pawn:
    s = pawn.get_component_by_class(unreal.SurvivalStatsComponent)
    inv = pawn.get_component_by_class(unreal.InventoryComponent)
    print("health %.1f stamina %.1f hunger %.1f thirst %.1f dead %s" % (s.health, s.stamina, s.hunger, s.thirst, s.is_dead()))
    print("inventory:", [(st.item_id, st.count) for st in inv.get_stacks()])
    print("loc:", pawn.get_actor_location())
ps = pc.player_state
print("body:", ps.get_editor_property("body"), "chosen:", ps.get_editor_property("has_chosen_body"))
print("build pieces:", len(unreal.GameplayStatics.get_all_actors_of_class(world, unreal.BuildPiece)))
