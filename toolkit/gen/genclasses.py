#!/usr/bin/env python3
"""Generate the game classes' interface from toolkit/api/classes.csv (research R17; contracts/mod-abi.md "Game
classes, through handles").

    genclasses.py [--csv toolkit/api/classes.csv] --out build/toolkit [--sdk toolkit/sdk]

writes into OUT:
    classes.gen.h            the accessors: one function per row doing the game work (gta_toolkit::classes)
    classes.natives.gen.cpp  the imports mods call: resolve the handle (-1), check the pointers (-2), call the
                             accessor, convert the result; and their WAMR table (ClassImports)
    classes.game.gen.cpp     the accessors from the rows' `call`, compiled into the game with src/'s headers
                             (toolkit/game/classes_game.h); the host test program has its own (toolkit/host/)
    classes-api.md           the reference table, for docs/modding-api.md
and with --sdk into SDK: gta_classes.h (the C declarations, gta_<Class>_<member>) and gta_mod.hpp (a C++ class per
handle kind, gta::CPed, gta::CVehicle, gta::CObject, with its members as methods).

classes.csv's columns:
    class    the game class (src/'s name); CPed, CVehicle or CObject take a handle of that kind as their first
             argument. A member a pool class inherits (CPlaceable::GetPosition) is listed under each pool class
             that uses it, since a handle names an object in one pool. Any other class (CPlayerInfo) or none
             (a free function) takes no handle.
    member   the member or function, as src/ and the DWARF name it
    kind     get, set (a field: imported as <Class>::<member>.get / .set), method, function
    args     the arguments after the handle, space-separated: i32, f32, bool, ped, vehicle, object
    result   void (the import returns a status), i32, f32, bool, ped, vehicle, object (a handle), vec3 (written to an
             out-pointer of three f32s the import takes last; the import returns a status)
    check    a C++ condition on $self and $1..$n the accessor tests first: false gives -2, or the code given as
             "-3: condition"
    call     the C++ expression doing the work, on $self (typed) and $1..$n
    version  the interface version the row joined
"""
import argparse
import csv
import os
import re
import sys

POOLS = {"CPed": "ped", "CVehicle": "vehicle", "CObject": "object"}
HANDLE_TYPES = {"ped": "CPed", "vehicle": "CVehicle", "object": "CObject"}
ARG_TYPES = ("i32", "f32", "bool", "ped", "vehicle", "object")
RESULTS = ARG_TYPES + ("void", "vec3")
KINDS = ("get", "set", "method", "function")
COLUMNS = ("class", "member", "kind", "args", "result", "check", "call", "version")
CTYPE = {"i32": "int32_t", "f32": "float", "bool": "bool"}
NAME_RE = re.compile(r"[A-Za-z_][A-Za-z0-9_]*\Z")


class ClassError(Exception):
    pass


def parse(path):
    with open(path, newline="", encoding="utf-8") as f:
        rows = list(csv.DictReader(f))
    out, seen = [], set()
    for number, row in enumerate(rows, 2):
        if any(row.get(c) is None for c in COLUMNS):
            raise ClassError(f"line {number}: expected the columns {','.join(COLUMNS)}")
        r = {c: row[c].strip() for c in COLUMNS}
        if r["class"] and not NAME_RE.match(r["class"]) or not NAME_RE.match(r["member"]):
            raise ClassError(f"line {number}: class and member must be C++ names")
        if r["kind"] not in KINDS:
            raise ClassError(f"line {number}: kind {r['kind']!r}: one of {', '.join(KINDS)}")
        if r["kind"] == "function" and r["class"] in POOLS:
            raise ClassError(f"line {number}: a function of {r['class']} takes no handle: use method")
        if r["kind"] in ("get", "set", "method") and not r["class"]:
            raise ClassError(f"line {number}: a {r['kind']} needs a class")
        args = r["args"].split()
        for a in args:
            if a not in ARG_TYPES:
                raise ClassError(f"line {number}: argument {a!r} has no conversion ({', '.join(ARG_TYPES)})")
        if r["result"] not in RESULTS:
            raise ClassError(f"line {number}: result {r['result']!r}: one of {', '.join(RESULTS)}")
        if r["kind"] == "get" and (args or r["result"] in ("void",)):
            raise ClassError(f"line {number}: a get takes no arguments and has a result")
        if r["kind"] == "set" and (len(args) != 1 or r["result"] != "void"):
            raise ClassError(f"line {number}: a set takes one argument and returns a status (void)")
        if not r["call"]:
            raise ClassError(f"line {number}: no call")
        code = -2
        check = r["check"]
        m = re.match(r"(-\d+):\s*(.*)\Z", check)
        if m:
            code, check = int(m.group(1)), m.group(2)
        r["check_code"], r["check_expr"] = code, check
        r["arg_types"] = args
        r["self"] = POOLS.get(r["class"])
        suffix = f".{r['kind']}" if r["kind"] in ("get", "set") else ""
        r["import"] = (f"{r['class']}::" if r["class"] else "") + r["member"] + suffix
        r["cname"] = "gta_" + (f"{r['class']}_" if r["class"] else "") + r["member"] + \
            (f"_{r['kind']}" if r["kind"] in ("get", "set") else "")
        r["accessor"] = "Access_" + r["cname"][4:]
        if r["import"] in seen:
            raise ClassError(f"line {number}: {r['import']} is listed twice")
        seen.add(r["import"])
        out.append(r)
    return out


