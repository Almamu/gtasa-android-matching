#!/usr/bin/env python3
"""Generate one game build's hook code from toolkit/hooks.csv (specs/001-embedded-mod-toolkit/contracts/hooks.md).

    genhooks.py --platform linux_i686 [--csv toolkit/hooks.csv] --out build/toolkit/linux_i686

writes into OUT:
    hooks.gen.h       the hook ids (enum HookId), their count and names, and each one's kind
    hooks.gen.cpp     per hook the platform reaches: for `wrap`, __wrap_<symbol> calling __real_<symbol>; for
                      `patch`, toolkit_hook_<id>_before/_after, which a configure-time patch calls at the start and
                      end of the game function; for an event, one toolkit_hook_<id> the patch calls where the event
                      happens
    wrapflags         one -Wl,--wrap=<symbol> per `wrap` hook, for the game build's link

hooks.csv's columns: id, symbol (mangled), kind (observe, replaceable, event, internal), one column per game build
(linux_i686, linux_x86_64, android_armv7, android_arm64, windows_x86, windows_x86_64: `wrap`, `patch` or empty
when that build doesn't have the hook yet), args and result.

args are the function's parameters in hook-argument types, space-separated: i32, f32, bool, or a pool object (ped,
vehicle, object), which mods get as its handle; `this:<type>` first for a member function. result is void or one
of the same types. Any other type (a pointer to anything else) has no conversion: the row is refused, as the hook
isn't offered until the interface has a handle for it (contracts/hooks.md "Arguments").

Every wrapper runs, through toolkit/core/hooks.h: the observers' `before` in load order, then the replacement (for a
replaceable hook with a winner; if it fails, the original), else the original, then the observers' `after`; an event
row then calls each running mod's on_<name> export (event.new_game -> on_new_game). A patched event's args are what
the patch passes, which needn't be the function's: toolkit/patches/ writes the call.
"""
import argparse
import csv
import re
import sys

PLATFORMS = ("linux_i686", "linux_x86_64", "android_armv7", "android_arm64", "windows_x86", "windows_x86_64")
KINDS = ("observe", "replaceable", "event", "internal")
COLUMNS = ("id", "symbol", "kind") + PLATFORMS + ("args", "result")
OBJECTS = ("ped", "vehicle", "object")
# hook-argument type -> (C type in the wrapper, how it becomes a 32-bit cell, how a cell becomes it again)
TYPES = {
    "i32": ("int32_t", "(uint32_t){v}", "(int32_t){c}"),
    "bool": ("bool", "(uint32_t)({v} ? 1 : 0)", "({c} != 0)"),
    "f32": ("float", "CellFromFloat({v})", "FloatFromCell({c})"),
}
for _object in OBJECTS:
    _cap = _object.capitalize()
    TYPES[_object] = ("void *", f"(uint32_t)game::{_cap}Handle({{v}})", f"game::{_cap}FromHandle((int32_t){{c}})")
HOOK_RE = re.compile(r"[a-z0-9_]+(\.[a-z0-9_]+)*\Z")
SUFFIXES = (".before", ".after", "_before", "_after")


class HookError(Exception):
    pass


def parse_row(row, number):
    if any(row.get(c) is None for c in COLUMNS):
        raise HookError(f"line {number}: expected the columns {','.join(COLUMNS)}")
    hook = {c: row[c].strip() for c in COLUMNS}
    if not HOOK_RE.match(hook["id"]) or hook["id"].endswith(SUFFIXES):
        raise HookError(f"line {number}: hook id {hook['id']!r}: lowercase letters, digits, '_' and '.', not ending "
                        "in before or after")
    if hook["kind"] not in KINDS:
        raise HookError(f"line {number}: kind {hook['kind']!r}: one of {', '.join(KINDS)}")
    for p in PLATFORMS:
        if hook[p] not in ("", "wrap", "patch"):
            raise HookError(f"line {number}: {p} {hook[p]!r}: wrap, patch or empty")
    if hook["kind"] == "replaceable" and "patch" in [hook[p] for p in PLATFORMS]:
        raise HookError(f"line {number}: a replaceable hook needs wrap (a patch only observes)")
    args = []
    for i, arg in enumerate(hook["args"].split()):
        this = arg.startswith("this:")
        kind = arg[5:] if this else arg
        if this and i:
            raise HookError(f"line {number}: this: must come first")
        if kind not in TYPES or (this and kind not in OBJECTS):
            raise HookError(f"line {number}: argument {arg!r} has no conversion (i32, f32, bool, {', '.join(OBJECTS)})")
        args.append(kind)
    if hook["result"] != "void" and hook["result"] not in TYPES:
        raise HookError(f"line {number}: result {hook['result']!r}: void or {', '.join(TYPES)}")
    hook["arg_types"] = args
    hook["enum"] = "Hook_" + hook["id"].replace(".", "_")
    return hook


def read(path):
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    hooks = [parse_row(row, n) for n, row in enumerate(rows, 2)]
    ids = [h["id"] for h in hooks]
    for i in ids:
        if ids.count(i) > 1:
            raise HookError(f"hook {i} is listed twice")
    # a mod's export names write '.' as '_' (hook_<id>_before...): two ids that would share them can't both exist
    exports = {}
    for i in ids:
        other = exports.setdefault(i.replace(".", "_"), i)
        if other != i:
            raise HookError(f"hooks {other} and {i} would have the same export names")
    return hooks


