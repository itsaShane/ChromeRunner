class_name PixelSprite
extends RefCounted

static func make_texture(rows: Array, color: Color) -> ImageTexture:
	var h := rows.size()
	var w := (rows[0] as String).length()
	var img := Image.create(w, h, false, Image.FORMAT_RGBA8)
	for y in h:
		var row := rows[y] as String
		for x in w:
			if row.substr(x, 1) == "#":
				img.set_pixel(x, y, color)
	return ImageTexture.create_from_image(img)

static func make_rect_texture(w: int, h: int, color: Color) -> ImageTexture:
	var line := "#".repeat(w)
	var rows: Array = []
	for i in h:
		rows.append(line)
	return make_texture(rows, color)
