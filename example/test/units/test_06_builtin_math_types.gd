extends JSTestUnit

func _run_tests() -> void:
	var ctx := JSContext.new()
	ctx.register_all_builtin_types()

	assert_eq(ctx.eval("new Vector2(3, 4).add(new Vector2(1, 2))"), Vector2(4, 6), "Vector2 add & roundtrip")
	assert_approx(ctx.eval("new Vector2(3, 4).length()"), 5.0, "Vector2 length")
	assert_eq(ctx.eval("new Vector2i(3, 4).add(new Vector2i(1, -2))"), Vector2i(4, 2), "Vector2i add & roundtrip")

	assert_eq(ctx.eval("new Vector3(1, 0, 0).cross(new Vector3(0, 1, 0))"), Vector3(0, 0, 1), "Vector3 cross & roundtrip")
	assert_eq(ctx.eval("new Vector3i(1, 2, 3).sub(new Vector3i(1, 1, 1))"), Vector3i(0, 1, 2), "Vector3i sub & roundtrip")

	assert_approx(ctx.eval("new Vector4(1, 2, 3, 4).dot(new Vector4(1, 1, 1, 1))"), 10.0, "Vector4 dot")
	assert_eq(ctx.eval("new Vector4i(1, 2, 3, 4).add(new Vector4i(4, 3, 2, 1))"), Vector4i(5, 5, 5, 5), "Vector4i add & roundtrip")

	var col = ctx.eval("new Color('#ff0000')")
	assert_true(col is Color and col.is_equal_approx(Color(1, 0, 0, 1)), "Color hex constructor & roundtrip")

	assert_eq(ctx.eval("new Rect2(0, 0, 10, 20).has_point(new Vector2(5, 5))"), true, "Rect2 has_point")
	assert_eq(ctx.eval("new Rect2i(0, 0, 10, 20).get_area()"), 200, "Rect2i get_area")

	var q = ctx.eval("new Quaternion(new Vector3(0, 1, 0), Math.PI / 2).normalized()")
	assert_true(q is Quaternion and q.is_equal_approx(Quaternion(Vector3(0, 1, 0), PI / 2.0)), "Quaternion axis-angle & roundtrip")

	var b_vec = ctx.eval("new Basis(new Vector3(0, 1, 0), Math.PI / 2).xform(new Vector3(1, 0, 0))")
	assert_true(b_vec is Vector3 and b_vec.is_equal_approx(Vector3(0, 0, -1)), "Basis xform")

	var t2_vec = ctx.eval("new Transform2D(0, new Vector2(10, 5)).xform(new Vector2(2, 3))")
	assert_true(t2_vec is Vector2 and t2_vec.is_equal_approx(Vector2(12, 8)), "Transform2D xform")

	var t3_origin = ctx.eval("new Transform3D(new Basis(), new Vector3(1, 2, 3)).translated(new Vector3(4, 5, 6)).origin")
	assert_true(t3_origin is Vector3 and t3_origin.is_equal_approx(Vector3(5, 7, 9)), "Transform3D translated")

	assert_approx(ctx.eval("new Plane(new Vector3(0, 1, 0), 2).distance_to(new Vector3(0, 5, 0))"), 3.0, "Plane distance_to")
	assert_approx(ctx.eval("new AABB(new Vector3(0, 0, 0), new Vector3(2, 3, 4)).get_volume()"), 24.0, "AABB get_volume")

	ctx.dispose()
