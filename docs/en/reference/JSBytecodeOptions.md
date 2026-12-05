# JSBytecodeOptions

Inherits: `RefCounted`

Bytecode verification options.

## Description

Pass this to `eval_bytecode()` or a module loader to configure how bytecode bundles are verified.

## Properties

| Type | Property | Default |
| --- | --- | --- |
| `PackedByteArray` | [`verify_key`](#property-0) | `PackedByteArray()` |
| `bool` | [`allow_untrusted`](#property-1) | `false` |

## Property Descriptions

### verify_key {#property-0}

`verify_key: PackedByteArray`

| | Method |
| --- | --- |
| Setter | `set_verify_key()` |
| Getter | `get_verify_key()` |

Key used for HMAC-SHA256 verification.

### allow_untrusted {#property-1}

`allow_untrusted: bool`

| | Method |
| --- | --- |
| Setter | `set_allow_untrusted()` |
| Getter | `get_allow_untrusted()` |

When enabled, allows executing bytecode without trusted signature verification. Intended for host-managed local caches.
