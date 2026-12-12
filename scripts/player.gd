extends CharacterBody2D

const GRAVITY := 1500.0
const JUMP_VELOCITY := -480.0
const RUN_FPS := 8.0
const FG := Color(0.93, 0.93, 0.96)

const FRAME_A := [
	"..######..",
	".########.",
	"##########",
	"##########",
	"##########",
	".########.",
	"..######..",
	"...####...",
	"...#..#...",
	"...#..#...",
	"..##..##..",
	"..........",
]

const FRAME_B := [
	"..######..",
	".########.",
	"##########",
	"##########",
	"##########",
	".########.",
	"..######..",
	"...####...",
	"..#....#..",
	"..#....#..",
	".##....##.",
	"..........",
]

var alive := true
var _frames: Array = []
var _frame := 0
var _timer := 0.0

@onready var _sprite: Sprite2D = $Sprite2D

func _ready() -> void:
	_frames = [
		PixelSprite.make_texture(FRAME_A, FG),
		PixelSprite.make_texture(FRAME_B, FG),
	]
	_sprite.centered = false
	_sprite.position = Vector2(-5, -12)
	_sprite.texture = _frames[0]

func _physics_process(delta: float) -> void:
	if not alive:
		return
	if not is_on_floor():
		velocity.y += GRAVITY * delta
	else:
		velocity.y = 0.0
	move_and_slide()
	_timer += delta
	if _timer >= 1.0 / RUN_FPS:
		_timer = 0.0
		_frame = (_frame + 1) % _frames.size()
		_sprite.texture = _frames[_frame]

func jump() -> void:
	if alive and is_on_floor():
		velocity.y = JUMP_VELOCITY

func cut_jump() -> void:
	if velocity.y < 0.0:
		velocity.y *= 0.45

func kill() -> void:
	alive = false
	_sprite.rotation = -0.6

func revive() -> void:
	alive = true
	_sprite.rotation = 0.0
