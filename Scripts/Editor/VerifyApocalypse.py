import unreal
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
manager_instances = []
for actor in actors:
    if actor and hasattr(actor, 'get_class'):
        name = actor.get_name()
        cls = actor.get_class().get_name()
        if 'zombie' in name.lower() or 'zombie' in cls.lower() or 'apocalypse' in name.lower() or 'apocalypse' in cls.lower():
            unreal.log('[ApocalypseVerify] actor=%s class=%s' % (name, cls))
        if cls == 'BP_ApocalypseWorldManager_C':
            manager_instances.append(actor)
        if 'light' in cls.lower():
            unreal.log('[ApocalypseVerify] light=%s class=%s' % (name, cls))
wm_bp = unreal.EditorAssetLibrary.load_asset('/Game/World/BP_ApocalypseWorldManager')
gm_bp = unreal.EditorAssetLibrary.load_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode')
z_bp = unreal.EditorAssetLibrary.load_asset('/Game/Enemies/BP_Zombie')
player_bp = unreal.EditorAssetLibrary.load_asset('/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter')
fireball_bp = unreal.EditorAssetLibrary.load_asset('/Game/Spells/BP_Fireball')
for label, bp, properties in [
    ('WorldManager', wm_bp, ['full_day_duration_seconds','starting_hour','night_start_hour','day_start_hour','fog_density','spawn_apocalypse_dressing','rubble_pieces']),
    ('GameMode', gm_bp, ['number_of_waves','zombies_in_first_wave','extra_zombies_per_wave','spawn_radius','wave_announcement_seconds','zombie_class','world_manager_class']),
    ('Zombie', z_bp, ['detection_radius','patrol_walk_speed','chase_walk_speed','night_speed_multiplier','max_health','health_bar_widget_class','attack_montage','death_animation','long_idle_animation']),
    ('Player', player_bp, ['fireball_class','fireball_cooldown','stun_radius','stun_duration']),
    ('Fireball', fireball_bp, ['direct_damage','explosion_damage','explosion_radius','max_flight_seconds'])]:
    cdo = unreal.get_default_object(bp.generated_class())
    values = {}
    for key in properties:
        try: values[key] = str(cdo.get_editor_property(key))
        except Exception as exc: values[key] = 'READ_ERROR: ' + str(exc)
    unreal.log('[ApocalypseVerify] %s=%s' % (label, values))
unreal.log('[ApocalypseVerify] total_level_actors=%d' % len(actors))
unreal.log('[ApocalypseVerify] manager_instances=%d sun=%s sky=%s' % (
    len(manager_instances),
    manager_instances[0].get_editor_property('sun_light').get_name() if manager_instances and manager_instances[0].get_editor_property('sun_light') else 'None',
    manager_instances[0].get_editor_property('sky_light').get_name() if manager_instances and manager_instances[0].get_editor_property('sky_light') else 'None'))
