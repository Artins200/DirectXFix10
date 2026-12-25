#!/usr/bin/env python3
"""Create or update the tag release and upload the staged CI assets."""

from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
from urllib.error import HTTPError
from urllib.parse import quote
from urllib.request import Request, urlopen


class ApiError(Exception):
    def __init__(self, code: int, message: str):
        self.code = code
        super().__init__(message)


def main() -> None:
    repo = os.environ["GITHUB_REPOSITORY"]
    tag = os.environ["GITHUB_REF_NAME"]
    token = os.environ["GH_TOKEN"]
    api = f"https://api.github.com/repos/{repo}"
    headers = {
        "Authorization": f"Bearer {token}",
        "Accept": "application/vnd.github+json",
        "X-GitHub-Api-Version": "2022-11-28",
        "User-Agent": "DirectXFix10-CI",
    }

    def request(method: str, url: str, data: bytes | None = None,
                content_type: str | None = None):
        request_headers = dict(headers)
        if content_type:
            request_headers["Content-Type"] = content_type
        req = Request(url, data=data, headers=request_headers, method=method)
        try:
            with urlopen(req, timeout=120) as response:
                body = response.read()
                return json.loads(body) if body else None
        except HTTPError as error:
            detail = error.read().decode("utf-8", errors="replace")
            raise ApiError(
                error.code, f"{method} {url}: HTTP {error.code}: {detail}"
            ) from error

    try:
        release = request("GET", f"{api}/releases/tags/{quote(tag, safe='')}")
    except ApiError as error:
        if error.code != 404:
            raise
        release = None

    if release is None:
        payload = json.dumps({
            "tag_name": tag,
            "name": f"DirectXFix10 {tag}",
            "body": (
                f"DirectXFix10 {tag}: x86/x64 d3d11 compatibility shim "
                "and Inno Setup installer. See README.md for limitations."
            ),
            "draft": False,
            "prerelease": False,
        }).encode("utf-8")
        release = request("POST", f"{api}/releases", payload, "application/json")

    assets = (
        ("release/dxfix-setup.exe", "dxfix-setup.exe"),
        ("release/d3d11-x64.dll", "d3d11-x64.dll"),
        ("release/d3d11-x86.dll", "d3d11-x86.dll"),
    )
    for path, name in assets:
        payload = Path(path).read_bytes()
        expected_digest = "sha256:" + hashlib.sha256(payload).hexdigest()
        for asset in release.get("assets", []):
            if asset["name"] == name:
                request("DELETE", f"{api}/releases/assets/{asset['id']}")
        upload_url = (
            f"https://uploads.github.com/repos/{repo}/releases/{release['id']}"
            f"/assets?name={quote(name, safe='')}"
        )
        uploaded = request("POST", upload_url, payload, "application/octet-stream")
        stored = request("GET", f"{api}/releases/assets/{uploaded['id']}")
        actual_digest = stored.get("digest")
        if actual_digest != expected_digest:
            raise RuntimeError(
                f"Digest mismatch for {name}: expected {expected_digest}, "
                f"got {actual_digest}"
            )
        print(f"Uploaded and verified {name} ({expected_digest})")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:
        message = str(error).replace("%", "%25").replace("\r", "").replace("\n", " ")
        print(f"::error::{message}", flush=True)
        raise SystemExit(1)
