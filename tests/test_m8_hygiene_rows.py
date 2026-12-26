"""M8 T0 hygiene rows A1/A2 — the LIVE gate rule as a pytest leg (MC 13792).

MECHANISM (one mechanism per concern, no python re-implementation of the
rule): the leg drives the SAME live gate the M8 audit ran — DodKernel's
Hygiene.CheckOutHygiene from /usr/local/lib/dod-check/DodKernel.dll —
through a tiny C# scratch runner compiled under the repo's .tmp/ scratch
dir (same direct-DodKernel-call pattern as the audit harness,
.tmp/m8-plan/harness/Program.cs; the universe is the git-tracked files,
as in the audit). CheckOutHygiene classifies sources/tests itself.
RED today: the two audit rows (A1 blcc/lexer.py, A2 blcc/pp_predefines_data.py).
Planted-bad (a >400-no-reason tracked source) proves the leg can fail.
"""
from __future__ import annotations

import json
import subprocess
import sys
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parents[1]
SCRATCH = REPO / ".tmp" / "hygiene_gate"
GATE_DLL = "/usr/local/lib/dod-check/DodKernel.dll"

_CSPROJ = """\
<Project Sdk="Microsoft.NET.Sdk">
  <PropertyGroup>
    <OutputType>Exe</OutputType>
    <TargetFramework>net8.0</TargetFramework>
    <ImplicitUsings>enable</ImplicitUsings>
    <Nullable>enable</Nullable>
  </PropertyGroup>
  <ItemGroup>
    <Reference Include="DodKernel">
      <HintPath>/usr/local/lib/dod-check/DodKernel.dll</HintPath>
    </Reference>
  </ItemGroup>
</Project>
"""

_PROG = """\
using System.Text.Json;
using DodKernel;

if (args.Length != 2)
    throw new ArgumentException("usage: m8-hygiene-gate <repo> <files-list>");
var repo = Path.GetFullPath(args[0]);
var files = File.ReadAllLines(args[1]).Where(p => p.Length > 0).ToList();
var reasons = Hygiene.CheckOutHygiene(repo, files);
Console.WriteLine(JsonSerializer.Serialize(reasons));
"""


def _run(cmd: list[str]) -> subprocess.CompletedProcess:
    return subprocess.run(cmd, capture_output=True, text=True,
                          timeout=600, cwd=REPO)


def _build_runner() -> Path:
    """Compile the scratch runner on demand; cached by file freshness."""
    exe = SCRATCH / "bin" / "Release" / "net8.0" / "m8-hygiene-gate.dll"
    srcs = [SCRATCH / "m8-hygiene-gate.csproj", SCRATCH / "Program.cs"]
    for f in srcs:
        f.parent.mkdir(parents=True, exist_ok=True)
    for f, want in ((SCRATCH / "Program.cs", _PROG.replace("\n", "\r\n")),
                    (SCRATCH / "m8-hygiene-gate.csproj",
                     _CSPROJ.replace("\n", "\r\n"))):
        if not f.exists() or f.read_text() != want:
            f.write_text(want, newline="")
    fresh = exe.exists() and all(exe.stat().st_mtime >= s.stat().st_mtime
                                 for s in srcs)
    if not fresh:
        r = _run(["dotnet", "build", "-c", "Release", "-v", "q", "--nologo",
                  str(SCRATCH / "m8-hygiene-gate.csproj")])
        if r.returncode != 0:
            pytest.fail("hygiene gate runner build failed (dotnet?):\n"
                        + r.stdout + r.stderr)
    assert exe.exists(), f"runner assembly missing: {exe}"
    return exe


def gate_findings() -> list[str]:
    """Raw CheckOutHygiene findings over the tracked universe (audit shape)."""
    tracked = _run(["git", "ls-files", "-z"])
    assert tracked.returncode == 0, tracked.stderr
    names = [n for n in tracked.stdout.split("\0") if n]
    listing = SCRATCH / "tracked.txt"
    listing.parent.mkdir(parents=True, exist_ok=True)
    listing.write_text("\n".join(str(REPO / n) for n in names) + "\n")
    exe = _build_runner()
    r = _run(["dotnet", str(exe), str(REPO), str(listing)])
    if r.returncode != 0:
        pytest.fail(f"gate runner rc={r.returncode}:\n{r.stdout}\n{r.stderr}")
    return json.loads(r.stdout.strip().splitlines()[-1])


def test_hygiene_rows_empty():
    findings = gate_findings()
    assert findings == [], (
        "live gate CheckOutHygiene findings "
        f"({len(findings)}):\n" + "\n".join(findings))
