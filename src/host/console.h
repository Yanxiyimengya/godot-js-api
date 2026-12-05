#pragma once

namespace gdjs {

class JSContextImpl;

// Installs globalThis.console with log, info, warn, and error methods
// forwarding formatted messages to JSRuntimeImpl::emit_console_log.
void install_console(JSContextImpl *ctx_impl);

} // namespace gdjs
