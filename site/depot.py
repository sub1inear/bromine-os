# This Source Code Form is subject to the terms of the Mozilla Public
# License, v. 2.0. If a copy of the MPL was not distributed with this
# file, You can obtain one at https://mozilla.org/MPL/2.0/.

import argparse
import io
import json
import os
import sys
import urllib.request
import zipfile
from pathlib import Path

API = "https://api.github.com"
PAGE_SIZE = 100
BUFFER_SIZE = 64 * 1024
TIMEOUT = 60
PARTIAL_CONTENT = 206
DESCRIPTOR = "template.pros"
BASE_TEMPLATE = "pros.conductor.templates.base_template.BaseTemplate"
SOURCES = Path(__file__).with_name("depots.json")


class RemoteFile(io.RawIOBase):
    def __init__(self, url, size):
        self.size = size
        self.position = 0
        with self.request(url, 0, 0) as response:
            self.url = response.geturl()

    @staticmethod
    def request(url, start, end):
        request = urllib.request.Request(url, headers={"Range": f"bytes={start}-{end}"})
        response = urllib.request.urlopen(request, timeout=TIMEOUT)
        if response.status != PARTIAL_CONTENT:
            response.close()
            raise OSError(f"{url} does not support range requests")
        return response

    def readable(self):
        return True

    def seekable(self):
        return True

    def tell(self):
        return self.position

    def seek(self, offset, whence=io.SEEK_SET):
        if whence == io.SEEK_CUR:
            offset += self.position
        elif whence == io.SEEK_END:
            offset += self.size
        self.position = max(offset, 0)
        return self.position

    def readinto(self, buffer):
        if self.position >= self.size or not len(buffer):
            return 0
        end = min(self.position + len(buffer), self.size) - 1
        with self.request(self.url, self.position, end) as response:
            data = response.read()
        buffer[: len(data)] = data
        self.position += len(data)
        return len(data)


def api(path, token):
    headers = {"Accept": "application/vnd.github+json"}
    if token:
        headers["Authorization"] = f"Bearer {token}"
    request = urllib.request.Request(f"{API}{path}", headers=headers)
    with urllib.request.urlopen(request, timeout=TIMEOUT) as response:
        return json.load(response)


def releases(repository, token):
    page = 1
    while True:
        batch = api(f"/repos/{repository}/releases?per_page={PAGE_SIZE}&page={page}", token)
        if not batch:
            return
        yield from batch
        page += 1


def descriptor(asset):
    raw = RemoteFile(asset["browser_download_url"], asset["size"])
    with zipfile.ZipFile(io.BufferedReader(raw, BUFFER_SIZE)) as archive:
        data = json.loads(archive.read(DESCRIPTOR))
    return data.get("py/state", data)


def entry(asset, names):
    state = descriptor(asset)
    if state.get("name") not in names:
        raise ValueError(f"{DESCRIPTOR} names {state.get('name')!r}")
    return {
        "metadata": {"location": asset["browser_download_url"]},
        "name": state["name"],
        "py/object": BASE_TEMPLATE,
        "supported_kernels": state.get("supported_kernels"),
        "target": state.get("target"),
        "version": state["version"],
    }


def depot(source, token):
    names = source["templates"]
    prefixes = tuple(f"{name}@" for name in names)
    entries = []
    for release in releases(source["repository"], token):
        if release["draft"] or release["prerelease"]:
            continue
        for asset in release["assets"]:
            if not (asset["name"].startswith(prefixes) and asset["name"].endswith(".zip")):
                continue
            try:
                entries.append(entry(asset, names))
            except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
                print(f"warning: skipping {asset['browser_download_url']}: {error}", file=sys.stderr)
    return entries


def main():
    sources = json.loads(SOURCES.read_text(encoding="utf-8"))
    parser = argparse.ArgumentParser(description="Generate depot JSON from GitHub releases.")
    parser.add_argument("output", type=Path, help="directory to write <depot>.json into")
    known = ", ".join(sources)
    parser.add_argument("depots", nargs="*", help=f"depots to generate (default: all of {known})")
    arguments = parser.parse_args()
    unknown = [name for name in arguments.depots if name not in sources]
    if unknown:
        parser.error(f"unknown depot: {', '.join(unknown)}")
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    arguments.output.mkdir(parents=True, exist_ok=True)
    for name in arguments.depots or sources:
        entries = depot(sources[name], token)
        path = arguments.output / f"{name}.json"
        path.write_text(json.dumps(entries, indent=4) + "\n", encoding="utf-8")
        print(f"{path}: {len(entries)} templates")


if __name__ == "__main__":
    main()
