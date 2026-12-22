#!/usr/bin/env python3
"""Compares the startup time of fooyin builds.

    startup.py [options] NAME=COMMAND [NAME=COMMAND...]

    startup.py --profile ~/some-profile --runs 15 \\
        before=/tmp/before/usr/bin/fooyin after=/tmp/after/usr/bin/fooyin

Every build is started on a private X server with a private D-Bus session, home directory and runtime directory, so a
running fooyin, its settings and the audio server are left alone. Each run starts from a fresh copy of the profile, and
the builds take turns so that a change in the load of the machine affects all of them.

A profile is a directory with "config/fooyin" and "data/fooyin" (what's in ~/.config/fooyin and ~/.local/share/fooyin).
Without one, the first start of a new user is measured. The profile itself is never written to.

With --cold, the page cache of the given directories is dropped before each run, which is what starting fooyin for the
first time after booting is like. This doesn't need root, but the files have to be readable.

Times are measured by startupprobe from outside of the program; see startupprobe.c for what they mean. The first build
is the reference that others are compared to. The exit status is 1 if a build fails to start, if one is slower than
--require-speedup, or if the final screens differ and --compare-screens is given.
"""

import argparse
import json
import os
import shlex
import shutil
import statistics
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
METRICS = ("mapped", "content", "stable", "cpu")


def build_probe(directory):
    probe = directory / "startupprobe"
    subprocess.run(
        ["cc", "-O2", "-o", probe, HERE / "startupprobe.c", "-lX11", "-lXext"], check=True
    )
    return probe


def start_xvfb():
    read, write = os.pipe()
    server = subprocess.Popen(
        ["Xvfb", "-displayfd", str(write), "-screen", "0", "1400x900x24", "-nolisten", "tcp", "-noreset"],
        pass_fds=[write],
        stderr=subprocess.DEVNULL,
    )
    os.close(write)
    with os.fdopen(read) as pipe:
        display = pipe.readline().strip()
    if not display:
        sys.exit("Xvfb failed to start")
    return server, f":{display}"


def write_bus_config(directory):
    """A session bus that can't start services, as launching desktop portals would take longer than fooyin does"""
    config = directory / "bus.conf"
    config.write_text(
        """<!DOCTYPE busconfig PUBLIC "-//freedesktop//DTD D-Bus Bus Configuration 1.0//EN"
 "http://www.freedesktop.org/standards/dbus/1.0/busconfig.dtd">
<busconfig>
  <type>session</type>
  <listen>unix:tmpdir=/tmp</listen>
  <policy context="default">
    <allow send_destination="*" eavesdrop="true"/>
    <allow eavesdrop="true"/>
    <allow own="*"/>
  </policy>
</busconfig>
""",
        encoding="utf-8",
    )
    return config


def drop_cache(directories):
    for directory in directories:
        for root, _, files in os.walk(directory):
            for name in files:
                try:
                    fd = os.open(os.path.join(root, name), os.O_RDONLY | os.O_NOFOLLOW)
                except OSError:
                    continue
                os.posix_fadvise(fd, 0, 0, os.POSIX_FADV_DONTNEED)
                os.close(fd)


def environment(home, display, desktop, extra):
    env = {
        "PATH": "/usr/bin:/bin",
        "LANG": os.environ.get("LANG", "C.UTF-8"),
        "DISPLAY": display,
        "QT_QPA_PLATFORM": "xcb",
        "HOME": str(home),
        "XDG_CONFIG_HOME": str(home / "config"),
        "XDG_DATA_HOME": str(home / "data"),
        "XDG_STATE_HOME": str(home / "state"),
        "XDG_CACHE_HOME": str(home / "cache"),
        "XDG_RUNTIME_DIR": str(home / "run"),
        "TMPDIR": str(home / "tmp"),
        "LIBGL_ALWAYS_SOFTWARE": "1",
    }
    if desktop:
        env["XDG_CURRENT_DESKTOP"] = desktop
    if desktop == "KDE":
        env |= {"KDE_FULL_SESSION": "true", "KDE_SESSION_VERSION": "6"}
    env |= dict(item.split("=", 1) for item in extra)
    return env


