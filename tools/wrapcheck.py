#!/usr/bin/env python3
"""Find the calls ld's --wrap would miss: references to a symbol from inside the object that defines it.

    tools/wrapcheck.py --symbol MANGLED [--symbol ...] OBJECT...
    tools/wrapcheck.py --wrapflags FILE OBJECT...      every -Wl,--wrap=<symbol> in FILE (toolkit/gen/genhooks.py's)
    tools/wrapcheck.py --wrapflags FILE @LIST          the objects listed in LIST, one per line

--wrap only redirects references between objects: a call to a function from the object that defines it goes
straight to the original, so a hook there would miss it (the prototype's finding: FrontendIdle's call in Main.cpp),
and so do the copies the compiler inlined into its own object's functions (DoRWStuffEndOfFrame in Main.cpp's Idle and
FrontendIdle), which leave no relocation at all. For each symbol, lists every object that defines it and either has
a relocation against it or, in its debug information, an inlined copy of it (DW_TAG_inlined_subroutine); exits 1 if
there is any, so a game build's link stops before it would wrap only some callers. Such a hook needs a
configure-time patch instead (`patch` in toolkit/hooks.csv). The objects must be built with -g.

Unconfirmed for ARM: an assembler can resolve a call within one section without leaving a relocation; the inline
check doesn't see that either.
"""
import argparse
import sys

from elftools.common.exceptions import DWARFError
from elftools.dwarf.die import DIE
from elftools.elf.elffile import ELFFile
from elftools.elf.relocation import RelocationSection
from elftools.elf.sections import SymbolTableSection


def same_object_refs(path, symbols):
    """{symbol: [section names with relocations against it]} for the symbols path both defines and references."""
    found = {}
    with open(path, "rb") as f:
        elf = ELFFile(f)
        symtab = elf.get_section_by_name(".symtab")
        if not isinstance(symtab, SymbolTableSection):
            return found
        defined = {}
        for index, sym in enumerate(symtab.iter_symbols()):
            if sym.name in symbols and sym["st_shndx"] != "SHN_UNDEF":
                defined[index] = sym.name
        if not defined:
            return found
        for section in elf.iter_sections():
            if not isinstance(section, RelocationSection) or section["sh_link"] != elf.get_section_index(".symtab"):
                continue
            target = elf.get_section(section["sh_info"]).name
            for rel in section.iter_relocations():
                name = defined.get(rel["r_info_sym"])
                if name:
                    found.setdefault(name, set()).add(target)
        try:
            inlined = inlined_copies(elf, set(defined.values()))
        except DWARFError as e:
            # a piece of the original (tools/split.py) carries DWARF that only reads in the whole binary
            print(f"{path}: warning: its DWARF can't be read on its own ({e}); inlined copies not checked",
                  file=sys.stderr)
            inlined = set()
        for name in inlined:
            found.setdefault(name, set()).add("inlined")
    return found


def inlined_copies(elf, names):
    """The names among `names` whose function the object's DWARF has an inlined copy of."""
    if not elf.has_dwarf_info():
        return set()
    dwarf = elf.get_dwarf_info()
    origins = {}  # DIE offset of a function's declaration or abstract instance -> its linkage name
    inlined = []  # the abstract origins of every inlined copy
    for cu in dwarf.iter_CUs():
        for die in cu.iter_DIEs():
            if die.tag == "DW_TAG_subprogram":
                attr = die.attributes.get("DW_AT_linkage_name") or die.attributes.get("DW_AT_MIPS_linkage_name")
                if attr:
                    origins[die.offset] = attr.value.decode()
            elif die.tag == "DW_TAG_inlined_subroutine" and "DW_AT_abstract_origin" in die.attributes:
                inlined.append(die.get_DIE_from_attribute("DW_AT_abstract_origin"))
    found = set()
    for origin in inlined:
        # the abstract instance may carry the name itself, or point at the declaration that does
        seen = 0
        while isinstance(origin, DIE) and origin.offset not in origins and seen < 4:
            nxt = next((a for a in ("DW_AT_specification", "DW_AT_abstract_origin") if a in origin.attributes), None)
            origin = origin.get_DIE_from_attribute(nxt) if nxt else None
            seen += 1
        name = origins.get(origin.offset) if isinstance(origin, DIE) else None
        if name in names:
            found.add(name)
    return found


def main(argv):
    # @FILE: arguments one per line (a game's object list is too long for a command line)
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0], fromfile_prefix_chars="@")
    parser.add_argument("--symbol", action="append", default=[])
    parser.add_argument("--wrapflags")
    parser.add_argument("objects", nargs="+")
    args = parser.parse_args(argv[1:])
    symbols = set(args.symbol)
    if args.wrapflags:
        with open(args.wrapflags) as f:
            for line in f:
                line = line.strip()
                if line.startswith("-Wl,--wrap="):
                    symbols.add(line[len("-Wl,--wrap="):])
    if not symbols:
        return 0
    bad = 0
    for path in args.objects:
        for name, sections in sorted(same_object_refs(path, symbols).items()):
            print(f"{path}: calls {name} from its own object ({', '.join(sorted(sections))}): --wrap misses it")
            bad += 1
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
