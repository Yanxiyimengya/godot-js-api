# JSBytecodeOptions

继承自 `RefCounted`

字节码验证选项。

## 描述

将其传给 `eval_bytecode()` 或模块加载器，决定如何验证字节码包。

## 属性

| 类型 | 属性 | 默认值 |
| --- | --- | --- |
| `PackedByteArray` | [`verify_key`](#property-0) | `PackedByteArray()` |
| `bool` | [`allow_untrusted`](#property-1) | `false` |

## 属性说明

### verify_key {#property-0}

`verify_key: PackedByteArray`

| | 方法 |
| --- | --- |
| 设置 | `set_verify_key()` |
| 读取 | `get_verify_key()` |

用于 HMAC-SHA256 验证的密钥。

### allow_untrusted {#property-1}

`allow_untrusted: bool`

| | 方法 |
| --- | --- |
| 设置 | `set_allow_untrusted()` |
| 读取 | `get_allow_untrusted()` |

开启后允许执行未经可信签名验证的字节码。用于宿主管理的本地缓存。
