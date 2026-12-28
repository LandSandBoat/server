"""
Turn the sanitizer.log.* files of a Sanitizers run into a markdown digest for the issue comment.

Reports with the same sanitizer, kind and in-repo frames are grouped, without line numbers, so an
edit that only moves a line keeps the same group. Under ASAN, xi_test names the running test before
each error report (writeCurrentTest in src/test/test_engine.cpp). Leaks are only found at exit, so
they have no test.

The run comes from the GITHUB_* variables of the job, the last green run and the artifacts from gh.
"""

import os
import re
import subprocess
import sys
from pathlib import Path

LEAK = re.compile(r"^(?P<kind>Direct|Indirect) leak of (?P<bytes>\d+) byte")
SANITIZER_ERROR = re.compile(
    r"^==\d+==ERROR: (?P<sanitizer>AddressSanitizer|UndefinedBehaviorSanitizer|ThreadSanitizer): (?P<kind>\S+)"
)
TSAN_WARNING = re.compile(r"^WARNING: ThreadSanitizer: (?P<kind>[^(]+)")
UBSAN_ERROR = re.compile(r"^\S+: runtime error: (?P<kind>.+)$")
# The label comes from the report, not the artifact: the ASAN build also runs UBSan
SANITIZERS = {
    "AddressSanitizer": "ASAN",
    "UndefinedBehaviorSanitizer": "UBSan",
    "ThreadSanitizer": "TSAN",
}
IN_TEST = re.compile(r"^xi_test: in (?P<test>.+)$")
STACK_START = re.compile(r"^\s+#0 ")

# ASAN and UBSan: "#2 0x56231dd38cb7 in xi::items::clone(CItem const&) src/map/utils/itemutils.cpp:178:16"
# TSAN:           "#2 xi::items::clone(CItem const&) src/map/utils/itemutils.cpp:178:16 (xi_test+0x1234)"
FRAME = re.compile(
    r"^\s+#\d+ (?:0x[0-9a-f]+ in )?(?P<func>.+?) (?P<file>[^\s:()]+)(?::(?P<line>\d+))?(?::\d+)?"
    r"(?: \(\S+\))*(?: \(BuildId: [0-9a-f]+\))?$"
)

MAX_FRAMES = 4
MAX_COMMITS = 3
SKIP_FUNCS = ("lj_", "sol::")


def parse_reports(text):
    """Split a sanitizer log into reports: kind, bytes, the first in-repo frames and the test."""
    reports, test = [], None
    for line in text.splitlines():
        if match := IN_TEST.match(line):
            test = match["test"]
            continue

        if match := LEAK.match(line):
            sanitizer, kind, size = "LSan", f"{match['kind']} leak", int(match["bytes"])
        elif match := SANITIZER_ERROR.match(line):
            sanitizer, kind, size = SANITIZERS[match["sanitizer"]], match["kind"], 0
        elif match := TSAN_WARNING.match(line):
            sanitizer, kind, size = "TSAN", match["kind"].strip(), 0
        elif match := UBSAN_ERROR.match(line):
            sanitizer, kind, size = "UBSan", f"runtime error: {match['kind']}", 0

        if match:
            reports.append(
                dict(
                    sanitizer=sanitizer,
                    kind=kind,
                    bytes=size,
                    frames=[],
                    stacks=0,
                    test=test,
                )
            )
            test = None
            continue

        if not reports:
            continue

        # Keep the first stack only: ASAN adds "freed by" and "allocated by" stacks, TSAN the other access
        report = reports[-1]
        if STACK_START.match(line):
            report["stacks"] += 1
        frame = FRAME.match(line)
        if not frame or report["stacks"] > 1 or len(report["frames"]) >= MAX_FRAMES:
            continue

        func, file = frame["func"], frame["file"]
        if file.startswith("src/") and not func.startswith(SKIP_FUNCS):
            # The qualified name, without return type, arguments or templates
            words = re.split(r"[(<]", func.replace("(anonymous namespace)::", ""))[
                0
            ].split()
            report["frames"].append((words[-1] if words else func, file, frame["line"]))

    return reports


