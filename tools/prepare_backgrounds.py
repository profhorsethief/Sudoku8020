#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

import hashlib
import io
import json
import time
from pathlib import Path

import requests
from PIL import Image, ImageOps, ImageCms, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "build-host/photo-work"
META = WORK / "metadata"
ORIGINALS = WORK / "originals"
PREPARED = WORK / "prepared"

ORIGINALS.mkdir(parents=True, exist_ok=True)
PREPARED.mkdir(parents=True, exist_ok=True)

SELECTED = {
    "mountains-01": "Ivvavik National Park",
    "forests-01": "Schifferloch Forest",
    "waterfalls-01": "Wei Sawdong Waterfall",
    "coastlines-01": "Twelve Apostles",
    "meadows-01": "Wildflower Meadow",
    "night-skies-01": "Aurora Borealis",
}

session = requests.Session()
session.headers.update({
    "User-Agent":
        "Sudoku8020/0.4.0 "
        "(interactive background preparation)"
})

srgb = ImageCms.ImageCmsProfile(
    ImageCms.createProfile("sRGB")
)

candidates = json.loads(
    (META / "background-candidates.json").read_text()
)

lookup = {
    item["id"]: item
    for item in candidates
}

manifest = []


def sha256(path):
    return hashlib.sha256(
        path.read_bytes()
    ).hexdigest()


def download(item, path):
    if path.exists():
        with Image.open(path) as image:
            image.verify()

        print("Using cached original")
        return

    temporary = path.with_suffix(".part")

    for attempt in range(3):
        try:
            with session.get(
                item["original_url"],
                stream=True,
                timeout=(20, 120),
            ) as response:
                response.raise_for_status()

                with temporary.open("wb") as output:
                    for chunk in response.iter_content(
                        chunk_size=262144
                    ):
                        output.write(chunk)

            with Image.open(temporary) as image:
                image.verify()

            temporary.replace(path)
            return

        except Exception as error:
            temporary.unlink(missing_ok=True)

            print("Download error:", error)

            if attempt == 2:
                raise

            time.sleep(10 * (attempt + 1))


for identifier, label in SELECTED.items():
    item = lookup[identifier]

    original = ORIGINALS / f"{identifier}.jpg"
    output = PREPARED / f"{identifier}.jpg"

    print(f"\n=== {label.upper()} ===", flush=True)
    print("Artist:", item["artist"])
    print("License:", item["license"])
    print("License URL:", item["license_url"])
    print("Source:", item["source_url"])
    print("Attribution:", item["attribution"])
    print("Credit:", item["credit"])
    print("Restrictions:", item["restrictions"])

    download(item, original)

    with Image.open(original) as image:
        assert image.format == "JPEG"

        image = ImageOps.exif_transpose(image)

        original_size = image.size
        profile = image.info.get("icc_profile")

        if profile:
            image = ImageCms.profileToProfile(
                image,
                ImageCms.ImageCmsProfile(
                    io.BytesIO(profile)
                ),
                srgb,
                outputMode="RGB",
            )
        else:
            image = image.convert("RGB")

        image = ImageOps.fit(
            image,
            (480, 640),
            method=Image.Resampling.LANCZOS,
            centering=(0.5, 0.5),
        )

        image.save(
            output,
            format="JPEG",
            quality=85,
            optimize=True,
            progressive=False,
            icc_profile=srgb.tobytes(),
        )

    with Image.open(output) as check:
        assert check.size == (480, 640)
        assert check.mode == "RGB"
        check.verify()

    record = dict(item)

    record.update({
        "display_name": label,
        "filename": output.name,
        "prepared_width": 480,
        "prepared_height": 640,
        "prepared_bytes": output.stat().st_size,
        "original_sha256": sha256(original),
        "prepared_sha256": sha256(output),
        "modifications": (
            "Orientation correction as needed; "
            "center crop to 3:4 aspect ratio; "
            "resize to 480x640; RGB conversion; "
            "JPEG optimization."
        ),
        "review_status": "pending",
    })

    manifest.append(record)

    print("Original dimensions:", original_size)
    print("Prepared dimensions: 480x640")
    print("Prepared bytes:", output.stat().st_size)
    print("SHA256:", record["prepared_sha256"])
    print("Image validation: PASS")

    time.sleep(3)

manifest_path = META / "prepared-backgrounds.json"

manifest_path.write_text(
    json.dumps(
        manifest,
        indent=2,
        ensure_ascii=False,
    ),
    encoding="utf-8",
)

# Generate a contact sheet of the actual prepared images.

sheet = Image.new(
    "RGB",
    (780, 770),
    "#202b30",
)

draw = ImageDraw.Draw(sheet)

for index, record in enumerate(manifest):
    column = index % 3
    row = index // 3

    x = 10 + column * 260
    y = 10 + row * 380

    with Image.open(
        PREPARED / record["filename"]
    ) as image:
        preview = image.resize(
            (240, 320),
            Image.Resampling.LANCZOS,
        )

        sheet.paste(preview, (x, y))

    draw.text(
        (x, y + 327),
        record["display_name"],
        fill="white",
    )

    draw.text(
        (x, y + 345),
        record["id"],
        fill="#b9c9d0",
    )

sheet_path = WORK / "contact-sheet.jpg"

sheet.save(
    sheet_path,
    quality=92,
    optimize=True,
)

total = sum(
    item["prepared_bytes"]
    for item in manifest
)

print("\n=== PREPARATION SUMMARY ===")
print("Photographs:", len(manifest))
print("Total prepared bytes:", total)
print(f"Total prepared KiB: {total / 1024:.1f}")
print("Manifest:", manifest_path)
print("Contact sheet:", sheet_path)
print("License review: PENDING")
print("Photographs bundled: 0")
