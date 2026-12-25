#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

import html
import json
import re
import time
from pathlib import Path

import requests


ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "build-host/photo-work"
META = WORK / "metadata"

META.mkdir(parents=True, exist_ok=True)

API = "https://commons.wikimedia.org/w/api.php"

SEARCHES = {
    "mountains": "mountain landscape",
    "forests": "forest trees moss",
    "waterfalls": "waterfall",
    "coastlines": "coastal cliffs ocean",
    "deserts": "desert canyon sandstone",
    "lakes": "mountain lake reflection",
    "meadows": "wildflower meadow",
    "night-skies": "aurora borealis",
}

EXCLUDED = re.compile(
    r"\b(painting|postcard|illustration|engraving|"
    r"lithograph|watercolour|watercolor|drawing|"
    r"oil on canvas|google art project|"
    r"stamp|poster|artwork|etching)\b",
    re.IGNORECASE,
)

LICENSES = {
    "Public domain": 0,
    "CC0": 0,
    "CC0 1.0": 0,
    "CC BY 4.0": 1,
    "CC BY 3.0": 1,
    "CC BY 2.0": 1,
    "CC BY-SA 4.0": 2,
    "CC BY-SA 3.0": 2,
    "CC BY-SA 2.0": 2,
}

session = requests.Session()

session.headers.update({
    "User-Agent":
        "Sudoku8020/0.4.0 "
        "(interactive Wikimedia Commons asset discovery)"
})


def clean(value):
    value = re.sub(r"<[^>]+>", " ", value or "")
    return " ".join(html.unescape(value).split())


def metadata_value(metadata, name):
    return clean(
        metadata.get(name, {}).get("value", "")
    )


def discover(category, query):
    cache = META / f"{category}-v2-raw.json"

    if cache.exists():
        data = json.loads(cache.read_text())
        print("Using cached search", flush=True)
    else:
        data = None

        for attempt in range(5):
            try:
                response = session.get(
                    API,
                    params={
                        "action": "query",
                        "format": "json",
                        "formatversion": 2,
                        "generator": "search",
                        "gsrsearch": (
                            query
                            + " filetype:bitmap"
                            + ' incategory:"Quality images"'
                        ),
                        "gsrnamespace": 6,
                        "gsrlimit": 30,
                        "prop": "imageinfo",
                        "iiprop":
                            "url|size|mime|sha1|extmetadata",
                        "iiextmetadatalanguage": "en",
                        "maxlag": 5,
                    },
                    timeout=90,
                )

                response.raise_for_status()
                result = response.json()

                if "error" in result:
                    raise RuntimeError(result["error"])

                data = result
                break

            except (
                requests.RequestException,
                RuntimeError,
                ValueError,
            ) as error:
                delay = min(15 * (2 ** attempt), 120)

                print(
                    f"Attempt {attempt + 1}: {error}",
                    flush=True,
                )

                if attempt < 4:
                    print(
                        f"Retrying in {delay} seconds",
                        flush=True,
                    )
                    time.sleep(delay)

        if data is None:
            print("Search deferred", flush=True)
            return []

        cache.write_text(
            json.dumps(
                data,
                indent=2,
                ensure_ascii=False,
            ),
            encoding="utf-8",
        )

    candidates = []

    for page in data.get("query", {}).get("pages", []):
        infos = page.get("imageinfo", [])

        if not infos:
            continue

        info = infos[0]
        metadata = info.get("extmetadata", {})

        description = metadata_value(
            metadata, "ImageDescription"
        )

        if EXCLUDED.search(
            page["title"] + " " + description
        ):
            continue

        if info.get("mime") != "image/jpeg":
            continue

        width = info.get("width", 0)
        height = info.get("height", 0)

        if width < 480 or height < 640:
            continue

        license_name = metadata_value(
            metadata,
            "LicenseShortName"
        )

        if license_name not in LICENSES:
            continue

        artist = metadata_value(metadata, "Artist")
        license_url = metadata_value(
            metadata,
            "LicenseUrl"
        )

        if LICENSES[license_name] != 0:
            if not artist or not license_url:
                continue

        ratio = width / height

        # Fraction of the original photograph
        # retained by a centered 3:4 crop.
        retained = min(
            ratio / 0.75,
            0.75 / ratio
        )

        if retained < 0.40:
            continue

        candidates.append({
            "category": category,
            "title": page["title"],
            "artist": artist,
            "credit": metadata_value(
                metadata, "Credit"
            ),
            "description": metadata_value(
                metadata, "ImageDescription"
            ),
            "attribution": metadata_value(
                metadata, "Attribution"
            ),
            "attribution_required": metadata_value(
                metadata, "AttributionRequired"
            ),
            "restrictions": metadata_value(
                metadata, "Restrictions"
            ),
            "license": license_name,
            "license_url": license_url,
            "source_url": info.get(
                "descriptionurl", ""
            ),
            "original_url": info.get("url", ""),
            "preview_url": info.get("thumburl", ""),
            "source_sha1": info.get("sha1", ""),
            "width": width,
            "height": height,
            "original_bytes": info.get("size", 0),
            "crop_retained": round(retained, 3),
            "license_rank": LICENSES[license_name],
            "review_status": "pending",
        })

    candidates.sort(
        key=lambda item: (
            bool(item["restrictions"]),
            -item["crop_retained"],
            item["license_rank"],
        )
    )

    return candidates[:5]


def main():
    all_candidates = []

    for category, query in SEARCHES.items():
        print(
            f"\n=== {category.upper()} ===",
            flush=True
        )

        candidates = discover(category, query)

        print(
            f"Eligible candidates: {len(candidates)}"
        )

        for index, item in enumerate(candidates, 1):
            item["id"] = f"{category}-{index:02d}"

            print(f"\nID: {item['id']}")
            print(f"Title: {item['title']}")
            print(f"Artist: {item['artist']}")
            print(f"License: {item['license']}")
            print(
                f"Dimensions: "
                f"{item['width']}x{item['height']}"
            )
            print(
                f"Crop retained: "
                f"{item['crop_retained']:.0%}"
            )
            print(f"Source: {item['source_url']}")

            if item["restrictions"]:
                print(
                    "Restrictions:",
                    item["restrictions"]
                )

            all_candidates.append(item)

        time.sleep(5)

    output = META / "background-candidates.json"

    output.write_text(
        json.dumps(
            all_candidates,
            indent=2,
            ensure_ascii=False
        ),
        encoding="utf-8",
    )

    print("\n=== DISCOVERY SUMMARY ===")

    for category in SEARCHES:
        count = sum(
            item["category"] == category
            for item in all_candidates
        )

        print(f"{category:15s} {count}")

    print(f"Total candidates: {len(all_candidates)}")
    print(f"Manifest: {output}")
    print("License review: PENDING")
    print("Photographs bundled: 0")


if __name__ == "__main__":
    main()
