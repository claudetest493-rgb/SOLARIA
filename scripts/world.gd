extends Node3D

const WORLD_SIZE := 96.0
const MOVE_SPEED := 6.8
const LOOK_SENSITIVITY := 0.0045
const REQUIRED_CRYSTALS := 6
const REQUIRED_WISPS := 3

var player: CharacterBody3D
var camera_pivot: Node3D
var camera: Camera3D
var hud: CanvasLayer
var stats_label: Label
var objective_label: Label
var message_label: Label
var move_vector := Vector2.ZERO
var look_touch := -1
var move_touch := -1
var move_origin := Vector2.ZERO
var last_touch := Vector2.ZERO
var yaw := 0.0
var pitch := -0.18
var crystals := 0
var wisps_freed := 0
var pulse_cooldown := 0.0
var crystal_nodes: Array[Node3D] = []
var wisp_nodes: Array[Node3D] = []
var sway_trees: Array[Node3D] = []
var flower_nodes: Array[Node3D] = []
var collected_positions: Array = []
var freed_positions: Array = []
var mobile_controls := false
var sprint_held := false
var jump_requested := false
var gate_portal: MeshInstance3D
var gate_area: Area3D
var victory_label: Label
var message_time := 0.0
var elapsed := 0.0
var player_visual: Node3D
var left_leg: MeshInstance3D
var right_leg: MeshInstance3D
var left_arm: MeshInstance3D
var right_arm: MeshInstance3D
var guide_npc: Node3D
var guide_dialogue_step := 0
var interaction_hint: Label

func _ready() -> void:
	mobile_controls = OS.has_feature("android") or OS.has_feature("ios")
	_load_progress()
	_build_environment()
	_build_world()
	_build_player()
	_build_hud()
	_update_hud()
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED if not mobile_controls else Input.MOUSE_MODE_VISIBLE

func _exit_tree() -> void:
	_save_progress()

func _load_progress() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://solaria_save.cfg") == OK:
		crystals = int(cfg.get_value("progress", "crystals", 0))
		wisps_freed = int(cfg.get_value("progress", "wisps_freed", 0))
		collected_positions = cfg.get_value("progress", "collected_positions", [])
		freed_positions = cfg.get_value("progress", "freed_positions", [])

func _save_progress() -> void:
	var cfg := ConfigFile.new()
	cfg.set_value("progress", "crystals", crystals)
	cfg.set_value("progress", "wisps_freed", wisps_freed)
	cfg.set_value("progress", "collected_positions", collected_positions)
	cfg.set_value("progress", "freed_positions", freed_positions)
	cfg.save("user://solaria_save.cfg")

func _build_environment() -> void:
	var world_env := WorldEnvironment.new()
	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	env.sky = Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.10, 0.29, 0.52)
	sky_mat.sky_horizon_color = Color(0.73, 0.84, 0.91)
	sky_mat.ground_bottom_color = Color(0.12, 0.18, 0.12)
	sky_mat.ground_horizon_color = Color(0.48, 0.60, 0.43)
	env.sky.sky_material = sky_mat
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.70, 0.79, 0.92)
	env.ambient_light_energy = 0.72
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.glow_enabled = true
	env.glow_intensity = 0.55
	env.fog_enabled = true
	env.fog_light_color = Color(0.62, 0.73, 0.78)
	env.fog_density = 0.004
	world_env.environment = env
	add_child(world_env)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-48, -32, 0)
	sun.light_energy = 1.25
	sun.shadow_enabled = true
	sun.directional_shadow_max_distance = 70.0
	add_child(sun)

func _mat(color: Color, roughness := 0.9, metallic := 0.0) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = roughness
	m.metallic = metallic
	return m

func _mesh_node(mesh: Mesh, material: Material, parent: Node, pos: Vector3) -> MeshInstance3D:
	var n := MeshInstance3D.new()
	n.mesh = mesh
	n.material_override = material
	n.position = pos
	parent.add_child(n)
	return n

