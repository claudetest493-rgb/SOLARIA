extends Node3D

const WORLD_SIZE := 90.0
const MOVE_SPEED := 7.0
const LOOK_SENSITIVITY := 0.006

var player: CharacterBody3D
var camera_pivot: Node3D
var camera: Camera3D
var hud: CanvasLayer
var move_vector := Vector2.ZERO
var look_touch := -1
var move_touch := -1
var move_origin := Vector2.ZERO
var last_touch := Vector2.ZERO
var yaw := 0.0
var pitch := -0.22
var crystals := 0
var pulse_cooldown := 0.0
var crystal_nodes: Array[Node3D] = []
var wisps: Array[Node3D] = []
var mobile_controls := false

func _ready() -> void:
	mobile_controls = OS.has_feature("android") or OS.has_feature("ios")
	_build_environment()
	_build_world()
	_build_player()
	_build_hud()
	Input.mouse_mode = Input.MOUSE_MODE_CAPTURED if not mobile_controls else Input.MOUSE_MODE_VISIBLE

func _build_environment() -> void:
	var world_env := WorldEnvironment.new()
	var env := Environment.new()
	env.background_mode = Environment.BG_SKY
	env.sky = Sky.new()
	var sky_mat := ProceduralSkyMaterial.new()
	sky_mat.sky_top_color = Color(0.12, 0.35, 0.62)
	sky_mat.sky_horizon_color = Color(0.76, 0.84, 0.91)
	sky_mat.ground_bottom_color = Color(0.12, 0.18, 0.13)
	sky_mat.ground_horizon_color = Color(0.55, 0.62, 0.49)
	env.sky.sky_material = sky_mat
	env.ambient_light_source = Environment.AMBIENT_SOURCE_COLOR
	env.ambient_light_color = Color(0.66, 0.76, 0.91)
	env.ambient_light_energy = 0.7
	env.tonemap_mode = Environment.TONE_MAPPER_FILMIC
	env.glow_enabled = true
	world_env.environment = env
	add_child(world_env)

	var sun := DirectionalLight3D.new()
	sun.rotation_degrees = Vector3(-52, -28, 0)
	sun.light_energy = 1.25
	sun.shadow_enabled = true
	add_child(sun)

func _mat(color: Color, roughness := 0.9) -> StandardMaterial3D:
	var m := StandardMaterial3D.new()
	m.albedo_color = color
	m.roughness = roughness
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
	ground.subdivide_width = 48
	ground.subdivide_depth = 48
	_mesh_node(ground, _mat(Color(0.29, 0.55, 0.28)), self, Vector3.ZERO)

	var water := CylinderMesh.new()
	water.top_radius = 8.5
	water.bottom_radius = 8.5
	water.height = 0.18
	var lake := _mesh_node(water, _mat(Color(0.12, 0.55, 0.72), 0.24), self, Vector3(13, 0.12, -11))
	lake.name = "BlueLake"

	var rng := RandomNumberGenerator.new()
	rng.seed = 4127
	for i in range(105):
		var x := rng.randf_range(-42, 42)
		var z := rng.randf_range(-42, 42)
		if Vector2(x - 13, z + 11).length() < 11.0 or Vector2(x, z).length() < 5.0:
			continue
		_make_tree(Vector3(x, 0, z), rng.randf_range(0.8, 1.35), rng)

	for i in range(24):
		var x := rng.randf_range(-35, 35)
		var z := rng.randf_range(-35, 35)
		_make_rock(Vector3(x, 0.15, z), rng.randf_range(0.45, 1.1))

	for i in range(12):
		var angle := TAU * float(i) / 12.0
		var p := Vector3(cos(angle) * 17.0, 1.1, sin(angle) * 17.0)
		_make_crystal(p)

	for i in range(6):
		var p := Vector3(rng.randf_range(-26, 26), 1.5, rng.randf_range(-26, 26))
		_make_wisp(p, i)

	_make_gate(Vector3(0, 0, -29))

