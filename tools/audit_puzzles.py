#!/usr/bin/env python3

import collections
import hashlib
import json
import re
import subprocess
import sys
from pathlib import Path

WORK = Path(__file__).resolve().parent.parent
REPO = WORK / "upstream" / "opensudoku"
OUT = WORK / "audit" / "puzzles"

BASE = "3.9.2"
REF = "5.1.1"

OLD_PATH = (
    "app/src/main/java/org/moire/opensudoku/"
    "db/DatabaseHelper.java"
)
NEW_PATH = "app/src/main/assets/starter.txt"

FULL = (1 << 9) - 1


def git(*args):
    return subprocess.check_output(
        ["git", "-C", str(REPO), *args],
        text=True
    )


def source(tag, path):
    return git("show", f"{tag}:{path}")


def solve(puzzle, limit=2):
    if not re.fullmatch(r"[0-9]{81}", puzzle):
        return "invalid-format", []

    board = [int(x) for x in puzzle]
    rows = [0] * 9
    cols = [0] * 9
    boxes = [0] * 9
    solutions = []

    for i, value in enumerate(board):
        if not value:
            continue

        r, c = divmod(i, 9)
        b = (r // 3) * 3 + c // 3
        bit = 1 << (value - 1)

        if (rows[r] | cols[c] | boxes[b]) & bit:
            return "conflicting-clues", []

        rows[r] |= bit
        cols[c] |= bit
        boxes[b] |= bit

    def search():
        if len(solutions) >= limit:
            return

        best = -1
        best_mask = 0
        best_count = 10

        for i, value in enumerate(board):
            if value:
                continue

            r, c = divmod(i, 9)
            b = (r // 3) * 3 + c // 3

            mask = FULL & ~(
                rows[r] | cols[c] | boxes[b]
            )

            count = mask.bit_count()

            if count == 0:
                return

            if count < best_count:
                best = i
                best_mask = mask
                best_count = count

                if count == 1:
                    break

        if best == -1:
            solutions.append(
                "".join(map(str, board))
            )
            return

        r, c = divmod(best, 9)
        b = (r // 3) * 3 + c // 3

        mask = best_mask

        while mask and len(solutions) < limit:
            bit = mask & -mask
            mask ^= bit

            board[best] = bit.bit_length()

            rows[r] |= bit
            cols[c] |= bit
            boxes[b] |= bit

            search()

            rows[r] ^= bit
            cols[c] ^= bit
            boxes[b] ^= bit

            board[best] = 0

    search()

    if not solutions:
        return "unsolvable", []

    if len(solutions) > 1:
        return "multiple-solutions", solutions

    return "unique", solutions


def verify_solution(puzzle, solution):
    if not re.fullmatch(r"[1-9]{81}", solution):
        return False

    expected = set("123456789")

    for given, value in zip(puzzle, solution):
        if given != "0" and given != value:
            return False

    for r in range(9):
        if set(solution[r*9:r*9+9]) != expected:
            return False

    for c in range(9):
        if set(solution[c::9]) != expected:
            return False

    for br in range(0, 9, 3):
        for bc in range(0, 9, 3):
            box = {
                solution[r*9+c]
                for r in range(br, br+3)
                for c in range(bc, bc+3)
            }
            if box != expected:
                return False

    return True


print("=== INDEPENDENT SOLVER SELF-TEST ===")

known = (
    "534678912672195348198342567"
    "859761423426853791713924856"
    "961537284287419635345286179"
)

cases = [
    ("completed", known, "unique"),
    ("one blank", "0" + known[1:], "unique"),
    ("empty", "0" * 81, "multiple-solutions"),
    ("conflict", "55" + "0" * 79,
     "conflicting-clues"),
    ("malformed", "123", "invalid-format"),
]

for name, puzzle, expected in cases:
    status, solutions = solve(puzzle)

    assert status == expected, (name, status)

    for solution in solutions:
        assert verify_solution(puzzle, solution)

    print(f"{name}: PASS")


print("\n=== EXTRACT ORIGINAL COLLECTION ===")

old_text = source(BASE, OLD_PATH)

pattern = re.compile(
    r'insertSudoku\s*\(\s*db\s*,\s*'
    r'(\d+)\s*,\s*(\d+)\s*,\s*'
    r'"([^"]+)"\s*,\s*"([0-9]{81})"\s*\)'
)

records = []

for folder, number, name, puzzle in pattern.findall(
    old_text
):
    difficulty = re.sub(r"\d+$", "", name).lower()

    records.append({
        "id": f"classic-{number}",
        "collection": "classic",
        "difficulty": difficulty,
        "name": name,
        "folder": folder,
        "puzzle": puzzle,
        "source_release": BASE,
        "source_path": OLD_PATH
    })

old_count = len(records)

print("Classic puzzles extracted:", old_count)

print("\n=== EXTRACT STARTER COLLECTION ===")

new_text = source(REF, NEW_PATH)
new_count = 0

for line_number, line in enumerate(
    new_text.splitlines(), 1
):
    line = line.strip()

    if not line or line.startswith("#"):
        continue

    fields = line.split()

    if (
        len(fields) < 6
        or not re.fullmatch(r"[0-9]{81}", fields[1])
    ):
        raise ValueError(
            f"Unexpected starter format at "
            f"line {line_number}: {line}"
        )

    new_count += 1

    records.append({
        "id": f"starter-{new_count:03d}",
        "collection": "starter",
        "difficulty": fields[0],
        "puzzle": fields[1],
        "rating_fields": fields[2:],
        "source_release": REF,
        "source_path": NEW_PATH,
        "source_line": line_number
    })

print("Starter puzzles extracted:", new_count)

print("\n=== VALIDATE ALL PUZZLES ===")

counts = collections.Counter()
difficulty_counts = collections.Counter()
seen = {}
duplicates = []
failures = []
accepted = []

for index, record in enumerate(records, 1):
    puzzle = record["puzzle"]
    status, solutions = solve(puzzle)

    counts[(record["collection"], status)] += 1

    difficulty_counts[
        (record["collection"], record["difficulty"])
    ] += 1

    if puzzle in seen:
        duplicates.append({
            "first": seen[puzzle],
            "duplicate": record["id"]
        })
    else:
        seen[puzzle] = record["id"]

    if status == "unique":
        solution = solutions[0]

        if not verify_solution(puzzle, solution):
            raise RuntimeError(
                f"Invalid solver result: {record['id']}"
            )

        record["solution"] = solution
        record["clues"] = 81 - puzzle.count("0")
        accepted.append(record)

    else:
        failures.append({
            "id": record["id"],
            "status": status
        })

    if index % 25 == 0 or index == len(records):
        print(f"Validated {index}/{len(records)}")

print("\n=== DIFFICULTY DISTRIBUTION ===")

for (collection, difficulty), count in sorted(
    difficulty_counts.items()
):
    print(f"{collection:10} {difficulty:15} {count:4}")

print("\n=== SOLUTION VALIDATION RESULTS ===")

for (collection, status), count in sorted(
    counts.items()
):
    print(f"{collection:10} {status:22} {count:4}")

print("\n=== EXACT DUPLICATES ===")
print("Duplicate puzzle records:", len(duplicates))

for duplicate in duplicates:
    print(duplicate)

print("\n=== VALIDATION FAILURES ===")
print("Failed puzzles:", len(failures))

for failure in failures:
    print(failure)

print("\n=== WRITE AUDIT ARTIFACTS ===")

OUT.mkdir(parents=True, exist_ok=True)

report = {
    "classic_count": old_count,
    "starter_count": new_count,
    "total_count": len(records),
    "unique_solution_count": len(accepted),
    "distinct_puzzle_count": len(seen),
    "duplicates": duplicates,
    "failures": failures,
    "upstream_commits": {
        BASE: git("rev-parse", f"{BASE}^{{commit}}").strip(),
        REF: git("rev-parse", f"{REF}^{{commit}}").strip()
    }
}

artifacts = {
    "validated-candidates.json": accepted,
    "audit-report.json": report
}

for name, data in artifacts.items():
    path = OUT / name

    path.write_text(
        json.dumps(data, indent=2) + "\n",
        encoding="utf-8"
    )

    digest = hashlib.sha256(path.read_bytes()).hexdigest()

    print(f"{digest}  {path.name}")

print("\n=== FINAL AUDIT SUMMARY ===")
print("Total candidates:", len(records))
print("Uniquely solvable:", len(accepted))
print("Distinct puzzles:", len(seen))
print("Exact duplicates:", len(duplicates))
print("Failures:", len(failures))

if old_count != 90 or new_count != 200 or failures:
    print("Puzzle audit requires review")
    sys.exit(1)

print("Mathematical puzzle validation: PASS")
print("Redistribution approval: PENDING")
