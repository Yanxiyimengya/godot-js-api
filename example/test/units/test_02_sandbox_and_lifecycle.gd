extends JSTestUnit

func _run_tests() -> void:
	# 1. Execution timeout & tainted state
	var rt := JSRuntime.new()
	rt.execution_timeout_ms = 40
	var ctx := rt.create_context()
	var t_err = ctx.eval("while (true) {}")
	assert_is_error(t_err, JSError.TIMEOUT_ERROR, "infinite loop interrupted with TIMEOUT_ERROR")
	assert_true(rt.is_tainted(), "runtime marked tainted after timeout")
	rt.dispose()
	assert_true(rt.is_disposed() and ctx.is_disposed(), "dispose marks runtime and context disposed")

	# 2. Memory limit enforcement
	var mem_rt := JSRuntime.new()
	mem_rt.memory_limit_bytes = 2 * 1024 * 1024
	var mem_ctx := mem_rt.create_context()
	var m_err = mem_ctx.eval("const arr = []; for (let i = 0; i < 64; i++) arr.push(new Uint8Array(1024 * 1024));")
	assert_is_error(m_err, JSError.MEMORY_ERROR, "heap allocation exceeding limit returns MEMORY_ERROR")
	mem_rt.dispose()

	# 3. Safe deferred dispose() called synchronously inside host callback
	var cb_rt := JSRuntime.new()
	var cb_ctx := cb_rt.create_context(JSRuntime.CAP_DEFAULT | JSRuntime.CAP_CONSOLE)
	cb_rt.console_logged.connect(func(_lvl, _msg, _c): cb_rt.dispose(), CONNECT_ONE_SHOT)
	cb_ctx.eval("console.log('trigger dispose'); 42;")
	assert_true(cb_rt.is_disposed() and cb_ctx.is_disposed(), "dispose() inside console_logged callback completes safely")

	# 4. Timeout covers eval result marshalling getter
	var g_rt := JSRuntime.new()
	g_rt.execution_timeout_ms = 40
	var g_ctx := g_rt.create_context()
	var trap_err = g_ctx.eval("({ get trap() { while (true) {} } })")
	assert_is_error(trap_err, JSError.TIMEOUT_ERROR, "eval result getter respects timeout")
	g_rt.dispose()

	# 5. Timeout covers get_global() getter
	var g_rt2 := JSRuntime.new()
	g_rt2.execution_timeout_ms = 40
	var g_ctx2 := g_rt2.create_context()
	g_ctx2.eval("Object.defineProperty(globalThis, 'hang', { get() { while (true) {} } });")
	var hang_err = g_ctx2.get_global("hang")
	assert_is_error(hang_err, JSError.TIMEOUT_ERROR, "get_global getter respects timeout")
	g_rt2.dispose()

	# Queue context-only disposal while the shared runtime is active.
	var shared := JSRuntime.new()
	var first := shared.create_context(JSRuntime.CAP_DEFAULT | JSRuntime.CAP_CONSOLE)
	var second := shared.create_context()
	shared.console_logged.connect(func(_level, _msg, source): source.dispose(), CONNECT_ONE_SHOT)
	first.eval("console.log('dispose one context')")
	assert_true(first.is_disposed(), "Context disposal processed after callback")
	assert_eq(shared.get_execution_stats()["context_count"], 1, "Deferred context removed on scope exit")
	assert_eq(second.eval("6 * 7"), 42, "Sibling survives deferred disposal")
	shared.dispose()