func _build_world() -> void:
	var ground := PlaneMesh.new()
	ground.size = Vector2(WORLD_SIZE, WORLD_SIZE)
	ground.subdivide_width = 32
	ground.subdivide_depth = 32
	_mesh_node(ground, _mat(Color(0.31, 0.57, 0.29)), self, Vector3.ZERO)

	var floor_body := StaticBody3D.new()
	floor_body.name = "GroundCollision"
	var floor_shape := CollisionShape3D.new()
	var floor_box := BoxShape3D.new()
	floor_box.size = Vector3(WORLD_SIZE, 1.0, WORLD_SIZE)
	floor_shape.shape = floor_box
	floor_shape.position.y = -0.52
	floor_body.add_child(floor_shape)
	add_child(floor_body)

	_add_world_border()

	var water := CylinderMesh.new()
	water.top_radius = 9.2
	water.bottom_radius = 9.2
	water.height = 0.12
	var lake_mat := _mat(Color(0.10, 0.48, 0.68), 0.2, 0.15)
	lake_mat.emission_enabled = true
	lake_mat.emission = Color(0.015, 0.10, 0.16)
	lake_mat.emission_energy_multiplier = 0.35
	var lake := _mesh_node(water, lake_mat, self, Vector3(14, 0.10, -12))
	lake.name = "MoonwaterLake"

	var rng := RandomNumberGenerator.new()
	rng.seed = 4127
	for i in range(115):
		var x := rng.randf_range(-44, 44)
		var z := rng.randf_range(-44, 44)
		if Vector2(x - 14, z + 12).length() < 12.0 or Vector2(x, z).length() < 5.5:
			continue
		_make_tree(Vector3(x, 0, z), rng.randf_range(0.82, 1.42), rng)

	for i in range(34):
		var x := rng.randf_range(-39, 39)
		var z := rng.randf_range(-39, 39)
		if Vector2(x - 14, z + 12).length() > 12.0:
			_make_rock(Vector3(x, 0.1, z), rng.randf_range(0.35, 0.9), rng)

	for i in range(115):
		var x := rng.randf_range(-43, 43)
		var z := rng.randf_range(-43, 43)
		if Vector2(x - 14, z + 12).length() > 10.0:
			_make_flower(Vector3(x, 0.0, z), rng)

	for i in range(12):
		var angle := TAU * float(i) / 12.0
		var p := Vector3(cos(angle) * 17.0, 1.1, sin(angle) * 17.0)
		_make_crystal(p, i)

	for i in range(6):
		var p := Vector3(rng.randf_range(-27, 27), 1.5, rng.randf_range(-27, 27))
		if Vector2(p.x - 14, p.z + 12).length() < 12.0:
			p += Vector3(12, 0, 12)
		_make_wisp(p, i)

	_make_path_to_gate()
	_make_gate(Vector3(0, 0, -32))
	_make_guide(Vector3(-5.5, 0, 5.0))
	_make_camp_lanterns()

func _add_world_border() -> void:
	for i in range(4):
		var wall := StaticBody3D.new()
		var shape := CollisionShape3D.new()
		var box := BoxShape3D.new()
		if i < 2:
			box.size = Vector3(WORLD_SIZE, 8, 1)
			shape.position = Vector3(0, 4, -WORLD_SIZE * 0.5 if i == 0 else WORLD_SIZE * 0.5)
		else:
			box.size = Vector3(1, 8, WORLD_SIZE)
			shape.position = Vector3(-WORLD_SIZE * 0.5 if i == 2 else WORLD_SIZE * 0.5, 4, 0)
		shape.shape = box
		wall.add_child(shape)
		add_child(wall)

func _make_tree(pos: Vector3, scale_factor: float, rng: RandomNumberGenerator) -> void:
	var tree := Node3D.new()
	tree.position = pos
	tree.scale = Vector3.ONE * scale_factor
	add_child(tree)
	var trunk := CylinderMesh.new()
	trunk.top_radius = 0.25
	trunk.bottom_radius = 0.40
	trunk.height = 3.1
	_mesh_node(trunk, _mat(Color(0.30, 0.16, 0.095)), tree, Vector3(0, 1.55, 0))
	var greens := [Color(0.14, 0.39, 0.19), Color(0.19, 0.48, 0.21), Color(0.27, 0.57, 0.25)]
	for j in range(3):
		var crown := SphereMesh.new()
		crown.radius = 1.52 - j * 0.14
		crown.height = crown.radius * 1.85
		var leaf := _mesh_node(crown, _mat(greens[j]), tree, Vector3(0, 3.0 + j * 0.78, 0))
		leaf.scale = Vector3(1.0, 0.84, 1.0)
	tree.set_meta("sway_seed", rng.randf_range(0.0, TAU))
	tree.set_meta("sway_amount", rng.randf_range(0.018, 0.045))
	sway_trees.append(tree)

