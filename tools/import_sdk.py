"""Install only the pinned SDK inputs from a local checkout you may use."""
import argparse
from hashlib import sha256
import json
from pathlib import Path

MANIFEST = Path(__file__).with_name("sdk_inputs.json")
ROOT = Path(__file__).resolve().parents[1]


def checked_path(root, name):
    """Keep both sides inside ordinary SDK directories, without following symlinks."""
    relative = Path(name)
    if (relative.is_absolute() or ".." in relative.parts or "\\" in name
            or not name.startswith(("include/", "libultra/src/"))):
        raise ValueError(f"Invalid SDK path {name}")
    path = root
    for part in relative.parts:
        path /= part
        if path.is_symlink():
            raise ValueError(f"Refusing symlink {path}")
    if path.exists() and not path.is_file():
        raise ValueError(f"Expected a regular file at {path}")
    return path


def prepare(name, raw, entry):
    data = raw.replace(b"\r\n", b"\n")
    digest = sha256(data).hexdigest()
    expected = entry.get("updated_sha256", entry["sha256"])
    if digest == expected:
        return data
    if digest != entry["sha256"]:
        raise ValueError(f"Unrecognized SDK input {name}. Check the source revision.")

    # Use one-based original line numbers in reverse order so inserts never
    # shift a later edit. Work in bytes to preserve the source encoding.
    lines = data.splitlines(keepends=True)
    for edit in reversed(entry["edits"]):
        if "rename" in edit:
            old, new = edit["rename"].encode(), edit["to"].encode()
            lines = [line.replace(old, new) for line in lines]
        else:
            start = edit["line"] - 1
            lines[start:start + edit["remove"]] = [
                line.encode() + b"\n" for line in edit["insert"]
            ]
    result = b"".join(lines)
    if sha256(result).hexdigest() != expected:
        raise ValueError(f"Project edits did not reproduce {name}")
    return result


def install(source, destination, files):
    """Validate every input and existing destination before creating anything."""
    pending = {}
    for name, entry in files.items():
        src = checked_path(source, name)
        target = checked_path(destination, name)
        data = prepare(name, src.read_bytes(), entry)
        if target.exists():
            if target.read_bytes() != data:
                raise ValueError(f"Refusing to overwrite {target}. Move it aside before retrying.")
        else:
            pending[target] = data
    # The retail IDO include path still names this directory even though
    # the alternate SDK scheduler is unused. Keep it empty on fresh installs.
    scheduler = checked_path(destination, "libultra/src/sc/sched.c").parent
    scheduler.mkdir(parents=True, exist_ok=True)
    for target, data in pending.items():
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as stream:
            stream.write(data)
    return len(pending)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path, help="Root of an authorized Jet-Force-Gemini checkout")
    args = parser.parse_args()
    try:
        manifest = json.loads(MANIFEST.read_text(encoding="utf-8"))
        files = manifest["files"]
        count = install(args.source.resolve(strict=True), ROOT, files)
    except (OSError, ValueError, KeyError) as error:
        parser.error(str(error))
    print(f"Verified {len(files)} SDK inputs for {manifest['revision']}. Installed {count}.")


if __name__ == "__main__":
    main()
