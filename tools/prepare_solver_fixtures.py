#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

import collections
import hashlib
import json
import re
from pathlib import Path

WORK = Path(__file__).resolve().parent.parent

source = (
    WORK / "audit" / "puzzles" /
    "validated-candidates.json"
)

destination = (
    WORK / "build-host" /
    "solver-regression.tsv"
)

records = json.loads(source.read_text())

assert len(records) == 290

seen_puzzles = set()
seen_ids = set()

groups = collections.Counter()
original_ids = collections.Counter()

lines = []

for number, record in enumerate(records, 1):
    collection = record["collection"]
    difficulty = record["difficulty"]
    puzzle = record["puzzle"]
    solution = record["solution"]

    original_ids[record["id"]] += 1

    assert re.fullmatch(r"[0-9]{81}", puzzle)
    assert re.fullmatch(r"[1-9]{81}", solution)

    assert puzzle not in seen_puzzles
    seen_puzzles.add(puzzle)

    identifier = f"{collection}-{number:03d}"

    assert identifier not in seen_ids
    seen_ids.add(identifier)

    assert all(
        given == "0" or given == solved
        for given, solved in zip(puzzle, solution)
    )

    groups[(collection, difficulty)] += 1

    lines.append(
        "\t".join([
            identifier,
            collection,
            difficulty,
            puzzle,
            solution
        ])
    )

expected = {
    ("classic", "easy"): 30,
    ("classic", "medium"): 30,
    ("classic", "hard"): 30,
    ("starter", "basic"): 50,
    ("starter", "intermediate"): 50,
    ("starter", "advanced"): 50,
    ("starter", "master"): 50,
}

assert dict(groups) == expected

destination.parent.mkdir(
    parents=True,
    exist_ok=True
)

destination.write_text(
    "\n".join(lines) + "\n",
    encoding="utf-8"
)

print("Fixture records:", len(lines))
print("Distinct puzzles:", len(seen_puzzles))
print("Distinct fixture IDs:", len(seen_ids))

print(
    "Repeated original audit IDs:",
    sum(count - 1 for count in original_ids.values())
)

for (collection, difficulty), count in sorted(
    groups.items()
):
    print(
        f"{collection:10} "
        f"{difficulty:15} "
        f"{count:4}"
    )

print(
    "Fixture SHA256:",
    hashlib.sha256(
        destination.read_bytes()
    ).hexdigest()
)

print("Fixture preparation: PASS")
