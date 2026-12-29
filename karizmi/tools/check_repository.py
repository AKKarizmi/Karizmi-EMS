"""Check tracked source, local Markdown targets and common private material without printing values."""
import re
import subprocess
import sys
from pathlib import Path
from urllib.parse import unquote, urlsplit

ROOT = Path(__file__).resolve().parents[2]
PRIVATE = {".pem", ".pfx", ".p12", ".key", ".klic", ".kreq", ".dmp", ".mdmp",
           ".exe", ".dll", ".lib", ".log", ".pcap", ".pcapng", ".hex", ".vnc", ".zip", ".rar"}
SECRETS = re.compile(
    rb"(?m)^\s*-----BEGIN (?:[A-Z0-9 ]+ )?PRIVATE KEY-----\s*$"
    rb"|(?:github_pat_[A-Za-z0-9_]{40,}|gh[pousr]_[A-Za-z0-9]{36,}|AKIA[A-Z0-9]{16})"
    rb"|(?i:(?:api[_-]?key|password|passphrase|secret|access[_-]?token)\s*[:=]\s*['\"][^'\"\r\n]{20,}['\"])"
)
LINKS = re.compile(r'\]\(([^)\s]+)(?:\s+"[^"]*")?\)|<img\b[^>]*\bsrc="([^"]+)"', re.I)


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT)


def source_paths():
    # Never sweep untracked output, developer files or signing material into a release.
    return sorted(p.decode("utf-8") for p in git("ls-files", "--cached", "-z").split(b"\0")
                  if p and (ROOT / p.decode("utf-8")).exists())


def check(paths, root=ROOT):
    errors = []
    known = set(paths)
    for name in paths:
        p = root / name
        if (p.is_symlink() or not p.is_file() or p.suffix.lower() in PRIVATE or
                not p.resolve().is_relative_to(root) or p.name.startswith((".env", ".ninja_")) or
                name.startswith(("karizmi/build/", "karizmi/vendor/", "karizmi/out", "artifacts/"))):
            errors.append("Generated, non-regular or sensitive path in source inventory")
            continue
        data = p.read_bytes()
        if SECRETS.search(data):
            errors.append(f"Possible credential in {name}. Inspect privately.")
        if p.suffix.lower() != ".md":
            continue
        for pair in LINKS.findall(data.decode("utf-8-sig")):
            link = urlsplit(pair[0] or pair[1])
            if link.scheme in ("https", "http", "mailto") or not link.path:
                continue
            try:
                target = (p.parent / unquote(link.path)).resolve().relative_to(root).as_posix()
                if target not in known and not any(n.startswith(target + "/") for n in known):
                    errors.append(f"Missing local target in {name} for {target}")
            except ValueError:
                errors.append(f"Outside repository link in {name}")
    if errors:
        raise ValueError("\n".join(errors))
    print(f"Checked {len(paths)} source paths, private material patterns and relative Markdown paths.")


if __name__ == "__main__":
    try:
        check(source_paths())
    except ValueError as error:
        sys.exit(str(error))