func _make_rock(pos: Vector3, size: float, rng: RandomNumberGenerator) -> void:
	var mesh := SphereMesh.new()
	mesh.radius = size
	mesh.height = size * 1.25
	var rock := _mesh_node(mesh, _mat(Color(0.40, 0.42, 0.39)), self, pos)
	rock.scale = Vector3(rng.randf_range(1.0, 1.5), 0.7, 0.9)
	rock.rotation.y = rng.randf_range(0.0, TAU)

func _make_flower(pos: Vector3, rng: RandomNumberGenerator) -> void:
	var flower := Node3D.new()
	flower.position = pos
	add_child(flower)
	var stem := CylinderMesh.new()
	stem.top_radius = 0.025
	stem.bottom_radius = 0.035
	stem.height = 0.42
	_mesh_node(stem, _mat(Color(0.16, 0.38, 0.13)), flower, Vector3(0, 0.21, 0))
	var colors := [Color(1.0, 0.78, 0.25), Color(0.95, 0.48, 0.62), Color(0.86, 0.84, 1.0), Color(1.0, 0.91, 0.66)]
	var petal := SphereMesh.new()
	petal.radius = 0.15
	petal.height = 0.12
	var bloom := _mesh_node(petal, _mat(colors[rng.randi_range(0, colors.size() - 1)]), flower, Vector3(0, 0.45, 0))
	bloom.scale = Vector3(1.2, 0.7, 1.2)
	flower_nodes.append(flower)

func _make_path_to_gate() -> void:
	var path_mat := _mat(Color(0.56, 0.48, 0.34))
	for i in range(17):
		var z := 2.0 - float(i) * 2.0
		var pebble := SphereMesh.new()
		pebble.radius = 0.8
		pebble.height = 0.16
		var stone := _mesh_node(pebble, path_mat, self, Vector3(0, 0.07, z - 1.0))
		stone.scale = Vector3(1.6, 0.35, 1.0)

func _make_crystal(pos: Vector3, index: int) -> void:
	if _position_saved(pos, collected_positions):
		return
	var mesh := PrismMesh.new()
	mesh.size = Vector3(0.78, 1.65, 0.78)
	var mat := _mat(Color(0.18, 0.88, 1.0), 0.18, 0.15)
	mat.emission_enabled = true
	mat.emission = Color(0.05, 0.52, 0.95)
	mat.emission_energy_multiplier = 1.8
	var node := _mesh_node(mesh, mat, self, pos)
	node.name = "SkyCrystal_%02d" % index
	node.set_meta("base_y", pos.y)
	var area := Area3D.new()
	var shape := CollisionShape3D.new()
	var sphere := SphereShape3D.new()
	sphere.radius = 1.25
	shape.shape = sphere
	area.add_child(shape)
	node.add_child(area)
	area.body_entered.connect(_on_crystal_body_entered.bind(node, pos))
	crystal_nodes.append(node)

func _position_saved(pos: Vector3, positions: Array) -> bool:
	for saved in positions:
		if saved.distance_to(pos) < 0.15:
			return true
	return false

func _on_crystal_body_entered(body: Node3D, crystal: Node3D, crystal_pos: Vector3) -> void:
	if body == player and is_instance_valid(crystal):
		crystals += 1
		collected_positions.append(crystal_pos)
		crystal.queue_free()
		crystal_nodes.erase(crystal)
		_save_progress()
		_show_message("جمعت بلورة سماوية! ✦")
		_update_hud()

