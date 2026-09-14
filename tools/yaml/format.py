#!/usr/bin/env python3
"""
Format data YAML: ruamel round-trip to normalize structure (2-space indent,
single quotes, flow spacing), then a text pass to align
value/comment columns per contiguous block.

Usage: python3 tools/yaml/format.py [paths...] [--check]
       python3 tools/yaml/format.py --stdin < in.yaml > out.yaml
  paths   : files or directories to format (default: data/)
  --check : only check formatting, do not modify files (exit 1 if any differ)
  --stdin : format stdin to stdout, for editor integration

Requires ruamel.yaml and pyyaml (tools/requirements.txt); CI runs --check.
"""

import difflib
import os
import re
import sys
from collections import namedtuple
from concurrent.futures import ProcessPoolExecutor
from io import StringIO
from pathlib import Path

NUMBER = re.compile(r"-?\d+(\.\d+)?$")
NUMBER_ROW = re.compile(r"\[-?\d+(\.\d+)?(, -?\d+(\.\d+)?)*\]$")

REEXEC_GUARD = "LSB_FORMAT_YAML_REEXEC"


def cmake_python():
    """
    Interpreter CMake configured for the build (from CMakeCache.txt), or None.
    The build installs tools/requirements.txt into it, so it is a good fallback
    when an editor launches a python that lacks the deps.
    """
    root = Path(__file__).resolve().parents[2]
    globs = (
        "build*/CMakeCache.txt",
        "build*/*/CMakeCache.txt",
        "cmake-*/CMakeCache.txt",
        "out/*/CMakeCache.txt",
    )
    caches = sorted(
        (c for g in globs for c in root.glob(g)),
        key=lambda p: p.stat().st_mtime,
        reverse=True,
    )
    for cache in caches:
        try:
            for line in cache.read_text(encoding="utf-8", errors="ignore").splitlines():
                if "Python_EXECUTABLE:" in line and "=" in line:
                    path = line.split("=", 1)[1].strip()
                    if path and "NOTFOUND" not in path and Path(path).is_file():
                        return path
        except OSError:
            continue
    return None


try:
    import yaml as pyyaml
    from ruamel.yaml import YAML
    from ruamel.yaml.emitter import Emitter
    from ruamel.yaml.representer import RoundTripRepresenter
except ImportError as exc:
    # Retry through the build's interpreter, which has the deps installed.
    build_python = None if os.environ.get(REEXEC_GUARD) else cmake_python()
    if build_python and Path(build_python).resolve() != Path(sys.executable).resolve():
        os.environ[REEXEC_GUARD] = "1"
        os.execv(
            build_python, [build_python, str(Path(__file__).resolve()), *sys.argv[1:]]
        )
    if "--stdin" in sys.argv[1:]:  # echo back so an editor never blanks the buffer
        sys.stdout.buffer.write(sys.stdin.buffer.read())
    sys.stderr.write(
        f"format: missing dependency ({exc}) for interpreter {sys.executable}\n"
        f"  run: {sys.executable} -m pip install -r tools/requirements.txt\n"
    )
    raise SystemExit(1)


class FormatError(Exception):
    """A file could not be safely formatted; reported per-file, never fatal."""


def represent_none(dumper, _data):
    """Emit `null` spelled out; a bare key is not read back as a deletion."""
    return dumper.represent_scalar("tag:yaml.org,2002:null", "null")


NUMBER_THEN_TEXT = re.compile(r"[+-]?(?:0[xX][0-9A-Fa-f_]+|0[bB][01_]+|0[oO][0-7_]+|(?:[0-9][0-9_]*(?:\.[0-9_]*)?|\.[0-9][0-9_]*)(?:[eE][+-]?[0-9]+)?)[,\s]")


def represent_str(dumper, data):
    """Keep quotes on a string that starts with a number then a comma or a space; glaze's generic reader rejects it plain."""
    if NUMBER_THEN_TEXT.match(data):
        style = '"' if "'" in data else "'"
        return dumper.represent_scalar("tag:yaml.org,2002:str", data, style=style)
    return RoundTripRepresenter.represent_str(dumper, data)


class FlowQuestionMarkEmitter(Emitter):
    """Keep quotes on a string that starts with `?` inside a flow collection; pyyaml rejects it plain."""

    def choose_scalar_style(self):
        style = super().choose_scalar_style()
        if style == "" and self.flow_level and self.event.value.startswith("?"):
            return "'"
        return style


