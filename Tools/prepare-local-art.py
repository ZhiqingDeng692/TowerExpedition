"""Download the two free art packs for the optional, local garden preview.

Uses official free-download endpoints; no login, payment or third-party mirrors.
Run from any directory: python Tools/prepare-local-art.py
With existing build/asset-downloads/{sprout,slimes}.zip: add --from-cache.
Source pixels remain unchanged. Read Docs/C/art-preview.md for credit and terms.
"""

import argparse
import hashlib
from html.parser import HTMLParser
import http.cookiejar
import json
from pathlib import Path
import urllib.parse
import urllib.request
import zipfile


ROOT = Path(__file__).resolve().parent.parent
PACKS = [
    ("sprout", "https://cupnooble.itch.io/sprout-lands-asset-pack", "Cup Nooble", {
        "Sprout Lands - Sprites - Basic pack/Characters/Basic Charakter Spritesheet.png": "sprout/player.png",
        "Sprout Lands - Sprites - Basic pack/Tilesets/Grass.png": "sprout/grass.png",
        "Sprout Lands - Sprites - Basic pack/Objects/Basic_Grass_Biom_things.png": "sprout/decorations.png",
        "Sprout Lands - Sprites - Basic pack/read_me.txt": "sprout/read_me.txt",
    }),
    ("slimes", "https://faultbox.itch.io/slimes", "Faultbox", {
        "PocketWitch-Slimes_v2.1/Slimes/pink slime/slime_pink_front.png": "pocket-witch/slime-pink.png",
        "PocketWitch-Slimes_v2.1/Mushrooms/Red Mushroom/mushroom_red_front.png": "pocket-witch/mushroom-red.png",
        "PocketWitch-Slimes_v2.1/license.txt": "pocket-witch/license.txt",
        "PocketWitch-Slimes_v2.1/READ ME.txt": "pocket-witch/READ ME.txt",
    }),
]


class DownloadPage(HTMLParser):
    def __init__(self, markup):
        super().__init__()
        self.csrf = ""
        self.uploads = set()
        self.feed(markup)

    def handle_starttag(self, tag, attrs):
        values = dict(attrs)
        if tag == "meta" and values.get("name") == "csrf_token":
            self.csrf = values.get("content", values.get("value", ""))
        if values.get("data-upload_id"):
            self.uploads.add(values["data-upload_id"])


def fetch_archive(url, archive):
    opener = urllib.request.build_opener(urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
    opener.addheaders = [("User-Agent", "TowerExpedition-local-art-preview/1.0")]

    def request(address, data=None):
        encoded = urllib.parse.urlencode(data).encode() if data is not None else None
        with opener.open(address, encoded, timeout=60) as response:
            return response.read()

    page = DownloadPage(request(url).decode("utf-8"))
    info = json.loads(request(url + "/download_url", {"csrf_token": page.csrf}))
    download = DownloadPage(request(info["url"]).decode("utf-8"))
    # Free download pages currently expose a single downloadable archive.
    # Stop rather than guessing if a creator changes the listing.
    if len(download.uploads) != 1:
        raise RuntimeError("Free download list changed; download the basic/free pack manually.")
    upload = next(iter(download.uploads))
    file_info = json.loads(request(url + "/file/" + upload, {"csrf_token": download.csrf or page.csrf}))
    archive.write_bytes(request(file_info["url"]))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--from-cache", action="store_true")
    args = parser.parse_args()
    cache = ROOT / "build/asset-downloads"
    destination = ROOT / "Resources/LocalPreview"
    cache.mkdir(parents=True, exist_ok=True)
    destination.mkdir(parents=True, exist_ok=True)
    manifest = []
    for name, url, author, files in PACKS:
        archive = cache / (name + ".zip")
        if not args.from_cache:
            fetch_archive(url, archive)
        with zipfile.ZipFile(archive) as source:
            # Read named members only; do not extract arbitrary archive paths.
            for original, relative in files.items():
                data = source.read(original)
                target = destination / relative
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(data)
                manifest.append({"file": relative, "original": original, "author": author, "source": url,
                                 "sha256": hashlib.sha256(data).hexdigest(), "modification": "renamed only"})
        print("Prepared local pack:", name)
    (destination / "manifest.json").write_text(json.dumps(manifest, ensure_ascii=False, indent=2), encoding="utf-8")
    print("Original pixels and included license files preserved in Resources/LocalPreview.")


if __name__ == "__main__":
    main()