func _make_wisp(pos: Vector3, index: int) -> void:
	if _position_saved(pos, freed_positions):
		return
	var wisp := Node3D.new()
	wisp.position = pos
	add_child(wisp)
	var orb := SphereMesh.new()
	orb.radius = 0.43
	orb.height = 0.86
	var mat := _mat(Color(0.82, 0.96, 1.0), 0.16)
	mat.emission_enabled = true
	mat.emission = Color(0.22, 0.72, 1.0)
	mat.emission_energy_multiplier = 2.2
	_mesh_node(orb, mat, wisp, Vector3.ZERO)
	var halo := TorusMesh.new()
	halo.inner_radius = 0.56
	halo.outer_radius = 0.62
	var halo_mat := _mat(Color(0.52, 0.88, 1.0), 0.2)
	halo_mat.emission_enabled = true
	halo_mat.emission = Color(0.18, 0.58, 1.0)
	halo_mat.emission_energy_multiplier = 1.6
	var halo_node := _mesh_node(halo, halo_mat, wisp, Vector3.ZERO)
	halo_node.rotation.x = PI * 0.5
	var glow := OmniLight3D.new()
	glow.light_color = Color(0.25, 0.72, 1.0)
	glow.light_energy = 0.7
	glow.omni_range = 3.5
	wisp.add_child(glow)
	wisp.set_meta("phase", float(index) * 1.7)
	wisp.set_meta("home", pos)
	wisp_nodes.append(wisp)

func _make_gate(pos: Vector3) -> void:
	var gate := Node3D.new()
	gate.position = pos
	add_child(gate)
	var stone := _mat(Color(0.40, 0.37, 0.49))
	var pillar := BoxMesh.new()
	pillar.size = Vector3(1.2, 6.2, 1.2)
	_mesh_node(pillar, stone, gate, Vector3(-3.2, 3.1, 0))
	_mesh_node(pillar, stone, gate, Vector3(3.2, 3.1, 0))
	var top := BoxMesh.new()
	top.size = Vector3(7.5, 1.2, 1.2)
	_mesh_node(top, stone, gate, Vector3(0, 6.2, 0))
	var ring := TorusMesh.new()
	ring.inner_radius = 1.8
	ring.outer_radius = 2.05
	var glowmat := _mat(Color(0.20, 0.82, 1.0), 0.2)
	glowmat.emission_enabled = true
	glowmat.emission = Color(0.08, 0.56, 1.0)
	glowmat.emission_energy_multiplier = 0.35
	gate_portal = _mesh_node(ring, glowmat, gate, Vector3(0, 3.25, -0.25))
	gate_portal.rotation.x = PI / 2.0
	gate_area = Area3D.new()
	var gate_shape := CollisionShape3D.new()
	var gate_box := BoxShape3D.new()
	gate_box.size = Vector3(5.0, 4.5, 3.0)
	gate_shape.shape = gate_box
	gate_shape.position = Vector3(0, 2.5, 0)
	gate_area.add_child(gate_shape)
	gate.add_child(gate_area)
	gate_area.body_entered.connect(_on_gate_entered)

func _on_gate_entered(body: Node3D) -> void:
	if body == player:
		if crystals >= REQUIRED_CRYSTALS and wisps_freed >= REQUIRED_WISPS:
			victory_label.visible = true
			_show_message("البوابة استجابت لنورك! اكتمل الفصل الأول.")
		else:
			_show_message("البوابة مغلقة. اجمع 6 بلورات وحرّر 3 أرواح.")

