"""Check a release tag against a literal VERSION in CMake's project() call."""

import argparse
from pathlib import Path
import re


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("tag", help="release tag, for example v0.1.0")
    parser.add_argument(
        "--cmake",
        type=Path,
        default=Path(__file__).resolve().parents[1] / "CMakeLists.txt",
    )
    args = parser.parse_args()

    try:
        cmake = args.cmake.read_text(encoding="utf-8")
    except OSError as error:
        parser.error(f"cannot read {args.cmake}: {error.strerror}")

    cmake = re.sub(r"#.*", "", cmake)
    projects = re.findall(r"(?im)^\s*project\s*\(([^()]*)\)", cmake)
    version = (
        re.search(r"\bVERSION\s+(0|[1-9]\d*)\.(0|[1-9]\d*)\.(0|[1-9]\d*)(?=\s|$)",
                  projects[0])
        if len(projects) == 1 else None
    )
    if version is None:
        parser.error("expected one project() call with a literal major.minor.patch VERSION")

    expected = "v" + ".".join(version.groups())
    if args.tag != expected:
        parser.error(f"tag {args.tag!r} does not match CMake version {expected!r}")
    print(f"{args.tag} matches the CMake project version.")


if __name__ == "__main__":
    main()