func _make_tree(pos: Vector3, scale_factor: float, rng: RandomNumberGenerator) -> void:
	var tree := Node3D.new()
	tree.position = pos
	tree.scale = Vector3.ONE * scale_factor
	add_child(tree)
	var trunk := CylinderMesh.new()
	trunk.top_radius = 0.28
	trunk.bottom_radius = 0.43
	trunk.height = 3.0
	_mesh_node(trunk, _mat(Color(0.31, 0.17, 0.10)), tree, Vector3(0, 1.5, 0))
	for j in range(3):
		var crown := SphereMesh.new()
		crown.radius = 1.55 - j * 0.16
		crown.height = crown.radius * 1.8
		var colors := [Color(0.17, 0.43, 0.20), Color(0.22, 0.52, 0.23), Color(0.31, 0.61, 0.27)]
		var leaf := _mesh_node(crown, _mat(colors[j]), tree, Vector3(0, 3.0 + j * 0.78, 0))
		leaf.scale = Vector3(1.0, 0.86, 1.0)
	tree.set_meta("sway_seed", rng.randf_range(0.0, TAU))

func _make_rock(pos: Vector3, size: float) -> void:
	var mesh := SphereMesh.new()
	mesh.radius = size
	mesh.height = size * 1.35
	var rock := _mesh_node(mesh, _mat(Color(0.42, 0.43, 0.38)), self, pos)
	rock.scale = Vector3(1.25, 0.75, 0.9)
	rock.rotation.y = pos.x * 0.3

func _make_crystal(pos: Vector3) -> void:
	var mesh := PrismMesh.new()
	mesh.size = Vector3(0.8, 1.7, 0.8)
	var mat := _mat(Color(0.18, 0.88, 1.0), 0.22)
	mat.emission_enabled = true
	mat.emission = Color(0.08, 0.55, 0.95)
	mat.emission_energy_multiplier = 1.4
	var node := _mesh_node(mesh, mat, self, pos)
	node.name = "Crystal"
	node_nodes_add_collision(node, 1.2)
	crystal_nodes.append(node)

func node_nodes_add_collision(node: Node3D, radius: float) -> void:
	var area := Area3D.new()
	var shape := CollisionShape3D.new()
	var sphere := SphereShape3D.new()
	sphere.radius = radius
	shape.shape = sphere
	area.add_child(shape)
	node.add_child(area)
	area.body_entered.connect(_on_crystal_body_entered.bind(node))

func _on_crystal_body_entered(body: Node3D, crystal: Node3D) -> void:
	if body == player and is_instance_valid(crystal):
		crystals += 1
		crystal.queue_free()
		crystal_nodes.erase(crystal)
		_update_hud()

func _make_wisp(pos: Vector3, index: int) -> void:
	var wisp := Node3D.new()
	wisp.position = pos
	add_child(wisp)
	var orb := SphereMesh.new()
	orb.radius = 0.48
	orb.height = 0.96
	var mat := _mat(Color(0.82, 0.96, 1.0), 0.2)
	mat.emission_enabled = true
	mat.emission = Color(0.22, 0.72, 1.0)
	mat.emission_energy_multiplier = 1.8
	_mesh_node(orb, mat, wisp, Vector3.ZERO)
	var glow := OmniLight3D.new()
	glow.light_color = Color(0.25, 0.72, 1.0)
	glow.light_energy = 0.8
	glow.omni_range = 4.0
	wisp.add_child(glow)
	wisp.set_meta("phase", float(index) * 1.7)
	wisp.set_meta("freed", false)
	wisps.append(wisp)