def normalize(text):
    ruamel = YAML()
    ruamel.Emitter = FlowQuestionMarkEmitter
    ruamel.indent(mapping=2, sequence=4, offset=2)
    ruamel.width = 4096  # never wrap
    ruamel.preserve_quotes = False  # normalize quote style
    ruamel.representer.add_representer(type(None), represent_none)
    ruamel.representer.add_representer(str, represent_str)
    data = ruamel.load(text)
    buf = StringIO()
    ruamel.dump(data, buf)
    return buf.getvalue()


def split_comment(text):
    """Split a line body into (code, comment) honoring quotes; comment keeps '#'."""
    in_single = in_double = False
    for i, ch in enumerate(text):
        if ch == "'" and not in_double:
            in_single = not in_single
        elif ch == '"' and not in_single:
            in_double = not in_double
        elif (
                ch == "#"
                and not (in_single or in_double)
                and (i == 0 or text[i - 1].isspace())
        ):
            return text[:i].rstrip(), text[i:]
    return text.rstrip(), None


KV = namedtuple("KV", "keycol has_dash key value comment")


def parse_kv(line):
    """
    Return a KV for a scalar `key: value` line (optionally a `- key: value`
    sequence item), else None so the line breaks the current alignment run.
    """
    stripped = line.lstrip(" ")
    keycol = len(line) - len(stripped)
    has_dash = stripped.startswith("- ")
    if has_dash:
        stripped = stripped[2:]
        keycol += 2
    if not stripped or stripped.startswith("#"):
        return None
    code, comment = split_comment(stripped)
    sep = code.find(": ")  # -1 for a block opener `key:` or non-mapping line
    key, value = code[:sep], code[sep + 2:].strip()
    if sep == -1 or not key or not value or ":" in key:
        return None
    return KV(keycol, has_dash, key, value, comment)


def flow_cells(value):
    """Ordered (key, value) pairs of a flat flow mapping, or None if it is anything else."""
    if not (value.startswith("{") and value.endswith("}")):
        return None
    body = value[1:-1].strip()
    if not body or any(ch in body for ch in "{}[]'\"#"):
        return None
    cells = []
    for part in body.split(", "):
        key, sep, cell = part.partition(": ")
        if not sep or not key or not cell or ":" in key:
            return None
        cells.append((key, cell))
    return cells


def align_flow(values):
    """Pad a run of flow mappings that share a key set so their cells line up."""
    rows = [flow_cells(value) for value in values]
    if len(rows) < 2 or not all(rows):
        return None
    if len({tuple(key for key, _ in row) for row in rows}) != 1:
        return None

    widths = [max(len(row[column][1]) for row in rows) for column in range(len(rows[0]))]

    padded = []
    for row in rows:
        cells = [f"{key}: " + cell.rjust(width) for (key, cell), width in zip(row, widths)]
        padded.append("{" + ", ".join(cells) + "}")
    return padded


def align_rows(run):
    """Pad equal-length number lists under integer keys so their columns line up."""
    if len(run) < 2 or not all(entry.key.isdigit() and NUMBER_ROW.match(entry.value) for entry in run):
        return None

    rows = [entry.value[1:-1].split(", ") for entry in run]
    if len({len(row) for row in rows}) != 1:
        return None

    widths = [max(len(cell) for cell in column) for column in zip(*rows)]
    return ["[" + ", ".join(cell.rjust(width) for cell, width in zip(row, widths)) + "]" for row in rows]


