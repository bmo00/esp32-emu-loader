#!/usr/bin/env python3
"""Makes room for a release: deletes the release and the tag with its name, if they exist.

A release that exists is only deleted with --replace; otherwise the script fails, so a published
version is not overwritten by mistake. Uses the GitHub API with GITHUB_TOKEN and GITHUB_REPOSITORY
(as in GitHub Actions); only the Python standard library, since it runs in the ESP-IDF container.

Usage: remove_release.py TAG [--replace]
"""

from __future__ import annotations  # type hints of Python 3.10 in the Python 3.8 of ESP-IDF 4.4

import argparse
import json
import os
import sys
import urllib.error
import urllib.request

API = "https://api.github.com/repos/"
NOT_FOUND = (404, 422)  # 422: deleting a tag that does not exist


def request(method: str, path: str) -> dict | None:
    """Calls the API of the repository; returns the decoded answer, or None if it is not found."""
    url = API + os.environ["GITHUB_REPOSITORY"] + path
    headers = {
        "Authorization": "Bearer " + os.environ["GITHUB_TOKEN"],
        "Accept": "application/vnd.github+json",
    }
    try:
        with urllib.request.urlopen(urllib.request.Request(url, method=method, headers=headers)) as response:
            body = response.read()
    except urllib.error.HTTPError as e:
        if e.code in NOT_FOUND:
            return None
        raise
    return json.loads(body) if body else {}


def main() -> None:
    """Deletes the release and the tag given on the command line."""
    parser = argparse.ArgumentParser(
        description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter
    )
    parser.add_argument("tag", help="tag of the release, such as v1.0.0")
    parser.add_argument("--replace", action="store_true", help="delete the release if it exists")
    args = parser.parse_args()

    release = request("GET", f"/releases/tags/{args.tag}")
    if release:
        if not args.replace:
            sys.exit(f"Release {args.tag} already exists; run again with 'replace' to rebuild it")
        request("DELETE", f"/releases/{release['id']}")
        print(f"release {args.tag} deleted")
    if request("DELETE", f"/git/refs/tags/{args.tag}") is not None:
        print(f"tag {args.tag} deleted")


if __name__ == "__main__":
    main()