func _build_player() -> void:
	player = CharacterBody3D.new()
	player.name = "Player"
	player.position = Vector3(0, 1.0, 7)
	add_child(player)

	var collider := CollisionShape3D.new()
	var capsule_shape := CapsuleShape3D.new()
	capsule_shape.radius = 0.42
	capsule_shape.height = 1.85
	collider.shape = capsule_shape
	player.add_child(collider)

	player_visual = Node3D.new()
	player.add_child(player_visual)
	var body := CapsuleMesh.new()
	body.radius = 0.37
	body.height = 1.25
	_mesh_node(body, _mat(Color(0.93, 0.49, 0.22)), player_visual, Vector3(0, 0.05, 0))
	var head := SphereMesh.new()
	head.radius = 0.34
	head.height = 0.68
	_mesh_node(head, _mat(Color(0.96, 0.70, 0.48)), player_visual, Vector3(0, 0.86, 0))
	var hair := SphereMesh.new()
	hair.radius = 0.35
	hair.height = 0.38
	_mesh_node(hair, _mat(Color(0.20, 0.12, 0.08)), player_visual, Vector3(0, 1.08, -0.02))
	var backpack := BoxMesh.new()
	backpack.size = Vector3(0.48, 0.56, 0.25)
	_mesh_node(backpack, _mat(Color(0.18, 0.34, 0.52)), player_visual, Vector3(0, 0.12, 0.38))

	var limb := CapsuleMesh.new()
	limb.radius = 0.13
	limb.height = 0.72
	left_leg = _mesh_node(limb, _mat(Color(0.18, 0.24, 0.34)), player_visual, Vector3(-0.18, -0.61, 0))
	right_leg = _mesh_node(limb, _mat(Color(0.18, 0.24, 0.34)), player_visual, Vector3(0.18, -0.61, 0))
	var arm_mesh := CapsuleMesh.new()
	arm_mesh.radius = 0.12
	arm_mesh.height = 0.66
	left_arm = _mesh_node(arm_mesh, _mat(Color(0.90, 0.58, 0.38)), player_visual, Vector3(-0.47, 0.12, 0))
	right_arm = _mesh_node(arm_mesh, _mat(Color(0.90, 0.58, 0.38)), player_visual, Vector3(0.47, 0.12, 0))

	camera_pivot = Node3D.new()
	camera_pivot.position = Vector3(0, 0.7, 0)
	player.add_child(camera_pivot)
	camera = Camera3D.new()
	camera.position = Vector3(0, 3.0, 7.0)
	camera.current = true
	camera_pivot.add_child(camera)
	camera.look_at(player.global_position + Vector3(0, 0.8, 0), Vector3.UP)

func _build_hud() -> void:
	hud = CanvasLayer.new()
	add_child(hud)

	var panel := PanelContainer.new()
	panel.position = Vector2(20, 18)
	panel.custom_minimum_size = Vector2(300, 72)
	var style := StyleBoxFlat.new()
	style.bg_color = Color(0.035, 0.10, 0.15, 0.82)
	style.border_color = Color(0.35, 0.76, 0.88, 0.75)
	style.set_border_width_all(2)
	style.set_corner_radius_all(14)
	style.content_margin_left = 16
	style.content_margin_right = 16
	style.content_margin_top = 8
	style.content_margin_bottom = 8
	panel.add_theme_stylebox_override("panel", style)
	var stack := VBoxContainer.new()
	stats_label = Label.new()
	stats_label.add_theme_font_size_override("font_size", 20)
	stats_label.add_theme_color_override("font_color", Color(0.91, 0.97, 1.0))
	stack.add_child(stats_label)
	objective_label = Label.new()
	objective_label.add_theme_font_size_override("font_size", 15)
	objective_label.add_theme_color_override("font_color", Color(0.75, 0.89, 0.94))
	stack.add_child(objective_label)
	panel.add_child(stack)
	hud.add_child(panel)

	message_label = Label.new()
	message_label.anchor_left = 0.2
	message_label.anchor_right = 0.8
	message_label.anchor_top = 0.78
	message_label.anchor_bottom = 0.88
	message_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	message_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	message_label.add_theme_font_size_override("font_size", 22)
	message_label.add_theme_color_override("font_color", Color(1.0, 0.94, 0.68))
	hud.add_child(message_label)

	victory_label = Label.new()
	victory_label.text = "✦ الفصل الأول مكتمل ✦\nأيقظت بوابة سولاريا القديمة!"
	victory_label.anchor_left = 0.2
	victory_label.anchor_right = 0.8
	victory_label.anchor_top = 0.34
	victory_label.anchor_bottom = 0.58
	victory_label.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	victory_label.vertical_alignment = VERTICAL_ALIGNMENT_CENTER
	victory_label.add_theme_font_size_override("font_size", 30)
	victory_label.add_theme_color_override("font_color", Color(0.55, 0.95, 1.0))
	victory_label.visible = false
	hud.add_child(victory_label)

	interaction_hint = Label.new()
	interaction_hint.anchor_left = 0.25
	interaction_hint.anchor_right = 0.75
	interaction_hint.anchor_top = 0.13
	interaction_hint.anchor_bottom = 0.19
	interaction_hint.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	interaction_hint.add_theme_font_size_override("font_size", 18)
	interaction_hint.add_theme_color_override("font_color", Color(1.0, 0.91, 0.58))
	hud.add_child(interaction_hint)

	if mobile_controls:
		_add_mobile_controls()

