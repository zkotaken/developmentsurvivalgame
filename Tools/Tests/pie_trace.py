import unreal
w = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_game_world()
pc = unreal.GameplayStatics.get_player_controller(w, 0)
pawn = pc.get_controlled_pawn()
cam = pc.player_camera_manager
loc = cam.get_camera_location(); fwd = cam.get_actor_forward_vector()
cams = pawn.get_components_by_class(unreal.CameraComponent)
print("cam mgr loc", loc, "camcomp", [c.get_world_location() for c in cams])
end = loc + fwd * 3000.0
hit = unreal.SystemLibrary.line_trace_single(w, loc, end, unreal.TraceTypeQuery.ECC_VISIBILITY, False, [pawn], unreal.DrawDebugTrace.NONE, True)
print(hit)
print("hit actor", hit.to_tuple()[9] if hasattr(hit, "to_tuple") else None)
rocks = [a for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.HarvestableResource) if a.get_name()=="HarvestableResource_110"]
for r in rocks:
    for c in r.get_components_by_class(unreal.StaticMeshComponent):
        print(c.get_name(), c.get_collision_enabled(), c.get_collision_profile_name(), c.static_mesh, c.get_world_location(), c.get_world_scale())
    print("hidden", r.is_hidden_ed(), r.get_actor_enable_collision())
