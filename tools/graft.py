#!/usr/bin/env python3
"""Give a compiled object its piece's debug info, so a decompiled unit links into the byte-identical library.

    python tools/graft.py compiled.o piece.o out.o

The original's debug info and symbol table are carried over, also for decompiled units (docs/source-layout.md,
decision 4). The output is the compiled object (its code and data sections, their relocations, its symbols) with
its debug sections replaced by the piece's: the piece's DWARF slices and .debug_str, and the unnamed local symbols
pointing into them, first, as every game object of the original has them. Also from the piece: .comment and
.ARM.attributes. Dropped from the compiled object: its debug sections and their relocations and symbols, its FILE
symbol (the original's objects had none: ld named them after their paths) and .note.GNU-stack.

Nothing here checks that the code matches: the build's compare and tools/funcdiff.py do.
"""
import sys

import elfwriter as ew

FROM_PIECE = (".comment", ".ARM.attributes")
DROPPED = (".note.GNU-stack",)


def is_debug(name):
    return name.startswith(".debug")


def graft(compiled, piece, out):
    c_flags, c_secs, c_syms, c_relocs = ew.read_object(compiled)
    p_flags, p_secs, p_syms, _ = ew.read_object(piece)
    w = ew.ObjectWriter(p_flags)

    def keep(sec):
        return sec.index and sec.type not in (ew.SHT_SYMTAB, ew.SHT_STRTAB, ew.SHT_REL) and not is_debug(sec.name) \
            and sec.name not in FROM_PIECE + DROPPED

    # the compiled object's own sections, in its order; then the piece's debug info and the rest
    made, groups = {}, []
    for sec in c_secs:
        if not keep(sec):
            continue
        if sec.type == ew.SHT_GROUP:  # before its members, as the ELF spec wants; filled in below
            words = [int.from_bytes(sec.data[i:i + 4], "little") for i in range(0, len(sec.data), 4)]
            groups.append((w.group_section(None, words[0], [], sec.name), sec, words[1:]))
            continue
        made[sec.index] = w.section(sec.name, sec.type, sec.flags, sec.data, size=sec.size, align=sec.align,
                                    entsize=sec.entsize, info=sec.info)
    for sec in c_secs:  # links between kept sections (SHF_LINK_ORDER unwind tables)
        if sec.index in made and sec.link:
            made[sec.index].link = made[sec.link]
    from_piece = {}
    for sec in p_secs:
        if is_debug(sec.name) or sec.name in FROM_PIECE:
            from_piece[sec.index] = w.section(sec.name, sec.type, sec.flags, sec.data, size=sec.size,
                                              align=sec.align, entsize=sec.entsize)

    # locals: the piece's debug ones, then the compiled object's others; then the compiled object's globals
    syms = {}
    for s in p_syms[1:]:
        if s.bind == ew.STB_LOCAL and s.type != ew.STT_SECTION and s.shndx in from_piece \
                and is_debug(p_secs[s.shndx].name):
            w.symbol(s.name, s.value, s.size, s.type, s.bind, s.other, from_piece[s.shndx])
    for s in c_syms[1:]:
        if s.type == ew.STT_FILE:
            continue
        if s.shndx in (ew.SHN_UNDEF, ew.SHN_ABS, ew.SHN_COMMON):
            sec = s.shndx
        elif s.shndx in made:
            sec = made[s.shndx]
        else:
            continue  # in a debug or dropped section
        if s.type == ew.STT_SECTION:
            syms[s.index] = w.section_symbol(sec)
        else:
            syms[s.index] = w.symbol(s.name, s.value, s.size, s.type, s.bind, s.other, sec)

    # section groups (COMDAT): their signatures and members (relocation sections join when written)
    for group, sec, members in groups:
        group.group = (syms[sec.info], group.group[1], [made[i] for i in members if i in made])

    for target, relocs in c_relocs.items():
        if target not in made:
            continue
        for off, typ, sym in relocs:
            if sym not in syms:
                raise ValueError(f"{compiled}: a relocation in {c_secs[target].name} uses a dropped symbol")
            w.reloc(made[target], off, typ, syms[sym])
    w.write(out)


if __name__ == "__main__":
    if len(sys.argv) != 4:
        sys.exit(__doc__.split("\n\n")[1])
    graft(*sys.argv[1:4])