def accessor_params(r, game):
    """The accessor's parameter list: self, the arguments, the result's out-pointer."""
    params = []
    if r["self"]:
        params.append("void *selfObject")
    for i, a in enumerate(r["arg_types"], 1):
        params.append(f"{'void *' if a in HANDLE_TYPES else CTYPE[a] + ' '}arg{i}")
    res = r["result"]
    if res == "vec3":
        params.append("float *out")
    elif res in HANDLE_TYPES:
        params.append("void **out")
    elif res != "void":
        params.append(f"{CTYPE[res]} *out")
    return ", ".join(params)


def header(rows):
    out = ["// Generated by toolkit/gen/genclasses.py from toolkit/api/classes.csv: don't edit.",
           "// The accessors: each does one row's game work, returns 0, or -2 / -3 when the row's check fails.",
           "#pragma once", "", "#include <stdint.h>", "",
           "namespace gta_toolkit", "{", "namespace classes", "{", ""]
    for r in rows:
        out.append(f"int32_t {r['accessor']}({accessor_params(r, False)});")
    out += ["", "}  // namespace classes", "}  // namespace gta_toolkit", ""]
    return "\n".join(out)


def game_source(rows):
    out = ["// Generated by toolkit/gen/genclasses.py from toolkit/api/classes.csv: don't edit.",
           '#include "classes.gen.h"', "", '#include "game/classes_game.h"', "",
           "namespace gta_toolkit", "{", "namespace classes", "{", ""]
    for r in rows:
        body = []
        if r["self"]:
            body.append(f"    {r['class']} *self = ({r['class']} *)selfObject;")
        subs = {"$self": "self"}
        for i, a in enumerate(r["arg_types"], 1):
            if a in HANDLE_TYPES:
                body.append(f"    {HANDLE_TYPES[a]} *a{i} = ({HANDLE_TYPES[a]} *)arg{i};")
            else:
                body.append(f"    {CTYPE[a]} a{i} = arg{i};")
            subs[f"${i}"] = f"a{i}"

        def fill(text):
            for k in sorted(subs, key=len, reverse=True):
                text = text.replace(k, subs[k])
            return text

        if r["check_expr"]:
            body.append(f"    if (!({fill(r['check_expr'])}))")
            body.append(f"        return {r['check_code']};")
        call, res = fill(r["call"]), r["result"]
        if res == "void":
            body.append(f"    {call};")
        elif res == "vec3":
            body += [f"    const CVector &v = {call};", "    out[0] = v.x;", "    out[1] = v.y;", "    out[2] = v.z;"]
        elif res in HANDLE_TYPES:
            body.append(f"    *out = (void *)({call});")
        else:
            body.append(f"    *out = ({CTYPE[res]})({call});")
        body.append("    return 0;")
        out += [f"int32_t {r['accessor']}({accessor_params(r, True)})", "{"] + body + ["}", ""]
    out += ["}  // namespace classes", "}  // namespace gta_toolkit", ""]
    return "\n".join(out)


def wamr_sig(r):
    params = "i" if r["self"] else ""
    params += "".join("f" if a == "f32" else "i" for a in r["arg_types"])
    res = r["result"]
    if res == "vec3":
        params += "i"
        result = "i"
    elif res == "f32":
        result = "f"
    else:
        result = "i"
    return f"({params}){result}"


