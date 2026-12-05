class_name JSTestUnit
extends Node

## Base node class for all Godot JS Runtime test units.
## Attach subclasses as children of TestSuite (test_suite.tscn) and toggle
## `test_enabled` in the Inspector to control which tests execute.

@export var test_enabled: bool = true
@export var unit_description: String = ""

var total_assertions: int = 0
var passed_count: int = 0
var failed_count: int = 0
var failures: Array[String] = []
var duration_ms: float = 0.0
var skipped: bool = false

func reset_stats() -> void:
	total_assertions = 0
	passed_count = 0
	failed_count = 0
	failures.clear()
	duration_ms = 0.0
	skipped = false

func execute() -> void:
	reset_stats()
	if not test_enabled:
		skipped = true
		return
	var t0 := Time.get_ticks_usec()
	await _run_tests()
	duration_ms = float(Time.get_ticks_usec() - t0) / 1000.0

## Override in subclasses to implement unit test logic (supports `await`).
func _run_tests() -> void:
	pass

func assert_true(condition: bool, message: String) -> void:
	total_assertions += 1
	if condition:
		passed_count += 1
	else:
		failed_count += 1
		var entry := "[%s] %s" % [name, message]
		failures.append(entry)
		printerr("  [FAIL] ", entry)

func assert_false(condition: bool, message: String) -> void:
	assert_true(not condition, message)

func assert_eq(actual: Variant, expected: Variant, message: String) -> void:
	var ok: bool = (actual == expected)
	if ok:
		assert_true(true, message)
	else:
		assert_true(false, "%s (expected: %s, got: %s)" % [message, str(expected), str(actual)])

func assert_approx(actual: Variant, expected: float, message: String) -> void:
	var ok := (actual is float or actual is int) and is_equal_approx(float(actual), expected)
	if ok:
		assert_true(true, message)
	else:
		assert_true(false, "%s (expected approx: %s, got: %s)" % [message, str(expected), str(actual)])

func assert_is_error(value: Variant, expected_code: int, message: String) -> void:
	if value is JSError and value.code == expected_code:
		assert_true(true, message)
	else:
		var got_desc := str(value)
		if value is JSError:
			got_desc = "JSError(code=%d, name=%s, msg=%s)" % [value.code, value.name, value.message]
		assert_true(false, "%s (expected JSError code=%d, got: %s)" % [message, expected_code, got_desc])
