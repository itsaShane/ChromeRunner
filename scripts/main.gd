extends Node2D

const FG := Color(0.93, 0.93, 0.96)
const GROUND_Y := 160.0
const START_SPEED := 130.0
const MAX_SPEED := 340.0
const ACCEL := 6.0
const WORLD_W := 320.0

@onready var player: CharacterBody2D = $Player
@onready var obstacle_holder: Node2D = $ObstacleHolder
@onready var stars: Node2D = $Stars
@onready var pebbles: Node2D = $Pebbles
@onready var score_label: Label = $HUD/ScoreLabel
@onready var message_label: Label = $HUD/MessageLabel

var state := "ready"
var speed := START_SPEED
var distance := 0.0
var best := 0
var _spawn_timer := 1.0
var _rng := RandomNumberGenerator.new()
var _stars: Array = []
var _pebbles: Array = []

func _ready() -> void:
	_rng.randomize()
	DisplayServer.screen_set_orientation(DisplayServer.SCREEN_ORIENTATION_SENSOR_LANDSCAPE)
	var ground := ColorRect.new()
	ground.color = FG
	ground.position = Vector2(0, GROUND_Y)
	ground.size = Vector2(WORLD_W, 2)
	add_child(ground)
	move_child(ground, 0)
	_build_scenery()
	_load_best()
	_reset()
	message_label.text = "TAP TO RUN"

func _build_scenery() -> void:
	for i in 40:
		var s := Sprite2D.new()
		s.texture = PixelSprite.make_rect_texture(1, 1, FG)
		s.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		s.position = Vector2(_rng.randf_range(0, WORLD_W), _rng.randf_range(8, GROUND_Y - 24))
		stars.add_child(s)
		_stars.append([s, 1.0])
	for i in 24:
		var w := float(_rng.randi_range(2, 5))
		var p := Sprite2D.new()
		p.texture = PixelSprite.make_rect_texture(int(w), 1, FG)
		p.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
		p.position = Vector2(_rng.randf_range(0, WORLD_W), GROUND_Y + _rng.randi_range(2, 12))
		pebbles.add_child(p)
		_pebbles.append([p, w])

func _physics_process(delta: float) -> void:
	if state == "run":
		speed = min(speed + ACCEL * delta, MAX_SPEED)
		distance += speed * delta
		_spawn_timer -= delta
		if _spawn_timer <= 0.0:
			_spawn_obstacle()
			_spawn_timer = _rng.randf_range(0.7, 1.5) * (START_SPEED / speed)
		_update_score()
	var scroll := speed * delta if state == "run" else 0.0
	_scroll(_stars, scroll * 0.25)
	_scroll(_pebbles, scroll)
	for o in obstacle_holder.get_children():
		o.speed = speed if state == "run" else 0.0

func _scroll(items: Array, amount: float) -> void:
	for it in items:
		var s: Sprite2D = it[0]
		var w: float = it[1]
		s.position.x -= amount
		if s.position.x < -w:
			s.position.x += WORLD_W + w

func _spawn_obstacle() -> void:
	var w := _rng.randi_range(6, 16)
	var h := _rng.randi_range(12, 34)
	var obs: Area2D = preload("res://scenes/obstacle.tscn").instantiate()
	obstacle_holder.add_child(obs)
	obs.setup(w, h, GROUND_Y)
	obs.position.x = WORLD_W + 20.0
	obs.hit.connect(_on_obstacle_hit)

func _on_obstacle_hit(_body: Node2D) -> void:
	if state == "run":
		_die()

func _die() -> void:
	state = "dead"
	player.kill()
	best = maxi(best, int(distance / 10.0))
	_save_best()
	message_label.text = "GAME OVER\nBEST %d\nTAP TO RESTART" % best

func _unhandled_input(event: InputEvent) -> void:
	var pressed := false
	var released := false
	if event is InputEventScreenTouch:
		pressed = event.pressed
		released = not event.pressed
	elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
		pressed = event.pressed
		released = not event.pressed
	elif event is InputEventKey and not event.echo and (event.keycode == KEY_SPACE or event.keycode == KEY_UP or event.keycode == KEY_W):
		pressed = event.pressed
		released = not event.pressed
	if pressed:
		_on_tap()
	elif released and state == "run":
		player.cut_jump()

func _on_tap() -> void:
	match state:
		"ready":
			state = "run"
			message_label.text = ""
			player.jump()
		"run":
			player.jump()
		"dead":
			_reset()
			state = "run"
			message_label.text = ""
			player.jump()

func _reset() -> void:
	for o in obstacle_holder.get_children():
		o.queue_free()
	speed = START_SPEED
	distance = 0.0
	_spawn_timer = 1.0
	player.position = Vector2(48, GROUND_Y)
	player.velocity = Vector2.ZERO
	player.revive()
	_update_score()

func _update_score() -> void:
	score_label.text = "%06d" % int(distance / 10.0)

func _save_best() -> void:
	var f := FileAccess.open("user://best.txt", FileAccess.WRITE)
	if f:
		f.store_string(str(best))
		f.close()

func _load_best() -> void:
	if FileAccess.file_exists("user://best.txt"):
		var f := FileAccess.open("user://best.txt", FileAccess.READ)
		if f:
			best = int(f.get_as_text())
			f.close()