func _make_gate(pos: Vector3) -> void:
	var gate := Node3D.new()
	gate.position = pos
	add_child(gate)
	var pillar := BoxMesh.new()
	pillar.size = Vector3(1.1, 6.0, 1.0)
	var stone := _mat(Color(0.42, 0.39, 0.53))
	_mesh_node(pillar, stone, gate, Vector3(-3.2, 3, 0))
	_mesh_node(pillar, stone, gate, Vector3(3.2, 3, 0))
	var top := BoxMesh.new()
	top.size = Vector3(7.4, 1.1, 1.1)
	_mesh_node(top, stone, gate, Vector3(0, 6, 0))
	var ring := TorusMesh.new()
	ring.inner_radius = 1.8
	ring.outer_radius = 2.05
	var glowmat := _mat(Color(0.25, 0.85, 1.0), 0.25)
	glowmat.emission_enabled = true
	glowmat.emission = Color(0.1, 0.6, 1.0)
	glowmat.emission_energy_multiplier = 2.0
	var portal := _mesh_node(ring, glowmat, gate, Vector3(0, 3.2, -0.25))
	portal.rotation.x = PI / 2.0

func _build_player() -> void:
	player = CharacterBody3D.new()
	player.name = "Player"
	player.position = Vector3(0, 1.1, 4)
	add_child(player)
	var capsule := CapsuleMesh.new()
	capsule.radius = 0.48
	capsule.height = 1.9
	var body_mesh := _mesh_node(capsule, _mat(Color(0.95, 0.58, 0.25)), player, Vector3(0, 0, 0))
	body_mesh.name = "Explorer"
	var collider := CollisionShape3D.new()
	var capsule_shape := CapsuleShape3D.new()
	capsule_shape.radius = 0.48
	capsule_shape.height = 1.9
	collider.shape = capsule_shape
	player.add_child(collider)
	var pivot := Node3D.new()
	pivot.position = Vector3(0, 1.2, 0)
	player.add_child(pivot)
	camera_pivot = pivot
	camera = Camera3D.new()
	camera.position = Vector3(0, 3.5, 8.5)
	camera.look_at_from_position(camera.position, Vector3.ZERO, Vector3.UP)
	camera.current = true
	pivot.add_child(camera)

func _build_hud() -> void:
	hud = CanvasLayer.new()
	add_child(hud)
	var panel := PanelContainer.new()
	panel.position = Vector2(22, 18)
	panel.custom_minimum_size = Vector2(260, 62)
	var label := Label.new()
	label.name = "Stats"
	label.add_theme_font_size_override("font_size", 22)
	label.add_theme_color_override("font_color", Color(1, 1, 1))
	label.text = "SOLARIA   •   بلورات: 0/12"
	panel.add_child(label)
	hud.add_child(panel)

	var help := Label.new()
	help.position = Vector2(22, 88)
	help.text = "WASD للحركة  •  Shift للجري  •  E للنبضة السحرية"
	help.add_theme_font_size_override("font_size", 16)
	help.add_theme_color_override("font_color", Color.WHITE)
	hud.add_child(help)

	if mobile_controls:
		_add_mobile_controls()

func _add_mobile_controls() -> void:
	var left := TouchScreenButton.new()
	left.position = Vector2(105, -115)
	left.position = Vector2(120, get_viewport().get_visible_rect().size.y - 145)
	left.action = "move_forward"
	left.texture_normal = _make_button_texture(Color(0.15, 0.3, 0.42, 0.78))
	left.texture_pressed = _make_button_texture(Color(0.2, 0.65, 0.9, 0.9))
	left.visibility_mode = TouchScreenButton.VISIBILITY_TOUCHSCREEN
	hud.add_child(left)
	var pulse := Button.new()
	pulse.text = "نبضة"
	pulse.position = Vector2(get_viewport().get_visible_rect().size.x - 135, get_viewport().get_visible_rect().size.y - 105)
	pulse.size = Vector2(105, 62)
	pulse.pressed.connect(_magic_pulse)
	hud.add_child(pulse)