def run_once(probe, bus, command, args, display, screenshot, log):
    with tempfile.TemporaryDirectory(prefix="fystart-", ignore_cleanup_errors=True) as tmp:
        home = Path(tmp)
        for name in ("config", "data", "state", "cache", "run", "tmp"):
            (home / name).mkdir(mode=0o700)
        if args.profile:
            shutil.copytree(args.profile, home, dirs_exist_ok=True)
        # Runs once more on the copy so that work which is only done by the first start isn't measured
        for warmup in range(args.warmups + 1):
            measured = warmup == args.warmups
            if measured and args.cold:
                drop_cache(args.cold)
            result = subprocess.run(
                ["dbus-run-session", f"--config-file={bus}", "--", probe, str(args.settle), screenshot if measured else "-", *command],
                env=environment(home, display, args.desktop, args.env),
                stdout=subprocess.PIPE,
                stderr=log,
                text=True,
            )
        lines = [line for line in result.stdout.splitlines() if line.startswith("{\"mapped\"")]
        if result.returncode != 0 or not lines:
            return None
        return json.loads(lines[-1])


def differing_pixels(first, second):
    a, b = first.read_bytes(), second.read_bytes()
    if len(a) != len(b):
        return -1
    if a == b:
        return 0
    header = len(a) - 1400 * 900 * 3
    return sum(a[i : i + 3] != b[i : i + 3] for i in range(header, len(a), 3))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("builds", nargs="+", metavar="NAME=COMMAND")
    parser.add_argument("--profile", type=Path)
    parser.add_argument("--runs", type=int, default=10)
    parser.add_argument("--warmups", type=int, default=0, help="unmeasured starts on each copy of the profile")
    parser.add_argument("--settle", type=int, default=700, help="ms without changes until the screen is final")
    parser.add_argument("--cold", action="append", metavar="DIR", default=[])
    parser.add_argument("--desktop", default="", help="XDG_CURRENT_DESKTOP, which selects the Qt platform theme")
    parser.add_argument("--env", action="append", metavar="NAME=VALUE", default=[])
    parser.add_argument("--output", type=Path, help="directory for results.json, screenshots and logs")
    parser.add_argument("--metric", choices=METRICS, default="stable", help="what --require-speedup applies to")
    parser.add_argument("--require-speedup", type=float)
    parser.add_argument("--compare-screens", action="store_true")
    args = parser.parse_args()

    builds = [build.split("=", 1) for build in args.builds]
    output = args.output or Path(tempfile.mkdtemp(prefix="fystart-results-"))
    output.mkdir(parents=True, exist_ok=True)

    probe = build_probe(output)
    bus = write_bus_config(output)
    server, display = start_xvfb()
    results = {name: [] for name, _ in builds}
    failed = False
    try:
        for run in range(args.runs):
            for name, command in builds:
                with open(output / f"{name}.log", "w", encoding="utf-8") as log:
                    result = run_once(probe, bus, shlex.split(command), args, display, output / f"{name}.ppm", log)
                if result:
                    results[name].append(result)
                    print(f"{name}: run {run + 1}: {result}", file=sys.stderr, flush=True)
                else:
                    failed = True
                    print(f"{name}: run {run + 1} failed, see {output / name}.log", file=sys.stderr)
    finally:
        server.terminate()
        server.wait()

    (output / "results.json").write_text(json.dumps(results, indent=1), encoding="utf-8")

    reference = builds[0][0]
    print(f"{'build':<14}" + "".join(f"{metric + ' ms':>22}" for metric in METRICS) + f"{'rss MB':>10}")
    medians = {}
    for name, runs in results.items():
        if not runs:
            continue
        medians[name] = {metric: statistics.median(run[metric] for run in runs) for metric in METRICS}
        row = f"{name:<14}"
        for metric in METRICS:
            values = [run[metric] for run in runs]
            speedup = medians.get(reference, medians[name])[metric] / medians[name][metric]
            spread = statistics.stdev(values) if len(values) > 1 else 0
            row += f"{medians[name][metric]:>9.0f} ±{spread:>3.0f} {speedup:>5.2f}x"
        print(row + f"{statistics.median(run['rss_kb'] for run in runs) / 1024:>10.0f}")

    for name, _ in builds[1:]:
        if name not in medians or reference not in medians:
            continue
        pixels = differing_pixels(output / f"{reference}.ppm", output / f"{name}.ppm")
        print(f"{name}: {pixels} pixels differ from {reference} on the final screen")
        failed |= args.compare_screens and pixels != 0
        if args.require_speedup:
            speedup = medians[reference][args.metric] / medians[name][args.metric]
            if speedup < args.require_speedup:
                print(f"{name}: {speedup:.2f}x is less than the required {args.require_speedup}x")
                failed = True

    print(f"Results are in {output}")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main())
