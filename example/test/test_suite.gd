extends Node

## Master test runner node for test_suite.tscn.
## Discovers all child JSTestUnit nodes, executes enabled ones in scene order,
## and prints a structured summary report.

@export var auto_run_on_ready: bool = true
@export var quit_after_tests_in_headless: bool = true

func _ready() -> void:
	if auto_run_on_ready:
		call_deferred("run_all_tests")

func run_all_tests() -> void:
	var units: Array[JSTestUnit] = []
	for child in get_children():
		if child is JSTestUnit:
			units.append(child)

	print("==================================================================")
	print("  Godot JS Runtime — Scene Test Suite (%d units discovered)" % units.size())
	print("==================================================================")

	var total_units := units.size()
	var enabled_units := 0
	var skipped_units := 0
	var passed_units := 0
	var failed_units := 0

	var total_assertions := 0
	var total_passed := 0
	var total_failed := 0
	var all_failures: Array[String] = []

	var suite_t0 := Time.get_ticks_usec()

	for unit in units:
		if not unit.test_enabled:
			unit.reset_stats()
			unit.skipped = true
			skipped_units += 1
			print("[SKIP] %-34s | disabled in inspector" % unit.name)
			continue

		enabled_units += 1
		await unit.execute()

		total_assertions += unit.total_assertions
		total_passed += unit.passed_count
		total_failed += unit.failed_count
		all_failures.append_array(unit.failures)

		var status_tag := "PASS" if unit.failed_count == 0 else "FAIL"
		if unit.failed_count == 0:
			passed_units += 1
		else:
			failed_units += 1

		print("[%s] %-34s | %2d/%-2d passed | %6.2f ms%s" % [
			status_tag,
			unit.name,
			unit.passed_count,
			unit.total_assertions,
			unit.duration_ms,
			"" if unit.unit_description.is_empty() else (" | " + unit.unit_description)
		])

	var total_duration_ms := float(Time.get_ticks_usec() - suite_t0) / 1000.0

	print("------------------------------------------------------------------")
	print("  TEST SUMMARY")
	print("------------------------------------------------------------------")
	print("  Units      : %d total | %d enabled (%d passed, %d failed) | %d skipped" % [
		total_units, enabled_units, passed_units, failed_units, skipped_units
	])
	print("  Assertions : %d total | %d passed | %d failed" % [
		total_assertions, total_passed, total_failed
	])
	print("  Duration   : %.2f ms" % total_duration_ms)
	print("  Result     : %s" % ("ALL PASSED" if total_failed == 0 else "FAILED"))

	if not all_failures.is_empty():
		print("------------------------------------------------------------------")
		print("  FAILURE DETAILS (%d):" % all_failures.size())
		for i in all_failures.size():
			print("    %d. %s" % [i + 1, all_failures[i]])

	print("==================================================================")

	if quit_after_tests_in_headless and DisplayServer.get_name() == "headless":
		get_tree().quit(0 if total_failed == 0 else 1)