def natives_source(rows):
    out = ["// Generated by toolkit/gen/genclasses.py from toolkit/api/classes.csv: don't edit.",
           '#include "classes.gen.h"', "", '#include "api/game.h"', '#include "api/registry.h"', "",
           "// the imports' WAMR table, for the registry (toolkit/api/registry.cpp)",
           "namespace gta_toolkit", "{", "namespace classes", "{", "NativeSymbol *ClassImports(uint32_t *count);",
           "}", "}", "",
           "#include <math.h>", "#include <string.h>", "", "namespace gta_toolkit", "{", "namespace classes", "{",
           "", "namespace", "{", ""]
    resolve = {"ped": "game::PedFromHandle", "vehicle": "game::VehicleFromHandle", "object": "game::ObjectFromHandle"}
    handle = {"ped": "game::PedHandle", "vehicle": "game::VehicleHandle", "object": "game::ObjectHandle"}
    for r in rows:
        params = ["wasm_exec_env_t execEnv"]
        if r["self"]:
            params.append("int32_t self")
        for i, a in enumerate(r["arg_types"], 1):
            params.append(f"{'float' if a == 'f32' else 'int32_t'} arg{i}")
        res = r["result"]
        if res == "vec3":
            params.append("uint32_t out")
        rtype = "float" if res == "f32" else "int32_t"
        fail = "-1.0f" if res == "f32" else "-1"
        body = []
        call_args = []
        if r["self"]:
            body += [f"    void *selfObject = {resolve[r['self']]}(self);", "    if (!selfObject)",
                     f"        return {fail};"]
            call_args.append("selfObject")
        for i, a in enumerate(r["arg_types"], 1):
            if a in HANDLE_TYPES:
                body += [f"    void *object{i} = {resolve[a]}(arg{i});", f"    if (!object{i})",
                         f"        return {fail};"]
                call_args.append(f"object{i}")
            elif a == "f32":
                body += [f"    if (!isfinite(arg{i}))", "        return " + ("-2.0f" if res == "f32" else "-2") + ";"]
                call_args.append(f"arg{i}")
            elif a == "bool":
                call_args.append(f"arg{i} != 0")
            else:
                call_args.append(f"arg{i}")
        if res == "vec3":
            body += ["    float *dest = (float *)ModRange(execEnv, out, 12);", "    if (!dest)", "        return -2;",
                     "    float value[3];"]
            call_args.append("value")
        elif res in HANDLE_TYPES:
            body.append("    void *value = nullptr;")
            call_args.append("&value")
        elif res != "void":
            body.append(f"    {CTYPE[res]} value = 0;")
            call_args.append("&value")
        body.append(f"    int32_t status = {r['accessor']}({', '.join(call_args)});")
        if res == "void":
            body.append("    return status;")
        else:
            body += ["    if (status)", f"        return ({rtype})status;"]
            if res == "vec3":
                body += ["    memcpy(dest, value, sizeof(value));", "    return 0;"]
            elif res in HANDLE_TYPES:
                body.append(f"    return value ? {handle[res]}(value) : -1;")
            elif res == "bool":
                body.append("    return value ? 1 : 0;")
            else:
                body.append("    return value;")
        out += [f"{rtype} Native_{r['accessor']}({', '.join(params)})", "{"] + body + ["}", ""]
    out += ["// the import name and WAMR signature of each row", "NativeSymbol g_classImports[] = {"]
    for r in rows:
        out.append(f'    {{"{r["import"]}", (void *)Native_{r["accessor"]}, "{wamr_sig(r)}", nullptr}},')
    out += ["};", "", "}  // namespace", "", "NativeSymbol *ClassImports(uint32_t *count)", "{",
            "    *count = sizeof(g_classImports) / sizeof(g_classImports[0]);", "    return g_classImports;", "}", "",
            "}  // namespace classes", "}  // namespace gta_toolkit", ""]
    return "\n".join(out)


def c_decl(r):
    params = []
    if r["self"]:
        params.append("gta_handle_t self")
    for i, a in enumerate(r["arg_types"], 1):
        params.append(f"{'float' if a == 'f32' else 'gta_handle_t' if a in HANDLE_TYPES else 'int32_t'} a{i}")
    if r["result"] == "vec3":
        params.append("float out[3]")
    res = r["result"]
    rtype = "float" if res == "f32" else "gta_handle_t" if res in HANDLE_TYPES else "int32_t"
    return rtype, ", ".join(params) or "void"


