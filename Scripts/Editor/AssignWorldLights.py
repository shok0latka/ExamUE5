import unreal
subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors = subsystem.get_all_level_actors()
managers = [a for a in actors if a and hasattr(a, 'get_class') and a.get_class().get_name() == 'BP_ApocalypseWorldManager_C']
lights = [a for a in actors if a and hasattr(a, 'get_class') and a.get_class().get_name() in ('DirectionalLight', 'SkyLight')]
if len(managers) != 1:
    raise RuntimeError('Expected exactly one placed BP_ApocalypseWorldManager; found %d' % len(managers))
manager = managers[0]
for light in lights:
    if light.get_class().get_name() == 'DirectionalLight': manager.set_editor_property('sun_light', light)
    if light.get_class().get_name() == 'SkyLight': manager.set_editor_property('sky_light', light)
    unreal.log('[ApocalypseLights] assigned=%s class=%s' % (light.get_name(), light.get_class().get_name()))
unreal.EditorLoadingAndSavingUtils.save_current_level()
unreal.log('[ApocalypseLights] manager sun=%s sky=%s' % (
    manager.get_editor_property('sun_light').get_name() if manager.get_editor_property('sun_light') else 'None',
    manager.get_editor_property('sky_light').get_name() if manager.get_editor_property('sky_light') else 'None'))
