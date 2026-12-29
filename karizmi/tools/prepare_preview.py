"""Assemble local release candidates from reviewed Git files and validated role folders."""
import argparse
import json
import re
import subprocess
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

from check_repository import ROOT, check, git, source_paths
from verify_dependencies import digest, require, verify


def pack(path, files):
    with ZipFile(path, "x", compression=ZIP_DEFLATED) as archive:
        for name, file in sorted(files.items()):
            require(not Path(name).anchor and ".." not in Path(name).parts, "Invalid ZIP entry")
            if isinstance(file, bytes):
                archive.writestr(name, file)
            else:
                archive.write(file, name)
    with ZipFile(path) as archive:
        require(archive.testzip() is None and sorted(archive.namelist()) == sorted(files),
                "ZIP contents failed verification")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--packages", type=Path, required=True, help="New Build-Apps output directory")
    parser.add_argument("--recipes", type=Path, required=True, help="vcpkg ports at the pinned baseline")
    parser.add_argument("--output", type=Path, required=True, help="New local output folder")
    parser.add_argument("--version", default="v0.9.0-preview.1")
    parser.add_argument("--snapshot", action="store_true", help="Explicitly label uncommitted development work")
    args = parser.parse_args()
    require(re.fullmatch(r"v\d+\.\d+\.\d+(-[a-z]+\.\d+)?", args.version), "Invalid version")
    commit = git("rev-parse", "HEAD").decode().strip()
    require(args.snapshot or not git("status", "--porcelain"), "Build releases from a clean commit")
    require(not git("ls-files", "--others", "--exclude-standard"), "Review untracked files before archiving")
    paths = source_paths()
    check(paths)
    source = {name: ROOT / name for name in paths}
    package = args.packages.resolve()
    project = package.parent
    require(project.name == "karizmi" and package.is_dir(), "Expected karizmi/<package folder>")
    for name, file in source.items():
        staged = project.parent / name
        require(staged.is_file() and digest(staged) == digest(file), f"Build tree differs at {name}")
    subprocess.run(["powershell.exe", "-NoProfile", "-File", str(ROOT / "karizmi/tools/Test-Packages.ps1"),
                    "-PackageRoot", str(package)], check=True)
    source.update(verify(project, sources=True, recipes=args.recipes.resolve()))
    require(not any(n.startswith("rebuild/") for n in paths), "The rebuild folder is reserved for generated inputs")
    # Public build inputs only. Refuse unexpected generated header formats.
    header = (project / "build/release/generated/license_public_key.h").read_text(encoding="utf-8")
    keys = re.findall(r'KarizmiLicense(?:Previous)?PublicKeyHex = "([A-Fa-f0-9]{64}|)";', header)
    require(len(keys) == 2 and keys[0], "Missing publisher verification configuration")
    teacher = (package / "Teacher/KarizmiTeacher.exe").read_bytes().lower()
    require(all(key.lower().encode("ascii") in teacher for key in keys if key),
            "Teacher executable does not contain the configured public key material")
    for label, key in zip(("current", "previous"), keys):
        if key:
            source[f"rebuild/{label}.txt"] = (key + "\n").encode("ascii")
    mode = "snapshot" if args.snapshot else "commit"
    prefix = f"Karizmi-EMS-{args.version}-{mode}-{commit[:12]}"
    provenance = {"version": args.version, "mode": mode,
                  "base_commit" if args.snapshot else "source_commit": commit,
                  "source_files": {name: digest(file) for name, file in source.items() if isinstance(file, Path)},
                  "public_inputs": [label for label, key in zip(("current", "previous"), keys) if key]}
    manifest = (json.dumps(provenance, indent=2, sort_keys=True) + "\n").encode()
    source["rebuild/provenance.json"] = manifest
    roles = {}
    for role in ("Teacher", "Student"):
        folder = package / role
        files = {file.relative_to(package).as_posix(): file for file in folder.rglob("*") if file.is_file()}
        check([p.relative_to(folder).as_posix() for p in files.values() if p.suffix not in (".exe", ".dll")], folder)
        for name, file in files.items():
            if file.suffix.lower() in (".exe", ".dll"):
                component = {"KarizmiTeacher.exe": "engine/vncviewer", "KarizmiStudent.exe": "engine/winvnc",
                             "vnchooks.dll": "engine/vnchooks", "KarizmiStudentService.exe": "release"}[file.name]
                original = project / "build" / component / file.name
            elif file.name == "copyright":
                original = project / "vendor/vcpkg_installed/x64-windows-static/share" / file.parent.name / file.name
            elif file.name == "Botan-LICENSE.txt":
                version = json.loads((project / "dependencies.json").read_text())["botan"]["version"]
                original = project / "vendor" / f"Botan-{version}" / "license.txt"
            elif file.name in ("SECURITY.md", "LICENSE"):
                original = ROOT / file.name
            elif file.suffix == ".ps1":
                original = project / "tools" / file.name
            else:
                original = project / ("PACKAGE-README.md" if file.name == "README.md" else file.name)
            require(digest(original) == digest(file), f"Stale or modified package file {name}")
        roles[role] = files
    out = args.output.resolve()
    out.mkdir(parents=True, exist_ok=False)
    (out / "provenance.json").write_bytes(manifest)
    (out / "RELEASE-NOTES.md").write_bytes((project / "RELEASE-NOTES.md").read_bytes())
    for role, files in roles.items():
        pack(out / f"{prefix}-windows-x64-{role}.zip", files)
    pack(out / f"{prefix}-source.zip", source)
    sums = "".join(f"{digest(path)}  {path.name}\n" for path in sorted(out.iterdir()))
    (out / "SHA256SUMS").write_text(sums, encoding="ascii", newline="\n")
    print(f"Prepared local {mode} in {out}. No publication performed.")


if __name__ == "__main__":
    main()