def sdk_header(rows):
    out = ["/* Generated by toolkit/gen/genclasses.py from toolkit/api/classes.csv: don't edit. Included by gta_mod.h.",
           " *", " * The game classes' members mods can use, through handles (contracts/mod-abi.md \"Game classes, through",
           " * handles\"). A getter returns -1 (-1.0f for a float) for an invalid handle; a setter, a vec3 getter and a",
           " * function without a value return 0, -1 (invalid handle), -2 (bad argument) or -3 (not permitted). */",
           "#ifndef GTA_CLASSES_H", "#define GTA_CLASSES_H", ""]
    for r in rows:
        rtype, params = c_decl(r)
        what = {"get": "reads", "set": "writes", "method": "calls", "function": "calls"}[r["kind"]]
        out.append(f"/* {what} {r['import'].replace('.get', '').replace('.set', '')} (interface {r['version']}) */")
        # the import names have :: and ., so they're given as strings
        out.append(f'GTA_IMPORT_NAMED("{r["import"]}") {rtype} {r["cname"]}({params});')
    out += ["", "#endif", ""]
    return "\n".join(out)


def sdk_cpp(rows):
    out = ["// Generated by toolkit/gen/genclasses.py from toolkit/api/classes.csv: don't edit.",
           "// C++ classes over the handles: gta::CPed(handle).m_nHealth_get(), ... (each member's C function, gta_classes.h).",
           "#pragma once", "", '#include "gta_mod.h"', "", "namespace gta", "{", ""]
    for cls in POOLS:
        members = [r for r in rows if r["class"] == cls]
        out += [f"class {cls}", "{", "public:", f"    explicit {cls}(gta_handle_t handle = GTA_NO_HANDLE) : handle_(handle) {{}}",
                "    gta_handle_t handle() const { return handle_; }", "    bool valid() const { return handle_ >= 0; }"]
        for r in members:
            rtype, _ = c_decl(r)
            params, args = [], ["handle_"]
            for i, a in enumerate(r["arg_types"], 1):
                params.append(f"{'float' if a == 'f32' else 'gta_handle_t' if a in HANDLE_TYPES else 'int32_t'} a{i}")
                args.append(f"a{i}")
            if r["result"] == "vec3":
                params.append("float out[3]")
                args.append("out")
            name = r["member"] + (f"_{r['kind']}" if r["kind"] in ("get", "set") else "")
            out.append(f"    {rtype} {name}({', '.join(params)}) const {{ return {r['cname']}({', '.join(args)}); }}")
        out += ["", "private:", "    gta_handle_t handle_;", "};", ""]
    out += ["}  // namespace gta", ""]
    return "\n".join(out)


def api_table(rows):
    out = ["| Import | C function | Arguments | Result | Check | Version |", "|---|---|---|---|---|---|"]
    for r in rows:
        args = (["handle"] if r["self"] else []) + r["arg_types"] + (["vec3 out"] if r["result"] == "vec3" else [])
        res = "status" if r["result"] in ("void", "vec3") else r["result"]
        out.append(f"| `{r['import']}` | `{r['cname']}` | {', '.join(args) or '-'} | {res} | "
                   f"{('`' + r['check'].replace('|', '\\|') + '`') if r['check'] else '-'} | {r['version']} |")
    return "\n".join(out) + "\n"


def write(path, text):
    try:
        with open(path, encoding="utf-8") as f:
            if f.read() == text:
                return
    except FileNotFoundError:
        pass
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--csv", default="toolkit/api/classes.csv")
    parser.add_argument("--out", required=True)
    parser.add_argument("--sdk")
    args = parser.parse_args(argv[1:])
    try:
        rows = parse(args.csv)
    except ClassError as e:
        print(f"{args.csv}: {e}", file=sys.stderr)
        return 1
    os.makedirs(args.out, exist_ok=True)
    write(os.path.join(args.out, "classes.gen.h"), header(rows))
    write(os.path.join(args.out, "classes.natives.gen.cpp"), natives_source(rows))
    write(os.path.join(args.out, "classes.game.gen.cpp"), game_source(rows))
    write(os.path.join(args.out, "classes-api.md"), api_table(rows))
    if args.sdk:
        write(os.path.join(args.sdk, "gta_classes.h"), sdk_header(rows))
        write(os.path.join(args.sdk, "gta_mod.hpp"), sdk_cpp(rows))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