def run(command):
    """The output of a command, or None if it fails, as gh and git do outside a workflow checkout."""
    try:
        return subprocess.run(
            command, capture_output=True, text=True, check=True
        ).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return None


def changed_since(green, head, files):
    """For each file, the first-parent commits (merges, so the PR number shows) that touched it."""
    out = []
    for file in files:
        log = run(
            [
                "git",
                "log",
                "--first-parent",
                "--format=%h %s",
                f"{green}..{head}",
                "--",
                file,
            ]
        )
        if log is None:
            return []  # the green commit is outside the fetched history

        commits = []
        for entry in log.splitlines():
            sha, _, subject = entry.partition(" ")
            pr = re.match(r"Merge pull request (#\d+)", subject)
            commits.append(f"{sha} {pr[1]}" if pr else sha)
        if len(commits) > MAX_COMMITS:
            commits[MAX_COMMITS:] = [f"{len(commits) - MAX_COMMITS} more"]
        if commits:
            out.append(f"`{file}` ({', '.join(commits)})")

    return out


def main():
    reports_dir = sys.argv[1]
    results = sys.argv[2] if len(sys.argv) > 2 else ""

    repo = os.environ.get("GITHUB_REPOSITORY", "LandSandBoat/server")
    repo_url = f"{os.environ.get('GITHUB_SERVER_URL', 'https://github.com')}/{repo}"
    run_id = os.environ.get("GITHUB_RUN_ID", "")
    run_url = f"{repo_url}/actions/runs/{run_id}"
    head = os.environ.get("GITHUB_SHA") or run(["git", "rev-parse", "HEAD"]) or ""

    groups = {}
    for path in sorted(Path(reports_dir).rglob("sanitizer.log.*")):
        for report in parse_reports(path.read_text(errors="replace")):
            # Numbers in a UBSan message (values, addresses) differ between runs of the same bug
            kind = re.sub(r"0x[0-9a-f]+|\d+", "N", report["kind"])
            frames = tuple((func, file) for func, file, _ in report["frames"])
            key = (report["sanitizer"], kind, frames)
            group = groups.setdefault(
                key, {**report, "count": 0, "bytes": 0, "tests": set()}
            )
            group["count"] += 1
            group["bytes"] += report["bytes"]
            if report["test"]:
                group["tests"].add(report["test"])

    artifacts = run(
        [
            "gh",
            "api",
            f"repos/{repo}/actions/runs/{run_id}/artifacts",
            "--jq",
            '.artifacts[] | select(.name | startswith("sanitizer-reports-")) | "\\(.name) \\(.id)"',
        ]
    )
    links = [f"[run]({run_url})"]
    links += [
        f"[{name}]({run_url}/artifacts/{artifact_id})"
        for name, artifact_id in (a.split() for a in (artifacts or "").splitlines())
    ]
    out = [f"### Sanitizer run failed at {head[:10]} ({', '.join(links)})", ""]

    green = run(
        f"gh run list --repo {repo} --workflow sanitizers.yml --branch base --status success"
        " --limit 1 --json headSha --jq .[0].headSha".split()
    )
    if green:
        out.append(
            f"Last green: {green[:10]}, [compare]({repo_url}/compare/{green[:10]}...{head[:10]})"
        )
    if results:
        out.append(results)
    if not groups:
        out += ["", "No sanitizer reports. Read the build and test logs."]

    for group in sorted(groups.values(), key=lambda g: (-g["count"], g["kind"])):
        size = f", {group['bytes']} bytes" if group["bytes"] else ""
        out += [
            "",
            f"**{group['sanitizer']}: {group['kind']}**{size} x{group['count']}",
        ]
        if group["tests"]:
            out.append(
                f"In {', '.join(f'`{test}`' for test in sorted(group['tests']))}"
            )
        out.append("```")
        out += [
            f"{func} {file}:{line}" if line else f"{func} {file}"
            for func, file, line in group["frames"]
        ] or ["(no in-repo frames, read the full report)"]
        out.append("```")

        files = list(dict.fromkeys(file for _, file, _ in group["frames"]))
        if green and (changed := changed_since(green, head, files)):
            out.append(f"Changed since green: {'; '.join(changed)}")

    print("\n".join(out))


if __name__ == "__main__":
    main()