def align(text):
    out = []
    run = []  # a run of KVs sharing a keycol, aligned together

    def flush():
        if not run:
            return
        key_width = max(len(entry.key) for entry in run)
        flow = align_flow([entry.value for entry in run]) or align_rows(run)
        if flow:
            run[:] = [entry._replace(value=value) for entry, value in zip(run, flow)]
        has_comment = any(entry.comment for entry in run)
        # Align numbers against the right
        numeric = all(NUMBER.match(entry.value) for entry in run)
        value_width = max(len(entry.value) for entry in run) if has_comment or numeric else 0
        for entry in run:
            indent = (
                " " * (entry.keycol - 2) + "- "
                if entry.has_dash
                else " " * entry.keycol
            )
            out_line = (
                    indent
                    + (entry.key + ": ").ljust(key_width + 2)
                    + (entry.value.rjust(value_width) if numeric else entry.value.ljust(value_width))
            )
            if entry.comment:
                out_line += " " + entry.comment
            out.append(out_line.rstrip())
        run.clear()

    block_indent = None  # set while inside a `|` / `>` block scalar body
    prev_blank = False
    for line in text.split("\n"):
        stripped = line.lstrip(" ")
        lead = len(line) - len(stripped)
        if block_indent is not None:
            if stripped == "" or lead > block_indent:
                out.append(line)  # block body is kept verbatim
                prev_blank = False
                continue
            block_indent = None
        if stripped == "":
            flush()
            if not prev_blank:  # at most one blank line in a row
                out.append("")
            prev_blank = True
            continue
        prev_blank = False
        kv = parse_kv(line)
        if kv is None:
            flush()
            out.append(line)
            continue
        if run and run[0].keycol != kv.keycol:
            flush()
        run.append(kv)
        if kv.value[0] in "|>":  # value opens a block scalar
            flush()
            block_indent = lead
    flush()
    return "\n".join(out)


def parse_docs(text, what):
    try:
        return list(pyyaml.load_all(text, Loader=getattr(pyyaml, "CSafeLoader", pyyaml.SafeLoader)))
    except pyyaml.YAMLError as exc:
        raise FormatError(f"{what}: {exc}") from exc


def format_text(text):
    before = parse_docs(text, "invalid YAML")
    if len(before) > 1:
        raise FormatError("multi-document files (`---`) are not supported")
    if all(doc is None for doc in before):
        return text  # empty or comment-only
    result = align(normalize(text))
    after = parse_docs(result, "formatting produced invalid YAML")
    if before != after:
        raise FormatError("formatting altered document semantics")
    return result


def iter_yaml(paths):
    for raw in paths:
        path = Path(raw)
        yield from sorted(path.rglob("*.yaml")) if path.is_dir() else [path]


def format_stdin():
    # Raw byte I/O: keeps LF from becoming CRLF under Windows text mode, and on
    # failure echoes the input back rather than emitting nothing.
    text = sys.stdin.buffer.read().decode("utf-8")
    try:
        out = format_text(text)
        code = 0
    except FormatError as exc:
        sys.stderr.write(f"format: {exc}\n")
        out = text
        code = 1
    sys.stdout.buffer.write(out.encode("utf-8"))
    return code


Result = namedtuple("Result", "path error diff")


def format_one(job):
    """
    Format one file in a worker: reading, formatting and writing all happen here.
    """
    path_text, check = job
    path = Path(path_text)
    try:
        original = path.read_text(encoding="utf-8")
        result = format_text(original)
    except FileNotFoundError:
        return Result(path_text, None, None)  # deleted/renamed in a changed-files list
    except (OSError, FormatError) as exc:
        return Result(path_text, str(exc), None)

    if result == original:
        return Result(path_text, None, None)

    if check:
        return Result(path_text, None, "".join(difflib.unified_diff(
            original.splitlines(keepends=True),
            result.splitlines(keepends=True),
            fromfile=path_text,
            tofile=f"{path_text} (formatted)",
        )))

    try:
        path.write_text(result, encoding="utf-8", newline="\n")
    except OSError as exc:
        return Result(path_text, str(exc), None)

    return Result(path_text, None, "")


def main(argv):
    if "--stdin" in argv:
        return format_stdin()
    check = "--check" in argv
    paths = [a for a in argv if a != "--check"] or ["data"]
    jobs = [(str(path), check) for path in iter_yaml(paths)]
    if not jobs:
        return 0

    # Default to half CPUs as workers.
    workers = min(len(jobs), max(1, (os.cpu_count() or 2) // 2))
    with ProcessPoolExecutor(max_workers=workers) as pool:
        results = list(pool.map(format_one, jobs))

    changed, errors = [], []
    for result in results:
        if result.error:
            print(f"{result.path}: {result.error} -- skipped", file=sys.stderr)
            errors.append(result.path)
        elif result.diff is not None:
            changed.append(result.path)
            if check:
                sys.stdout.write(result.diff)
            else:
                print(f"formatted {result.path}")

    if check and changed:
        print(
            f"\n{len(changed)} file(s) need formatting. Run: python tools/yaml/format.py"
        )
    return 1 if errors or (check and changed) else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
