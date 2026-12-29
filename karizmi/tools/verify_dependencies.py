"""Check a restored x64 release tree against the project lock and vcpkg inventories."""
import argparse
import hashlib
import json
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]


def digest(file, algorithm="sha256"):
    with file.open("rb") as stream:
        return hashlib.file_digest(stream, algorithm).hexdigest()


def require(ok, message):
    if not ok:
        raise ValueError(message)


def local(root, name):
    require(not Path(name).anchor and ".." not in Path(name).parts, "Invalid dependency filename")
    path = (root / name).resolve()
    require(path.is_relative_to(root.resolve()) and path.is_file(), f"Invalid dependency path {name}")
    return path


def checksum(item, algorithm):
    return next(c["checksumValue"].lower() for c in item["checksums"] if c["algorithm"] == algorithm)


def verify(project=PROJECT, sources=False, recipes=None):
    lock = json.loads((project / "dependencies.json").read_text(encoding="utf-8"))
    vendor = project / "vendor"
    installed = vendor / "vcpkg_installed/x64-windows-static"
    inputs = {}
    if sources:
        botan = lock["botan"]
        archive = local(vendor, "Botan-" + botan["version"] + ".tar.xz")
        require(digest(archive) == botan["sha256"], "Botan checksum mismatch")
        inputs["karizmi/vendor/" + archive.name] = archive
    for port, pin in lock["ports"].items():
        doc = local(installed, f"share/{port}/vcpkg.spdx.json")
        inventory = json.loads(doc.read_text(encoding="utf-8"))
        packages = {item["SPDXID"]: item for item in inventory["packages"]}
        require(packages["SPDXRef-port"]["versionInfo"] == pin["version"], f"Unexpected {port} version")
        require(checksum(packages["SPDXRef-resource-0"], "SHA512") == pin["sha512"],
                f"Unexpected source for {port}")
        archive = vendor / "downloads" / pin["archive"]
        if sources or archive.exists():
            archive = local(vendor / "downloads", pin["archive"])
            require(digest(archive, "sha512") == pin["sha512"], f"Archive mismatch for {port}")
            inputs["karizmi/vendor/downloads/" + archive.name] = archive
        seen = set()
        for entry in inventory["files"]:
            name = entry["fileName"].removeprefix("./")
            if entry["SPDXID"].startswith("SPDXRef-port-file-"):
                if recipes is None:
                    continue
                path = local(recipes / port, name)
                inputs[f"rebuild/ports/{port}/{name}"] = path
            elif name.startswith(("lib/", "share/", "include/")):
                path = local(installed, name)
            else:
                continue
            require(digest(path) == checksum(entry, "SHA256"), f"File mismatch in {port} at {name}")
            seen.add(name)
        require(f"share/{port}/copyright" in seen and any(s.endswith(".lib") for s in seen),
                f"Missing release inventory for {port}")
        if recipes:
            require({"portfile.cmake", "vcpkg.json"} <= seen, f"Missing recipe for {port}")
    print(f"Verified {len(lock['ports'])} static ports against the dependency lock and release inventories.")
    return inputs


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sources", action="store_true", help="Require cached source archives")
    parser.add_argument("--recipes", type=Path, help="Path to the pinned vcpkg ports directory")
    args = parser.parse_args()
    verify(sources=args.sources, recipes=args.recipes)
