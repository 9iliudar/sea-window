"""Check upstream releases. Pass --prepare to merge into a new local review branch."""
import argparse
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = "https://github.com/fyin15926/sea-window.git"
PORT = "feature/windows"


def git(*args):
    return subprocess.check_output(["git", *args], cwd=ROOT, text=True).strip()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--prepare", action="store_true", help="Requires a clean feature/windows checkout")
    args = parser.parse_args()
    tags = git("ls-remote", "--tags", "--refs", UPSTREAM, "v*").splitlines()
    versions = [line.split("/")[-1] for line in tags]
    stable = [v for v in versions if re.fullmatch(r"v[0-9]+(?:\.[0-9]+)+", v)]
    if not stable:
        raise SystemExit("No numeric upstream release tags found")
    tag = max(stable, key=lambda v: tuple(map(int, v[1:].split("."))))
    ref = "refs/tags/" + tag
    git("fetch", "--no-tags", UPSTREAM, ref + ":" + ref)
    head = git("rev-parse", PORT)
    if git("merge-base", head, ref) == git("rev-parse", ref + "^{commit}"):
        print(f"{PORT} already includes {tag}.")
        return
    branch = "sync/" + tag
    print(f"New upstream tag: {tag}. Review the Windows changes before publishing.")
    if not args.prepare:
        print("To prepare: python3 .github/sync-upstream.py --prepare")
        return
    if git("branch", "--show-current") != PORT or git("status", "--porcelain"):
        raise SystemExit(f"Start from a clean {PORT} checkout.")
    remote = git("ls-remote", "--heads", "origin", PORT).split()
    if not remote or remote[0] != head:
        raise SystemExit("Local and published Windows branches differ. Reconcile them first.")
    git("switch", "-c", branch)
    result = subprocess.run(["git", "merge", "--no-ff", "--no-commit", ref], cwd=ROOT)
    print(f"Review {branch}, resolve conflicts, adapt the port and test both platforms.")
    print("Commit and push the review branch to run Windows CI. Nothing has been published.")
    raise SystemExit(result.returncode)


if __name__ == "__main__":
    main()
