extends Area2D

signal hit(body: Node2D)

const FG := Color(0.93, 0.93, 0.96)

var speed := 0.0

func _ready() -> void:
	body_entered.connect(_on_body_entered)

func setup(w: int, h: int, ground_y: float) -> void:
	var spr := Sprite2D.new()
	spr.texture = PixelSprite.make_rect_texture(w, h, FG)
	spr.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	spr.centered = false
	add_child(spr)
	var shape := CollisionShape2D.new()
	var rect := RectangleShape2D.new()
	rect.size = Vector2(w, h)
	shape.shape = rect
	shape.position = Vector2(w / 2.0, -h)
	add_child(shape)
	position.y = ground_y

func _physics_process(delta: float) -> void:
	position.x -= speed * delta
	if position.x < -60.0:
		queue_free()

func _on_body_entered(body: Node2D) -> void:
	if body is CharacterBody2D:
		hit.emit(body)
