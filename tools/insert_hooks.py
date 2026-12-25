"""Put Kazooie's hooks and instruction patches from banjotooie.us.toml into the committed RecompiledFuncs.

Regenerating everything needs the ROM and the symbol map, and undoes the fixes
made by hand since. This adds only what is missing, in the place
where N64Recomp writes them: after any label, just before the instruction. It is
safe to run again. A hook whose text has changed replaces the old one.

    python tools/insert_hooks.py [--check]
"""
import pathlib
import re
import sys
import tomllib

ROOT = pathlib.Path(__file__).resolve().parent.parent


REGISTERS = ("zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 "
             "s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra").split()
# The instruction patches made for Kazooie; the others are already in place.
KAZOOIE_INSTRUCTIONS = {0x800DC004, 0x800DBEC0, 0x8001A3BC, 0x8001A3CC}


def translate(word: int) -> tuple[str, str]:
    """An addiu or ori as N64Recomp writes it: its comment and its C."""
    op, rs, rt, value = word >> 26, word >> 21 & 31, word >> 16 & 31, word & 0xFFFF
    source = f"ctx->r{rs}" if rs else "0"
    names = f"${REGISTERS[rt]}, ${REGISTERS[rs]}, 0x{value:X}"
    if op == 9 and value < 0x8000:
        return f"addiu       {names}", f"ctx->r{rt} = ADD32({source}, 0X{value:X});"
    if op == 13:
        return f"ori         {names}", f"ctx->r{rt} = {source} | 0X{value:X};"
    raise ValueError(f"cannot translate 0x{word:08X}")


def main() -> int:
    check = "--check" in sys.argv[1:]
    config = tomllib.loads((ROOT / "banjotooie.us.toml").read_text(encoding="utf-8"))
    hooks = [h for h in config["patches"]["hook"] if "before_vram" in h]
    files = {p: p.read_bytes().decode("utf-8").replace("\r\n", "\n").split("\n")
             for p in sorted((ROOT / "RecompiledFuncs").glob("funcs_*.c"))}
    where = {}
    for path, lines in files.items():
        for number, line in enumerate(lines):
            if line.startswith("RECOMP_FUNC void "):
                where[line[17:line.index("(")]] = path

    changed = set()
    problems = 0
    for hook in hooks:
        name, text = hook["func"], hook["text"].strip()
        if not text.startswith(("tooie_kz_", "if (tooie_kz_",
                                "tooie_kazooie_", "if (tooie_kazooie_",
                                "if (ctx->r5 == 0x91 && tooie_kz_")):
            continue  # Only Kazooie's hooks: the others are already in place.
        path = where.get(name)
        if path is None:
            print(f"{name}: not found")
            problems += 1
            continue
        lines = files[path]
        start = next(i for i, l in enumerate(lines)
                     if l.startswith(f"RECOMP_FUNC void {name}("))
        end = next(i for i in range(start, len(lines)) if lines[i].startswith(";}"))
        mark = f"// 0x{hook['before_vram']:08X}:"
        found = [i for i in range(start, end) if lines[i].strip().startswith(mark)]
        # A branch's delay slot is written twice, and a hook there would run in
        # the wrong place, so only instructions that appear once are allowed.
        if len(found) != 1 or not re.match(r"    //", lines[found[0]]):
            print(f"{name}: 0x{hook['before_vram']:08X} is not a place for a hook")
            problems += 1
            continue
        at = found[0]
        wanted = "    " + text
        before = lines[at - 1]
        if before == wanted:
            continue
        old = re.match(r"    (if \((ctx->r5 == 0x91 && )?)?tooie_\w+\(", before)
        if old:
            lines[at - 1] = wanted
        else:
            lines.insert(at, wanted)
        changed.add(path)
        print(f"{name}: {'replaced' if old else 'added'}")

    for patch in config["patches"]["instruction"]:
        if patch["vram"] not in KAZOOIE_INSTRUCTIONS:
            continue
        path = where[patch["func"]]
        lines = files[path]
        start = next(i for i, l in enumerate(lines)
                     if l.startswith(f"RECOMP_FUNC void {patch['func']}("))
        end = next(i for i in range(start, len(lines)) if lines[i].startswith(";}"))
        mark = f"// 0x{patch['vram']:08X}: "
        comment, code = translate(patch["value"])
        found = [i for i in range(start, end) if lines[i].strip().startswith(mark)]
        if not found:
            print(f"{patch['func']}: 0x{patch['vram']:08X} not found")
            problems += 1
        for i in found:
            indent = lines[i][:len(lines[i]) - len(lines[i].lstrip())]
            wanted = [indent + mark + comment, indent + code]
            if lines[i:i + 2] != wanted:
                lines[i:i + 2] = wanted
                changed.add(path)
                print(f"{patch['func']}: 0x{patch['vram']:08X} patched")

    if check:
        return 1 if problems or changed else 0
    for path in changed:
        raw = path.read_bytes()
        newline = "\r\n" if b"\r\n" in raw else "\n"
        path.write_bytes(newline.join(files[path]).encode("utf-8"))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
