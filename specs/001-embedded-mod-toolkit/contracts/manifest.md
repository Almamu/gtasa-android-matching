# Contract: the `gta.manifest` custom section

Binary, little-endian, inside `mod.wasm`. Written by the SDK's build script from `mod.toml`-style text; read by the
loader before the module is instantiated.

```text
u32  magic         = 0x444F4D47 ("GMOD")
u16  format        = 1
u32  api_version
str  id            ; str = u16 length + UTF-8 bytes
str  name
str  version
u32  permissions   ; bit 0: network; other bits must be 0
u16  n_replaces
     n × { str hook_id ; u8 policy (0 optional, 1 required) }
u16  n_observes
     n × { str hook_id }
```

Rules: the section must appear once; trailing bytes, unknown bits, a hook id not in the game's table, or a hook
listed both under `replaces` and as not replaceable → the mod is refused with the reason. Later formats only append
fields; a loader reads the fields it knows for the format number it supports.
