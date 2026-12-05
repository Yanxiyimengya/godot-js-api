extends JSTestUnit

func _run_tests() -> void:
	var rt := JSRuntime.new()
	var logs: Array[String] = []
	rt.console_logged.connect(func(level: StringName, msg: String, _ctx: JSContext):
		logs.append(str(level) + ":" + msg)
	)

	var ctx := rt.create_context(JSRuntime.CAP_DEFAULT | JSRuntime.CAP_TIMERS | JSRuntime.CAP_CONSOLE)

	# 1. console_logged forwarding
	ctx.eval("console.log('hello', 123); console.warn('careful');")
	assert_eq(logs.size(), 2, "console_logged emitted twice")
	assert_eq(logs[0], "log:hello 123", "console.log formats multiple arguments")
	assert_eq(logs[1], "warn:careful", "console.warn forwards level")

	# 2. JSPromise fulfilled & rejected
	var p_ok = ctx.eval("(async () => 40 + 2)()")
	assert_true(p_ok is JSPromise, "async IIFE returns JSPromise")
	rt.poll(0.016)
	assert_eq(p_ok.get_state(), JSPromise.FULFILLED, "JSPromise transitions to FULFILLED")
	assert_eq(p_ok.get_result(), 42, "JSPromise resolved value matches")

	var p_err = ctx.eval("Promise.reject(new Error('boom'))")
	assert_true(p_err is JSPromise, "Promise.reject returns JSPromise")
	rt.poll(0.016)
	assert_eq(p_err.get_state(), JSPromise.REJECTED, "JSPromise transitions to REJECTED")
	assert_true(p_err.get_result() is JSError, "JSPromise rejected result is JSError")

	# 3. setTimeout, clearTimeout & setInterval driven by poll(delta)
	ctx.eval("""
		globalThis.fired = 0;
		globalThis.cancelled_fired = false;
		setTimeout(() => { globalThis.fired += 1; }, 20);
		const cid = setTimeout(() => { globalThis.cancelled_fired = true; }, 10);
		clearTimeout(cid);
	""")
	rt.poll(0.01)
	assert_eq(ctx.get_global("fired"), 0, "setTimeout does not fire early")
	rt.poll(0.02)
	assert_eq(ctx.get_global("fired"), 1, "setTimeout fires after due delay")
	assert_eq(ctx.get_global("cancelled_fired"), false, "clearTimeout prevents callback execution")

	ctx.eval("""
		globalThis.ticks = 0;
		globalThis._iv = setInterval(() => { globalThis.ticks += 1; }, 15);
	""")
	rt.poll(0.016)
	rt.poll(0.016)
	assert_eq(ctx.get_global("ticks"), 2, "setInterval fires repeatedly on poll")
	ctx.eval("clearInterval(globalThis._iv);")
	rt.poll(0.05)
	assert_eq(ctx.get_global("ticks"), 2, "clearInterval stops interval")

	rt.dispose()