func _add_mobile_controls() -> void:
	var pulse := Button.new()
	pulse.text = "✧ نبضة"
	pulse.position = Vector2(get_viewport().get_visible_rect().size.x - 150, get_viewport().get_visible_rect().size.y - 104)
	pulse.size = Vector2(125, 66)
	pulse.add_theme_font_size_override("font_size", 19)
	pulse.pressed.connect(_magic_pulse)
	hud.add_child(pulse)

	var jump := Button.new()
	jump.text = "قفز"
	jump.position = Vector2(get_viewport().get_visible_rect().size.x - 270, get_viewport().get_visible_rect().size.y - 104)
	jump.size = Vector2(105, 66)
	jump.add_theme_font_size_override("font_size", 19)
	jump.pressed.connect(func(): jump_requested = true)
	hud.add_child(jump)

	var interact := Button.new()
	interact.text = "تحدث"
	interact.position = Vector2(get_viewport().get_visible_rect().size.x - 270, get_viewport().get_visible_rect().size.y - 184)
	interact.size = Vector2(105, 54)
	interact.add_theme_font_size_override("font_size", 18)
	interact.pressed.connect(_interact_with_guide)
	hud.add_child(interact)

	var sprint := Button.new()
	sprint.text = "جري"
	sprint.position = Vector2(get_viewport().get_visible_rect().size.x - 145, get_viewport().get_visible_rect().size.y - 184)
	sprint.size = Vector2(105, 54)
	sprint.button_down.connect(func(): sprint_held = true)
	sprint.button_up.connect(func(): sprint_held = false)
	hud.add_child(sprint)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseButton and event.pressed and not mobile_controls:
		Input.mouse_mode = Input.MOUSE_MODE_CAPTURED
	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		yaw -= event.relative.x * LOOK_SENSITIVITY
		pitch = clampf(pitch - event.relative.y * LOOK_SENSITIVITY, -0.65, 0.18)
	if event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	if event is InputEventKey and event.pressed and event.keycode == KEY_E:
		_magic_pulse()
	if event is InputEventKey and event.pressed and event.keycode == KEY_F:
		_interact_with_guide()

	if event is InputEventScreenTouch:
		var screen_width := get_viewport().get_visible_rect().size.x
		if event.pressed:
			if event.position.x < screen_width * 0.43 and move_touch == -1:
				move_touch = event.index
				move_origin = event.position
				move_vector = Vector2.ZERO
			elif event.position.x >= screen_width * 0.43 and look_touch == -1:
				look_touch = event.index
				last_touch = event.position
		else:
			if event.index == move_touch:
				move_touch = -1
				move_vector = Vector2.ZERO
			if event.index == look_touch:
				look_touch = -1

	if event is InputEventScreenDrag and event.index == move_touch:
		var drag: Vector2 = (event.position - move_origin) / 78.0
		move_vector = Vector2(drag.x, -drag.y).limit_length(1.0)
	if event is InputEventScreenDrag and event.index == look_touch:
		var drag_look: Vector2 = event.position - last_touch
		yaw -= drag_look.x * LOOK_SENSITIVITY
		pitch = clampf(pitch - drag_look.y * LOOK_SENSITIVITY, -0.65, 0.18)
		last_touch = event.position

