import unreal

MAP_PATH = "/Game/ThirdPerson/Lvl_ThirdPerson"
GAME_MODE_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonGameMode"
ZOMBIE_PATH = "/Game/Enemies/BP_Zombie"
WORLD_BP_PATH = "/Game/World/BP_ApocalypseWorldManager"
FIREBALL_BP_PATH = "/Game/Spells/BP_Fireball"
PLAYER_BP_PATH = "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter"


def note(message):
    unreal.log("[ApocalypseSetup] " + message)


def load_asset(path):
    obj = unreal.EditorAssetLibrary.load_asset(path)
    if not obj:
        raise RuntimeError("Could not load asset: " + path)
    return obj


def load_class(path):
    obj = unreal.load_class(None, path)
    if not obj:
        raise RuntimeError("Could not load class: " + path)
    return obj


def set_prop(obj, name, value):
    try:
        obj.set_editor_property(name, value)
    except Exception as exc:
        raise RuntimeError("Failed setting %s.%s: %s" % (obj.get_name(), name, exc))


def create_blueprint(name, folder, parent_class):
    path = folder + "/" + name
    existing = unreal.EditorAssetLibrary.load_asset(path)
    if existing:
        bp = existing
    else:
        factory = unreal.BlueprintFactory()
        factory.set_editor_property("parent_class", parent_class)
        bp = unreal.AssetToolsHelpers.get_asset_tools().create_asset(name, folder, unreal.Blueprint, factory)
        if not bp:
            raise RuntimeError("Failed creating blueprint: " + path)
    if hasattr(unreal, "BlueprintEditorLibrary"):
        unreal.BlueprintEditorLibrary.compile_blueprint(bp)
    unreal.EditorAssetLibrary.save_loaded_asset(bp)
    return bp


unreal.EditorLoadingAndSavingUtils.load_map(MAP_PATH)

# World and wave controls are stored in Blueprint defaults so they remain editable in Details.
zombie_bp = load_asset(ZOMBIE_PATH)
zombie_class = zombie_bp.generated_class()
zombie_cdo = unreal.get_default_object(zombie_class)

zombie_values = {
    "detection_radius": 1100.0,
    "lose_target_radius": 1450.0,
    "attack_range": 155.0,
    "patrol_radius": 800.0,
    "patrol_walk_speed": 170.0,
    "chase_walk_speed": 330.0,
    "night_speed_multiplier": 1.35,
    "max_health": 100.0,
    "bite_damage": 15.0,
    "attack_cooldown": 1.8,
    "death_cleanup_delay": 4.0,
    "idle_animation": load_asset("/Game/Characters/Zombie/Animations/ZombieZombie_Idle"),
    "long_idle_animation": load_asset("/Game/Characters/Zombie/Animations/ZombieZombie_Roar"),
    "attack_montage": load_asset("/Game/Characters/Zombie/Animations/AM_Bite"),
    "death_animation": load_asset("/Game/Characters/Zombie/Animations/ZombieZombie_FallForward"),
    "health_bar_widget_class": load_class("/Game/Variant_Combat/UI/UI_LifeBar.UI_LifeBar_C"),
}
for key, value in zombie_values.items():
    set_prop(zombie_cdo, key, value)

mesh_component = zombie_cdo.get_editor_property("mesh")
set_prop(mesh_component, "skeletal_mesh", load_asset("/Game/Characters/Zombie/Mesh/Zombie"))
set_prop(mesh_component, "anim_class", load_class("/Game/Characters/Zombie/Animations/ABP_Zombie.ABP_Zombie_C"))
ai_controller_bp = load_asset("/Game/Enemies/AIC_Zombie")
set_prop(zombie_cdo, "ai_controller_class", ai_controller_bp.generated_class())
unreal.EditorAssetLibrary.save_loaded_asset(zombie_bp)
note("Configured BP_Zombie defaults, animation references, AI controller, and health bar.")

# The spell has its own BP defaults, while C++ only supplies projectile movement and hit resolution.
fireball_base = load_class("/Script/ControlWorkUE.MagicProjectile")
fireball_bp = create_blueprint("BP_Fireball", "/Game/Spells", fireball_base)
fireball_cdo = unreal.get_default_object(fireball_bp.generated_class())
for key, value in {
    "direct_damage": 100.0,
    "explosion_damage": 45.0,
    "explosion_radius": 300.0,
    "max_flight_seconds": 8.0,
}.items():
    set_prop(fireball_cdo, key, value)
unreal.EditorAssetLibrary.save_loaded_asset(fireball_bp)