func _make_button_texture(color: Color) -> Texture2D:
	var image := Image.create(100, 100, false, Image.FORMAT_RGBA8)
	image.fill(color)
	return ImageTexture.create_from_image(image)

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion and Input.mouse_mode == Input.MOUSE_MODE_CAPTURED:
		yaw -= event.relative.x * LOOK_SENSITIVITY
		pitch = clampf(pitch - event.relative.y * LOOK_SENSITIVITY, -0.85, 0.25)
	if event is InputEventKey and event.pressed and event.keycode == KEY_ESCAPE:
		Input.mouse_mode = Input.MOUSE_MODE_VISIBLE
	if event is InputEventKey and event.pressed and event.keycode == KEY_E:
		_magic_pulse()
	if event is InputEventScreenTouch:
		var screen_width := get_viewport().get_visible_rect().size.x
		if event.pressed:
			if event.position.x < screen_width * 0.42 and move_touch == -1:
				move_touch = event.index
				move_origin = event.position
				move_vector = Vector2.ZERO
			elif event.position.x >= screen_width * 0.42 and look_touch == -1:
				look_touch = event.index
				last_touch = event.position
		else:
			if event.index == move_touch:
				move_touch = -1
				move_vector = Vector2.ZERO
			if event.index == look_touch:
				look_touch = -1
	if event is InputEventScreenDrag and event.index == move_touch:
		var drag := (event.position - move_origin) / 75.0
		move_vector = Vector2(drag.x, -drag.y).limit_length(1.0)
	if event is InputEventScreenDrag and event.index == look_touch:
		var delta := event.position - last_touch
		yaw -= delta.x * LOOK_SENSITIVITY
		pitch = clampf(pitch - delta.y * LOOK_SENSITIVITY, -0.85, 0.25)
		last_touch = event.position

func _physics_process(delta: float) -> void:
	pulse_cooldown = maxf(0.0, pulse_cooldown - delta)
	var input_dir := Vector2(
		float(Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT)) - float(Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT)),
		float(Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN)) - float(Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP))
	)
	input_dir += move_vector
	input_dir = input_dir.limit_length(1.0)
	var forward := Vector3(-sin(yaw), 0, -cos(yaw))
	var right := Vector3(forward.z, 0, -forward.x)
	var direction := (right * input_dir.x + forward * input_dir.y).normalized()
	var speed := MOVE_SPEED * (1.55 if Input.is_key_pressed(KEY_SHIFT) else 1.0)
	player.velocity.x = direction.x * speed
	player.velocity.z = direction.z * speed
	player.velocity.y -= 22.0 * delta
	player.move_and_slide()
	camera_pivot.rotation.y = yaw
	camera.rotation.x = pitch

	for wisp in wisps:
		if is_instance_valid(wisp) and not wisp.get_meta("freed"):
			var phase: float = wisp.get_meta("phase")
			wisp.position.y = 1.5 + sin(Time.get_ticks_msec() * 0.0018 + phase) * 0.35
			wisp.rotation.y += delta * 0.5
	for crystal in crystal_nodes:
		if is_instance_valid(crystal):
			crystal.rotation.y += delta * 1.2
			crystal.position.y = 1.1 + sin(Time.get_ticks_msec() * 0.002 + crystal.position.x) * 0.16

func _process(_delta: float) -> void:
	if is_instance_valid(player) and camera:
		camera.position = Vector3(0, 3.5, 8.5)
		camera.look_at(Vector3(0, 0.9, -2.0), Vector3.UP)

func _magic_pulse() -> void:
	if pulse_cooldown > 0.0:
		return
	pulse_cooldown = 1.0
	for wisp in wisps:
		if is_instance_valid(wisp) and not wisp.get_meta("freed") and wisp.global_position.distance_to(player.global_position) < 7.0:
			wisp.set_meta("freed", true)
			wisp.queue_free()
	_update_hud()

func _update_hud() -> void:
	var stats := hud.get_node_or_null("PanelContainer/Stats")
	if stats:
		stats.text = "SOLARIA   •   بلورات: %d/12" % crystals