func _physics_process(delta: float) -> void:
	elapsed += delta
	pulse_cooldown = maxf(0.0, pulse_cooldown - delta)
	message_time = maxf(0.0, message_time - delta)
	if message_time <= 0.0 and message_label:
		message_label.text = ""

	var input_dir := Vector2(
		float(Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT)) - float(Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT)),
		float(Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN)) - float(Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP))
	)
	input_dir += move_vector
	input_dir = input_dir.limit_length(1.0)

	var forward := Vector3(-sin(yaw), 0, -cos(yaw))
	var right := Vector3(forward.z, 0, -forward.x)
	var direction := (right * input_dir.x + forward * input_dir.y).normalized()
	var sprinting := sprint_held or Input.is_key_pressed(KEY_SHIFT)
	var speed := MOVE_SPEED * (1.5 if sprinting else 1.0)
	player.velocity.x = direction.x * speed
	player.velocity.z = direction.z * speed
	if not player.is_on_floor():
		player.velocity.y -= 22.0 * delta
	else:
		player.velocity.y = 0.0
	if player.is_on_floor() and (jump_requested or Input.is_key_pressed(KEY_SPACE)):
		player.velocity.y = 8.2
	jump_requested = false
	player.move_and_slide()

	if direction.length() > 0.08:
		player_visual.rotation.y = lerp_angle(player_visual.rotation.y, atan2(direction.x, direction.z), delta * 10.0)
	var stride := sin(elapsed * (12.0 if sprinting else 8.0)) * minf(direction.length(), 1.0) * 0.42
	left_leg.rotation.x = stride
	right_leg.rotation.x = -stride
	left_arm.rotation.x = -stride * 0.8
	right_arm.rotation.x = stride * 0.8
	player_visual.position.y = absf(sin(elapsed * 8.0)) * 0.035 * minf(direction.length(), 1.0)

	camera_pivot.rotation = Vector3(pitch, yaw, 0)
	camera.look_at(player.global_position + Vector3(0, 0.9, 0), Vector3.UP)

	for wisp in wisp_nodes:
		if is_instance_valid(wisp):
			var phase: float = wisp.get_meta("phase")
			var home: Vector3 = wisp.get_meta("home")
			wisp.position = home + Vector3(sin(elapsed * 0.7 + phase) * 0.8, sin(elapsed * 1.8 + phase) * 0.38, cos(elapsed * 0.65 + phase) * 0.8)
			wisp.rotation.y += delta * 0.55
	for crystal in crystal_nodes:
		if is_instance_valid(crystal):
			crystal.rotation.y += delta * 1.0
			var base_y: float = crystal.get_meta("base_y")
			crystal.position.y = base_y + sin(elapsed * 1.7 + crystal.position.x) * 0.15
	for tree in sway_trees:
		if is_instance_valid(tree):
			var seed: float = tree.get_meta("sway_seed")
			var amount: float = tree.get_meta("sway_amount")
			tree.rotation.z = sin(elapsed * 0.8 + seed) * amount
	for flower in flower_nodes:
		if is_instance_valid(flower):
			flower.rotation.z = sin(elapsed * 1.5 + flower.position.x) * 0.045

	if is_instance_valid(gate_portal):
		var unlocked := crystals >= REQUIRED_CRYSTALS and wisps_freed >= REQUIRED_WISPS
		var portal_mat := gate_portal.material_override as StandardMaterial3D
		portal_mat.emission_energy_multiplier = 2.2 if unlocked else 0.35
		gate_portal.rotation.y += delta * 0.25
	_update_hud()
	_update_interaction_hint()


func _make_guide(pos: Vector3) -> void:
	guide_npc = Node3D.new()
	guide_npc.name = "LumaTheGuide"
	guide_npc.position = pos
	add_child(guide_npc)
	var robe := CapsuleMesh.new()
	robe.radius = 0.48
	robe.height = 1.35
	_mesh_node(robe, _mat(Color(0.24, 0.34, 0.62)), guide_npc, Vector3(0, 0.72, 0))
	var face := SphereMesh.new()
	face.radius = 0.34
	face.height = 0.66
	_mesh_node(face, _mat(Color(0.94, 0.70, 0.51)), guide_npc, Vector3(0, 1.62, 0))
	var hood := SphereMesh.new()
	hood.radius = 0.39
	hood.height = 0.42
	_mesh_node(hood, _mat(Color(0.16, 0.22, 0.42)), guide_npc, Vector3(0, 1.86, 0))
	var staff := CylinderMesh.new()
	staff.top_radius = 0.045
	staff.bottom_radius = 0.07
	staff.height = 1.65
	_mesh_node(staff, _mat(Color(0.38, 0.22, 0.12)), guide_npc, Vector3(0.62, 0.8, 0))
	var star := SphereMesh.new()
	star.radius = 0.17
	star.height = 0.34
	var star_mat := _mat(Color(0.42, 0.91, 1.0), 0.15)
	star_mat.emission_enabled = true
	star_mat.emission = Color(0.16, 0.68, 1.0)
	star_mat.emission_energy_multiplier = 2.4
	_mesh_node(star, star_mat, guide_npc, Vector3(0.62, 1.72, 0))
	var aura := OmniLight3D.new()
	aura.light_color = Color(0.28, 0.66, 1.0)
	aura.light_energy = 0.55
	aura.omni_range = 4.5
	guide_npc.add_child(aura)