player_bp = load_asset(PLAYER_BP_PATH)
player_cdo = unreal.get_default_object(player_bp.generated_class())
for key, value in {
    "fireball_class": fireball_bp.generated_class(),
    "fireball_cooldown": 0.75,
    "stun_radius": 450.0,
    "stun_duration": 3.0,
}.items():
    set_prop(player_cdo, key, value)
unreal.EditorAssetLibrary.save_loaded_asset(player_bp)
note("Created BP_Fireball and assigned it, along with spell tuning, to BP_ThirdPersonCharacter.")

world_base = load_class("/Script/ControlWorkUE.ZombieWorldManager")
world_bp = create_blueprint("BP_ApocalypseWorldManager", "/Game/World", world_base)
world_class = world_bp.generated_class()
world_cdo = unreal.get_default_object(world_class)
world_values = {
    "full_day_duration_seconds": 480.0,
    "starting_hour": 17.0,
    "night_start_hour": 20.0,
    "day_start_hour": 6.0,
    "night_sun_intensity": 0.05,
    "day_sun_intensity": 18.0,
    "day_sun_color": unreal.LinearColor(1.0, 0.43, 0.22, 1.0),
    "night_sun_color": unreal.LinearColor(0.18, 0.055, 0.04, 1.0),
    "day_sky_color": unreal.LinearColor(0.65, 0.33, 0.2, 1.0),
    "night_sky_color": unreal.LinearColor(0.24, 0.11, 0.09, 1.0),
    "day_sky_intensity": 0.55,
    "night_sky_intensity": 0.12,
    "fog_color": unreal.LinearColor(0.31, 0.095, 0.055, 1.0),
    "fog_density": 0.012,
    "fog_height_falloff": 0.16,
    "enable_volumetric_fog": True,
    "color_saturation": unreal.Vector4(0.78, 0.70, 0.64, 1.0),
    "color_contrast": unreal.Vector4(1.12, 1.06, 1.02, 1.0),
    "color_gain": unreal.Vector4(1.08, 0.88, 0.76, 1.0),
    "vignette_intensity": 0.38,
    "spawn_apocalypse_dressing": True,
    "rubble_pieces": 22,
}
for key, value in world_values.items():
    set_prop(world_cdo, key, value)
unreal.EditorAssetLibrary.save_loaded_asset(world_bp)

# Assign editable world/wave configuration to the existing global GameMode Blueprint.
game_mode_bp = load_asset(GAME_MODE_PATH)
game_mode_class = game_mode_bp.generated_class()
game_mode_cdo = unreal.get_default_object(game_mode_class)
for key, value in {
    "world_manager_class": world_class,
    "zombie_class": zombie_class,
    "number_of_waves": 4,
    "zombies_in_first_wave": 4,
    "extra_zombies_per_wave": 2,
    "spawn_radius": 2400.0,
    "wave_announcement_seconds": 4.0,
    "repository_url": "",
}.items():
    set_prop(game_mode_cdo, key, value)
unreal.EditorAssetLibrary.save_loaded_asset(game_mode_bp)

# Keep the world manager actor visible/selectable in the level, and remove old hand-placed zombies.
actor_subsystem = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level_actors = actor_subsystem.get_all_level_actors()
removed = 0
for actor in level_actors:
    if actor and hasattr(actor, "get_class") and actor.get_class().get_name() == "BP_Zombie_C":
        actor_subsystem.destroy_actor(actor)
        removed += 1

manager_class = world_class
manager_instances = []
for actor in actor_subsystem.get_all_level_actors():
    if actor and hasattr(actor, "get_class") and actor.get_class().get_name() == "BP_ApocalypseWorldManager_C":
        manager_instances.append(actor)
manager_instance = manager_instances[0] if manager_instances else None
for duplicate in manager_instances[1:]:
    actor_subsystem.destroy_actor(duplicate)
if manager_instance is None:
    manager_instance = actor_subsystem.spawn_actor_from_class(manager_class, unreal.Vector(0.0, 0.0, 0.0), unreal.Rotator(0.0, 0.0, 0.0))
if not manager_instance:
    raise RuntimeError("Failed to place BP_ApocalypseWorldManager into the level")
note("Kept one world manager actor; removed %d duplicate manager(s)." % max(0, len(manager_instances) - 1))

for actor in actor_subsystem.get_all_level_actors():
    if not actor or not hasattr(actor, "get_class"):
        continue
    class_name = actor.get_class().get_name()
    if class_name == "DirectionalLight":
        set_prop(manager_instance, "sun_light", actor)
    elif class_name == "SkyLight":
        set_prop(manager_instance, "sky_light", actor)

unreal.EditorLoadingAndSavingUtils.save_current_level()
note("Setup complete: wave controls are in BP_ThirdPersonGameMode defaults; atmosphere and time are in BP_ApocalypseWorldManager; removed %d hand-placed zombies." % removed)
