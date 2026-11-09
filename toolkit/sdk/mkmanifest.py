#!/usr/bin/env python3
"""Write a mod's manifest into its module, as the `gta.manifest` custom section
(specs/001-embedded-mod-toolkit/contracts/manifest.md).

    mkmanifest.py MOD.toml IN.wasm OUT.wasm   OUT is IN with the section appended
    mkmanifest.py MOD.toml --bytes OUT.bin    only the section's contents

MOD.toml is a small `key = value` file (one per line, `#` comments, values optionally in double quotes):

    id = hello                    1-32 characters [a-z0-9_-]
    name = Hello                  at most 64 UTF-8 bytes
    version = 1.0                 at most 16 bytes
    api_version = 1               the interface version the mod needs
    permissions = network         optional: comma-separated, only `network` exists
    replaces = some.hook:optional optional: comma-separated hook:optional|required
    observes = game.process       optional: comma-separated hook ids

Anything else (an unknown key, a value over its limit, a malformed hook id) is an error: the game would refuse the
mod anyway, so the SDK refuses to build it.
"""
import re
import struct
import sys

MAGIC = 0x444F4D47  # "GMOD"
FORMAT = 1
PERMISSIONS = {"network": 1}
POLICIES = {"optional": 0, "required": 1}
ID_RE = re.compile(r"[a-z0-9_-]{1,32}\Z")
# hook ids: lowercase letters, digits, '_' and '.', not ending in before or after (mod-abi.md)
HOOK_RE = re.compile(r"[a-z0-9_]+(\.[a-z0-9_]+)*\Z")
KEYS = ("id", "name", "version", "api_version", "permissions", "replaces", "observes")


class ManifestError(Exception):
    pass


def parse(text):
    fields = {}
    for number, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        key, sep, value = line.partition("=")
        key, value = key.strip(), value.strip()
        if not sep or key not in KEYS:
            raise ManifestError(f"line {number}: expected one of {', '.join(KEYS)} = value")
        if key in fields:
            raise ManifestError(f"line {number}: {key} given twice")
        if len(value) >= 2 and value[0] == value[-1] == '"':
            value = value[1:-1]
        fields[key] = value
    for key in ("id", "name", "version", "api_version"):
        if key not in fields:
            raise ManifestError(f"{key} is missing")
    return fields


def hook_id(value):
    if not HOOK_RE.match(value) or value.endswith((".before", ".after", "_before", "_after")):
        raise ManifestError(f"bad hook id {value!r}: lowercase letters, digits, '_' and '.', not ending in before or "
                            "after")
    return value


def items(value):
    return [v.strip() for v in value.split(",") if v.strip()] if value else []


def encode(fields):
    def string(value, limit, what):
        data = value.encode("utf-8")
        if len(data) > limit:
            raise ManifestError(f"{what} is {len(data)} bytes, at most {limit}")
        return struct.pack("<H", len(data)) + data

    if not ID_RE.match(fields["id"]):
        raise ManifestError(f"id {fields['id']!r}: 1-32 characters [a-z0-9_-]")
    if not fields["name"]:
        raise ManifestError("name is empty")
    try:
        api_version = int(fields["api_version"])
    except ValueError:
        raise ManifestError("api_version is not a number") from None
    if not 1 <= api_version <= 0xFFFFFFFF:
        raise ManifestError("api_version must be 1 or more")
    permissions = 0
    for name in items(fields.get("permissions")):
        if name not in PERMISSIONS:
            raise ManifestError(f"unknown permission {name!r} (known: {', '.join(PERMISSIONS)})")
        permissions |= PERMISSIONS[name]
    replaces = []
    for item in items(fields.get("replaces")):
        hook, sep, policy = item.partition(":")
        if not sep or policy not in POLICIES:
            raise ManifestError(f"replaces {item!r}: write hook:optional or hook:required")
        replaces.append((hook_id(hook), POLICIES[policy]))
    observes = [hook_id(h) for h in items(fields.get("observes"))]
    hooks = [h for h, _ in replaces] + observes
    if len(set(hooks)) != len(hooks):
        raise ManifestError("a hook is listed twice")

    out = struct.pack("<IHI", MAGIC, FORMAT, api_version)
    out += string(fields["id"], 32, "id") + string(fields["name"], 64, "name")
    out += string(fields["version"], 16, "version")
    out += struct.pack("<IH", permissions, len(replaces))
    for hook, policy in replaces:
        out += string(hook, 0xFFFF, "hook id") + struct.pack("<B", policy)
    out += struct.pack("<H", len(observes))
    for hook in observes:
        out += string(hook, 0xFFFF, "hook id")
    return out


def leb128(n):
    out = bytearray()
    while True:
        byte = n & 0x7F
        n >>= 7
        out.append(byte | (0x80 if n else 0))
        if not n:
            return bytes(out)


def custom_section(name, payload):
    body = leb128(len(name)) + name.encode() + payload
    return b"\x00" + leb128(len(body)) + body


def main(argv):
    if len(argv) != 4:
        print("usage: mkmanifest.py MOD.toml IN.wasm OUT.wasm | MOD.toml --bytes OUT.bin", file=sys.stderr)
        return 2
    toml, src, dst = argv[1:]
    try:
        with open(toml, encoding="utf-8") as f:
            payload = encode(parse(f.read()))
    except ManifestError as e:
        print(f"{toml}: {e}", file=sys.stderr)
        return 1
    if src == "--bytes":
        data = payload
    else:
        with open(src, "rb") as f:
            data = f.read()
        if data[:8] != b"\x00asm\x01\x00\x00\x00":
            print(f"{src}: not a WebAssembly module", file=sys.stderr)
            return 1
        # a custom section may come anywhere after the header; appended, it leaves the module's code as built
        data += custom_section("gta.manifest", payload)
    with open(dst, "wb") as f:
        f.write(data)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
