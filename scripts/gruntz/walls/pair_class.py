"""gruntz.walls.pair_class - the wall class of many normalized pairs at once.

    every row below 100 --normalized pair, one disassembly an object-->
        {(unit, symbol): referent | inline | cfg | regalloc | none | unavailable}

The ladder is that of `gruntz walls diagnose`, which reads one function and
disassembles for it alone. Here each object is disassembled once and split by
symbol, so `gruntz walls abstractions` can class the whole worklist.
"""

from __future__ import annotations

import re
import subprocess
from pathlib import Path

from gruntz.delink.coffx import Obj
from gruntz.verify.scores import is_eh_band
from gruntz.walls import diagnose as wall_diagnose

_SYMBOL_HEADER = re.compile(r"^[0-9a-fA-F]+ <(.+)>:$")


def object_assemblies(path: Path, function_symbols: set[str]) -> dict[str, str]:
    """Disassemble a normalized object once and split its COMDATs by symbol."""
    result = subprocess.run(
        ["llvm-objdump", "-dr", "--x86-asm-syntax=intel", str(path)],
        capture_output=True, text=True,
    )
    if result.returncode:
        raise OSError(
            f"llvm-objdump failed for {path}: "
            + "\n".join(result.stderr.strip().splitlines()[-8:])
        )
    assemblies: dict[str, list[str]] = {}
    current = None
    for line in result.stdout.splitlines():
        match = _SYMBOL_HEADER.match(line)
        if match:
            name = match.group(1)
            if name in function_symbols:
                current = name
                assemblies.setdefault(current, [line])
            elif not (current is not None and (name.startswith("$") or "+0x" in name)):
                current = None
            continue
        if current is not None:
            assemblies[current].append(line)
    return {name: "\n".join(lines) for name, lines in assemblies.items()}


def assembly_skeleton(
    payload: bytes, relocs: dict, assembly: str, data: set[int],
) -> tuple[bytes, int, int, int, int, str]:
    """Wall-diagnose skeleton using one precomputed whole-object disassembly."""
    masked = bytearray(payload)
    for offset in relocs:
        masked[offset:offset + 4] = b"\0\0\0\0"
    calls = branches = returns = instructions = 0
    retained = []
    origin = 0
    for line in assembly.splitlines():
        symbol = _SYMBOL_HEADER.match(line)
        if symbol:
            origin = int(line.split(None, 1)[0], 16)
            retained.append(line)
            continue
        if ":" not in line or "\t" not in line:
            retained.append(line)
            continue
        address_field, remainder = line.split(":", 1)
        byte_field, _tab, instruction = remainder.partition("\t")
        encoded = byte_field.split()
        if not encoded or any(
            len(value) != 2 or any(char not in "0123456789abcdefABCDEF" for char in value)
            for value in encoded
        ):
            retained.append(line)
            continue
        try:
            address = int(address_field.strip(), 16)
        except ValueError:
            retained.append(line)
            continue
        address -= origin
        if address < 0 or address >= len(payload):
            continue
        body = " ".join(instruction.split())
        retained.append(f"{address:x}:\t{body}")
        if address in data:
            continue
        instructions += 1
        if wall_diagnose._CALL.search(body):
            calls += 1
        elif wall_diagnose._JCC.search(body):
            branches += 1
        elif wall_diagnose._RET.search(body):
            returns += 1
    return bytes(masked), calls, branches, returns, instructions, "\n".join(retained)


def classify_pair(binding, cache: dict, function_symbols: set[str]) -> tuple[str, dict]:
    unit = binding.unit
    if unit not in cache:
        base_path = wall_diagnose.NORM / "base" / f"{unit}.obj"
        target_path = next((
            path for path in (
                wall_diagnose.NORM / "target" / f"{unit}.c.obj",
                wall_diagnose.NORM / "target" / f"{unit}.obj",
            ) if path.is_file()
        ), None)
        if not base_path.is_file() or target_path is None:
            return "unavailable", {"reason": "normalized pair missing"}
        cache[unit] = tuple(
            (Obj(path), object_assemblies(path, function_symbols))
            for path in (base_path, target_path)
        )
    sides = {}
    for tag, (obj, assemblies) in zip(("base", "target"), cache[unit]):
        payload, relocs, size = wall_diagnose._find_function(obj, binding.name)
        if payload is None:
            return "unavailable", {"reason": f"{tag} function missing"}
        assembly = assemblies.get(binding.name)
        if assembly is None:
            return "unavailable", {"reason": f"{tag} disassembly missing"}
        table = wall_diagnose._jump_table_bytes(relocs, binding.name)
        masked, calls, branches, returns, instructions, assembly = \
            assembly_skeleton(payload, relocs, assembly, table)
        sides[tag] = {
            "payload": payload,
            "relocs": relocs,
            "size": size,
            "masked": masked,
            "calls": calls,
            "branches": branches,
            "returns": returns,
            "instructions": instructions,
            "assembly": assembly,
            "referents": wall_diagnose._referents(relocs, payload),
            "call_targets": sorted(
                name for name, _addend in wall_diagnose._call_targets(relocs, assembly)
            ),
        }
    base, target = sides["base"], sides["target"]
    if base["masked"] == target["masked"] and base["referents"] != target["referents"]:
        classification = "referent"
    elif base["call_targets"] != target["call_targets"]:
        classification = "inline"
    elif (base["branches"], base["returns"]) != (
        target["branches"], target["returns"]
    ):
        classification = "cfg"
    elif base["masked"] != target["masked"]:
        classification = "regalloc"
    else:
        classification = "none"
    return classification, {
        side: {
            key: value for key, value in metrics.items()
            if key not in {"payload", "relocs", "masked", "assembly"}
        }
        for side, metrics in sides.items()
    }


def classes(rows: list[dict]) -> dict[tuple[str, str], str]:
    """{(unit, symbol): class} for rows of `walls inventory`. EH funclets and
    rows without an address have no class of their own and are left out."""
    from gruntz.model import resolve
    bindings = {(b.unit, b.name): b for b in resolve().functions if b.name}
    symbols: dict[str, set[str]] = {}
    for unit, name in bindings:
        symbols.setdefault(unit, set()).add(name)
    out, cache, active = {}, {}, None
    for row in sorted(rows, key=lambda r: r["unit"]):
        key = (row["unit"], row["symbol"])
        if key not in bindings or not row["rva"] or is_eh_band(row["symbol"]):
            continue
        if row["unit"] != active:
            cache.clear()                  # one unit's disassembly at a time
            active = row["unit"]
        out[key] = classify_pair(bindings[key], cache, symbols[row["unit"]])[0]
    return out
