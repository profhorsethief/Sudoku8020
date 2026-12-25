#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later

import hashlib
import json
import re

from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

SOURCE = ROOT / "audit/puzzles/validated-candidates.json"
OUTPUT = ROOT / "assets/puzzles/catalog.json"

EXPECTED_SHA256 = (
    "79faa798fe546094b65826a85aa734afc"
    "812c87d57eff728dd3c64d87842e828"
)

DIFFICULTY_MAP = {
    ("classic", "easy"): "easy",
    ("classic", "medium"): "medium",
    ("classic", "hard"): "hard",
    ("starter", "basic"): "easy",
    ("starter", "intermediate"): "medium",
    ("starter", "advanced"): "hard",
    ("starter", "master"): "expert",
}

REVISIONS = {
    "classic": "86b980b0c253042924a64db8af9e264fcf5b9d4f",
    "starter": "ae045dc3b1fbee67ecee065d369151949656b7ab",
}

EXPECTED_COUNTS = {
    "easy": 80,
    "medium": 80,
    "hard": 80,
    "expert": 50,
}


def validate_solution(puzzle, solution):
    assert re.fullmatch(r"[0-9]{81}", puzzle)
    assert re.fullmatch(r"[1-9]{81}", solution)

    for clue, value in zip(puzzle, solution):
        assert clue == "0" or clue == value

    expected = set("123456789")

    for row in range(9):
        assert set(
            solution[row * 9:row * 9 + 9]
        ) == expected

    for col in range(9):
        assert set(solution[col::9]) == expected

    for box_row in range(3):
        for box_col in range(3):
            values = {
                solution[
                    (box_row * 3 + row) * 9
                    + box_col * 3 + col
                ]
                for row in range(3)
                for col in range(3)
            }

            assert values == expected


def main():
    raw = SOURCE.read_bytes()

    assert hashlib.sha256(raw).hexdigest() == EXPECTED_SHA256

    candidates = json.loads(raw)

    assert len(candidates) == 290

    catalog = []
    ids = set()
    boards = set()

    for record in candidates:
        puzzle_id = record["id"]
        puzzle = record["puzzle"]
        solution = record["solution"]
        collection = record["collection"]
        original_difficulty = record["difficulty"]

        assert puzzle_id not in ids
        assert puzzle not in boards

        ids.add(puzzle_id)
        boards.add(puzzle)

        validate_solution(puzzle, solution)

        clues = sum(value != "0" for value in puzzle)

        assert clues == record["clues"]

        catalog.append({
            "id": puzzle_id,
            "difficulty": DIFFICULTY_MAP[
                collection, original_difficulty
            ],
            "puzzle": puzzle,
            "clues": clues,
            "source": {
                "project": "Open Sudoku",
                "collection": collection,
                "original_difficulty": original_difficulty,
                "release": record["source_release"],
                "revision": REVISIONS[collection],
                "path": record["source_path"],
                "original_name": record.get("name", puzzle_id),
            },
        })

    counts = Counter(
        record["difficulty"] for record in catalog
    )

    assert counts == EXPECTED_COUNTS

    result = {
        "schema_version": 1,
        "catalog_version": 1,
        "distribution_status": "development-review",
        "puzzle_count": len(catalog),
        "puzzles": catalog,
    }

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)

    OUTPUT.write_text(
        json.dumps(
            result,
            ensure_ascii=False,
            separators=(",", ":"),
        ) + "\n",
        encoding="utf-8",
    )

    print("Source inventory checksum: PASS")
    print("Solution consistency: PASS")
    print("Unique identifiers:", len(ids))
    print("Distinct boards:", len(boards))

    print()
    print("Difficulty distribution:")

    for level in EXPECTED_COUNTS:
        records = [
            r for r in catalog
            if r["difficulty"] == level
        ]

        clues = [r["clues"] for r in records]

        print(
            f"{level:8s}: {len(records):3d} puzzles"
            f" | clues {min(clues)}-{max(clues)}"
            f" | mean {sum(clues)/len(clues):.1f}"
        )

    print()
    print("Catalog schema: 1")
    print("Catalog version: 1")
    print("Catalog bytes:", OUTPUT.stat().st_size)
    print(
        "Catalog SHA256:",
        hashlib.sha256(OUTPUT.read_bytes()).hexdigest()
    )
    print("Embedded solutions: NONE")
    print("Distribution review: PENDING")
    print("Catalog generation: PASS")


if __name__ == "__main__":
    main()