def header(hooks):
    out = ["// Generated by toolkit/gen/genhooks.py from toolkit/hooks.csv: don't edit.", "#pragma once", "",
           "namespace gta_toolkit", "{", "", "enum HookId", "{"]
    out += [f"    {h['enum']}," for h in hooks]
    out += ["    Hook_count,", "};", "", "enum HookKind", "{", "    HookKind_observe,", "    HookKind_replaceable,",
            "    HookKind_event,", "    HookKind_internal,", "};", "",
            "// each hook's id as hooks.csv writes it, and its kind, by HookId",
            "const char *const kHookNames[Hook_count + 1] = {"]
    out += [f'    "{h["id"]}",' for h in hooks]
    out += ["    nullptr,", "};", "const HookKind kHookKinds[Hook_count + 1] = {"]
    out += [f"    HookKind_{h['kind']}," for h in hooks]
    out += ["    HookKind_internal,", "};",
            "// each hook's arguments as WAMR value kinds, one letter each: i (i32, bool, a handle) or f (f32)",
            "const char *const kHookArgs[Hook_count + 1] = {"]
    out += [f'    "{"".join("f" if t == "f32" else "i" for t in h["arg_types"])}",' for h in hooks]
    out += ["    nullptr,", "};", "// each hook's result kind for a replacement: v (none), i or f",
            "const char kHookResults[Hook_count + 1] = {"]
    out += [f"    '{'v' if h['result'] == 'void' else 'f' if h['result'] == 'f32' else 'i'}'," for h in hooks]
    out += ["    'v',", "};", "", "}  // namespace gta_toolkit", ""]
    return "\n".join(out)


def wrapper(hook, mechanism):
    args = hook["arg_types"]
    params = ", ".join(f"{TYPES[a][0]} a{i}" for i, a in enumerate(args))
    names = ", ".join(f"a{i}" for i in range(len(args)))
    result = hook["result"]
    ctype = "void" if result == "void" else TYPES[result][0]
    n = len(args)
    cells = f"    uint32_t cells[{max(n, 1)}] = {{{', '.join(TYPES[a][1].format(v=f'a{i}') for i, a in enumerate(args))}}};"
    hid = hook["enum"]
    sym = hook["symbol"]
    out = [f"// {hook['id']} ({hook['kind']}, {mechanism})"]
    if mechanism == "patch" and hook["kind"] == "event":
        out += [f'extern "C" void toolkit_hook_{hook["id"].replace(".", "_")}({params})', "{", cells,
                f"    hooks::Event({hid}, cells, {n});", "}", ""]
        return out
    if mechanism == "patch":
        out += [f'extern "C" void toolkit_hook_{hook["id"].replace(".", "_")}_before({params})', "{", cells,
                f"    hooks::Before({hid}, cells, {n});", "}",
                f'extern "C" void toolkit_hook_{hook["id"].replace(".", "_")}_after({params})', "{", cells,
                f"    hooks::After({hid}, cells, {n});", "}", ""]
        return out
    out += [f'extern "C" {ctype} __real_{sym}({params});', f'extern "C" {ctype} __wrap_{sym}({params})', "{", cells,
            f"    hooks::Before({hid}, cells, {n});"]
    call = f"__real_{sym}({names})"
    if hook["kind"] == "replaceable":
        out += ["    uint32_t replaced = 0;",
                f"    bool done = hooks::Replace({hid}, cells, {n}, &replaced);"]
        if result == "void":
            out += [f"    if (!done)", f"        {call};"]
        else:
            out += [f"    {ctype} result = done ? {TYPES[result][2].format(c='replaced')} : {call};"]
    elif result == "void":
        out += [f"    {call};"]
    else:
        out += [f"    {ctype} result = {call};"]
    out += [f"    hooks::After({hid}, cells, {n});"]
    if hook["kind"] == "event":
        out += [f"    hooks::Event({hid}, cells, {n});"]
    if result != "void":
        out += ["    return result;"]
    out += ["}", ""]
    return out


def source(hooks, platform):
    out = ["// Generated by toolkit/gen/genhooks.py from toolkit/hooks.csv for " + platform + ": don't edit.",
           '#include "hooks.gen.h"', "", '#include "core/hooks.h"', '#include "api/game.h"', "",
           "#include <stdint.h>", "#include <string.h>", "", "namespace", "{", "",
           "inline uint32_t CellFromFloat(float f)", "{", "    uint32_t c;", "    memcpy(&c, &f, 4);", "    return c;",
           "}", "", "inline float FloatFromCell(uint32_t c)", "{", "    float f;", "    memcpy(&f, &c, 4);",
           "    return f;", "}", "", "}  // namespace", "", "using namespace gta_toolkit;", ""]
    for hook in hooks:
        if hook[platform]:
            out += wrapper(hook, hook[platform])
    return "\n".join(out)


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--platform", required=True, choices=PLATFORMS)
    parser.add_argument("--csv", default="toolkit/hooks.csv")
    parser.add_argument("--out", required=True)
    args = parser.parse_args(argv[1:])
    try:
        hooks = read(args.csv)
    except HookError as e:
        print(f"{args.csv}: {e}", file=sys.stderr)
        return 1
    import os
    os.makedirs(args.out, exist_ok=True)
    files = {
        "hooks.gen.h": header(hooks),
        "hooks.gen.cpp": source(hooks, args.platform),
        "wrapflags": "".join(f"-Wl,--wrap={h['symbol']}\n" for h in hooks if h[args.platform] == "wrap"),
    }
    for name, text in files.items():
        path = os.path.join(args.out, name)
        # unchanged files keep their timestamps, so a rerun doesn't rebuild the game
        try:
            with open(path, encoding="utf-8") as f:
                if f.read() == text:
                    continue
        except FileNotFoundError:
            pass
        with open(path, "w", encoding="utf-8") as f:
            f.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
