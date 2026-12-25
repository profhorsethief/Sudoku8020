// SPDX-License-Identifier: GPL-3.0-or-later
#include "completion_records.hpp"
#include <cstdlib>
#include <iostream>

using namespace sudoku8020;

static int passed = 0;
static int failed = 0;
static void check(bool condition, const char* name)
{
    std::cout << (condition ? "PASS: " : "FAIL: ") << name << '\n';
    condition ? ++passed : ++failed;
}

int main()
{
    CompletionRecords ledger;
    check(ledger.entries().empty(), "Initially empty");
    check(ledger.remember("easy-1", Difficulty::Easy, 30000, 2), "First assisted solve");
    check(ledger.entries().size() == 1, "One distinct completion");
    check(!ledger.entries().at("easy-1").hintFreeMilliseconds, "Assisted is not hint-free");
    check(!ledger.remember("easy-1", Difficulty::Easy, 30000, 2), "Equal attempt is idempotent");
    check(!ledger.remember("easy-1", Difficulty::Easy, 31000, 2), "Slower redo ignored");
    check(ledger.remember("easy-1", Difficulty::Easy, 29000, 3), "Faster assisted solve");
    check(ledger.remember("easy-1", Difficulty::Easy, 29000, 1), "Equal time prefers fewer hints");
    check(ledger.entries().at("easy-1").bestHints == 1, "Tie-break stored");
    check(ledger.remember("easy-1", Difficulty::Easy, 45000, 0), "Slower clean solve retained");
    check(ledger.entries().at("easy-1").bestMilliseconds == 29000 &&
          ledger.entries().at("easy-1").hintFreeMilliseconds == 45000, "Independent personal bests");
    check(ledger.remember("easy-1", Difficulty::Easy, 28000, 0), "Faster clean solve");
    check(ledger.entries().at("easy-1").bestHints == 0 &&
          ledger.entries().at("easy-1").hintFreeMilliseconds == 28000, "Clean solve updates both");
    check(!ledger.remember("easy-1", Difficulty::Hard, 1, 0), "Reject conflicting difficulty");
    check(!ledger.remember("", Difficulty::Easy, 1, 0), "Reject empty ID");
    check(!ledger.remember("bad", Difficulty::Easy, -1, 0), "Reject negative time");
    check(!ledger.remember("bad", Difficulty::Easy, 1, -1), "Reject negative hints");
    check(!ledger.remember("bad", Difficulty::Easy, CompletionRecords::MaxElapsedMilliseconds + 1, 0), "Reject excessive time");
    check(!ledger.remember("bad", Difficulty::Easy, 1, CompletionRecords::MaxHints + 1), "Reject excessive hints");
    check(!ledger.remember("bad", static_cast<Difficulty>(4), 1, 0), "Reject invalid difficulty");
    check(ledger.remember("hard-1", Difficulty::Hard, 0, 0), "Zero-time boundary");
    check(ledger.entries().size() == 2, "Independent puzzle records");
    CompletionRecords full;
    for (std::size_t i = 0; i < CompletionRecords::MaxRecords; ++i)
        full.remember(std::to_string(i), Difficulty::Easy, 100, 0);
    check(full.entries().size() == 290, "Full catalog capacity");
    check(!full.remember("extra", Difficulty::Easy, 1, 0), "Reject capacity overflow");
    check(full.remember("0", Difficulty::Easy, 90, 0), "Existing record still updated at capacity");
    std::cout << "Passed: " << passed << "\nFailed: " << failed << '\n';
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}