func _make_camp_lanterns() -> void:
	var lantern_mat := _mat(Color(1.0, 0.68, 0.24), 0.2)
	lantern_mat.emission_enabled = true
	lantern_mat.emission = Color(1.0, 0.36, 0.08)
	lantern_mat.emission_energy_multiplier = 1.3
	for p in [Vector3(-3.0, 1.7, 10.0), Vector3(3.0, 1.7, 10.0)]:
		var orb := SphereMesh.new()
		orb.radius = 0.22
		orb.height = 0.44
		_mesh_node(orb, lantern_mat, self, p)
		var light := OmniLight3D.new()
		light.position = p
		light.light_color = Color(1.0, 0.58, 0.22)
		light.light_energy = 0.7
		light.omni_range = 5.0
		add_child(light)

func _interact_with_guide() -> void:
	if not is_instance_valid(guide_npc):
		return
	if player.global_position.distance_to(guide_npc.global_position) > 4.2:
		_show_message("اقترب من لُمى لتتحدث معها.")
		return
	var lines := [
		"أهلًا بك في سولاريا! أنا لُمى، حارسة مرج النور.",
		"اجمع البلورات السماوية، واستخدم نبضتك لتحرير الأرواح العالقة.",
		"البوابة القديمة شمال المرج. ستفتح حين تجمع 6 بلورات وتحرر 3 أرواح. بالتوفيق!"
	]
	_show_message(lines[guide_dialogue_step])
	guide_dialogue_step = (guide_dialogue_step + 1) % lines.size()

func _update_interaction_hint() -> void:
	if not interaction_hint or not is_instance_valid(guide_npc):
		return
	var near_guide := player.global_position.distance_to(guide_npc.global_position) <= 4.2
	interaction_hint.text = "اضغط F للتحدث مع لُمى" if near_guide and not mobile_controls else ("اقترب من لُمى للتحدث" if not near_guide else "اضغط «تحدث» للتفاعل")

func _magic_pulse() -> void:
	if pulse_cooldown > 0.0:
		return
	pulse_cooldown = 1.0
	var freed_now := 0
	for wisp in wisp_nodes.duplicate():
		if is_instance_valid(wisp) and wisp.global_position.distance_to(player.global_position) < 7.0:
			freed_positions.append(wisp.get_meta("home"))
			wisp.queue_free()
			wisp_nodes.erase(wisp)
			wisps_freed += 1
			freed_now += 1
	if freed_now > 0:
		_show_message("حرّرت روحًا مضيئة! ✧")
		_save_progress()
	else:
		_show_message("اقترب من روح مضيئة ثم أطلق النبضة.")
	_update_hud()

func _show_message(text: String) -> void:
	message_label.text = text
	message_time = 2.8

func _update_hud() -> void:
	if not stats_label:
		return
	stats_label.text = "SOLARIA   ✦   البلورات %d/%d   |   الأرواح %d/6" % [crystals, REQUIRED_CRYSTALS, wisps_freed]
	if crystals >= REQUIRED_CRYSTALS and wisps_freed >= REQUIRED_WISPS:
		objective_label.text = "الهدف: البوابة القديمة مفتوحة — اذهب إليها!"
	else:
		objective_label.text = "المهمة: 6 بلورات + تحرير 3 أرواح مضيئة"
