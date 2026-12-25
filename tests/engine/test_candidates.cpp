// SPDX-License-Identifier: GPL-3.0-or-later

#include "board.hpp"
#include "candidates.hpp"
#include "validation.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace sudoku8020;

namespace {

int passed = 0;
int failed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++passed;
        std::cout << "PASS: " << name << '\n';
    } else {
        ++failed;
        std::cerr << "FAIL: " << name << '\n';
    }
}

NoteMask maskOf(std::string_view digits) {
    NoteMask mask = 0;

    for (const auto digit : digits) {
        mask |= digitMask(digit - '0');
    }

    return mask;
}

} // namespace

int main() {
    const std::string puzzle =
        "530070000"
        "600195000"
        "098000060"
        "800060003"
        "400803001"
        "700020006"
        "060000280"
        "000419005"
        "000080079";

    Board board;

    check(digitMask(1) == 1,
          "Digit one maps to first bit");

    check(digitMask(9) == 256,
          "Digit nine maps to ninth bit");

    check(digitMask(0) == 0,
          "Zero has no candidate bit");

    check(digitMask(-1) == 0,
          "Negative digit rejected");

    check(digitMask(10) == 0,
          "Digit above nine rejected");

    check(maskOf("123456789") == AllNotes,
          "All nine digits fit in nine bits");

    check(noteCount(0) == 0,
          "Empty mask contains no digits");

    check(noteCount(AllNotes) == 9,
          "Full mask contains nine digits");

    check(noteCount(maskOf("249")) == 3,
          "Sparse mask count");

    check(noteCount(0xFFFF) == 9,
          "Ignore bits outside note range");

    check(containsDigit(maskOf("249"), 4),
          "Detect present digit");

    check(!containsDigit(maskOf("249"), 5),
          "Detect absent digit");

    check(!containsDigit(AllNotes, 10),
          "Invalid digit is never present");

    check(candidateMask(board, 0) == AllNotes,
          "Empty board permits all digits");

    bool allBlank = true;

    for (const auto mask : allCandidates(board)) {
        allBlank &= mask == AllNotes;
    }

    check(allBlank,
          "All 81 blank-board candidate masks");

    board.load(puzzle);

    check(candidateMask(board, 0) == 0,
          "Fixed clue has no candidate mask");

    check(candidateMask(board, 2) == maskOf("124"),
          "Known candidate set at row 1 column 3");

    check(candidateMask(board, 3) == maskOf("26"),
          "Known candidate set at row 1 column 4");

    check(candidateMask(board, 40) == maskOf("5"),
          "Detect naked single at center cell");

    check(board.setNotes(2, maskOf("124"))
              == EditResult::Changed,
          "Store pencil marks");

    check(board.cell(2).notes == maskOf("124"),
          "Pencil marks stored correctly");

    check(board.cell(2).empty(),
          "Pencil marks do not fill cell");

    check(board.setNotes(2, maskOf("124"))
              == EditResult::Unchanged,
          "Repeated mask is a no-op");

    check(board.toggleNote(2, 2)
              == EditResult::Changed,
          "Toggle existing pencil mark off");

    check(board.cell(2).notes == maskOf("14"),
          "Existing mark removed");

    check(board.toggleNote(2, 9)
              == EditResult::Changed,
          "Allow manually incorrect pencil mark");

    check(board.cell(2).notes == maskOf("149"),
          "Manual marks independent of candidates");

    check(candidateMask(board, 2) == maskOf("124"),
          "Pencil marks do not affect candidates");

    check(board.setNotes(0, AllNotes)
              == EditResult::FixedCell,
          "Reject marks on original clue");

    check(board.setNotes(81, AllNotes)
              == EditResult::InvalidIndex,
          "Reject invalid note index");

    check(board.setNotes(2, 512)
              == EditResult::InvalidMask,
          "Reject tenth mask bit");

    check(board.setNotes(2, 65536)
              == EditResult::InvalidMask,
          "Reject mask before integer narrowing");

    check(board.toggleNote(2, 0)
              == EditResult::InvalidValue,
          "Reject zero pencil digit");

    check(board.toggleNote(2, 10)
              == EditResult::InvalidValue,
          "Reject oversized pencil digit");

    check(board.cell(2).notes == maskOf("149"),
          "Rejected edits preserve pencil marks");

    check(board.setValue(2, 4)
              == EditResult::Changed,
          "Enter value over pencil marks");

    check(board.cell(2).notes == 0,
          "Number entry clears pencil marks");

    check(board.setNotes(2, AllNotes)
              == EditResult::FilledCell,
          "Reject notes on filled player cell");

    check(candidateMask(board, 2) == 0,
          "Filled player cell has no candidates");

    check(
        candidateMask(
            board,
            2,
            ValueSource::OriginalClues
        ) == maskOf("124"),
        "Original-clue candidates ignore player value"
    );

    board.clear(2);
    board.setNotes(2, AllNotes);

    check(board.clear(2) == EditResult::Changed,
          "Clear operation removes notes-only state");

    check(board.cell(2).notes == 0,
          "Clear removes all pencil marks");

    check(board.clear(2) == EditResult::Unchanged,
          "Clearing empty unmarked cell is a no-op");

    board.setNotes(2, AllNotes);

    check(board.clearNotes(2)
              == EditResult::Changed,
          "Explicit clear-notes operation");

    check(board.clearNotes(2)
              == EditResult::Unchanged,
          "Repeated clear-notes is a no-op");

    board.setNotes(2, AllNotes);

    Board copy = board;
    copy.toggleNote(2, 1);

    check(board.cell(2).notes == AllNotes,
          "Copied pencil marks are independent");

    check(noteCount(copy.cell(2).notes) == 8,
          "Copied board stores modified notes");

    board.reset();

    check(board.cell(2).notes == 0,
          "Reset clears pencil marks");

    check(board.valuesString() == puzzle,
          "Reset preserves original puzzle");

    board = Board{};

    for (std::size_t i = 0; i < CellCount; ++i) {
        board.setNotes(i, AllNotes);
    }

    board.setValue(40, 5);

    check(removePeerNotes(board, 40) == 20,
          "Remove matching marks from exactly 20 peers");

    bool peerNotesCorrect = true;
    bool otherNotesCorrect = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        if (i == 40) {
            continue;
        }

        if (arePeers(40, i)) {
            peerNotesCorrect &=
                board.cell(i).notes ==
                    maskOf("12346789");
        } else {
            otherNotesCorrect &=
                board.cell(i).notes == AllNotes;
        }
    }

    check(peerNotesCorrect,
          "All peers retain eight unrelated marks");

    check(otherNotesCorrect,
          "All non-peers retain nine marks");

    check(removePeerNotes(board, 40) == 0,
          "Repeated peer removal is a no-op");

    check(removePeerNotes(board, 0) == 0,
          "Empty source cell removes no marks");

    check(board.cell(40).value == 5,
          "Peer removal preserves source value");

    check(board.cell(40).notes == 0,
          "Filled source cell remains unmarked");

    board.load(puzzle);
    board.setNotes(2, AllNotes);
    board.setValue(3, 2);

    check(containsDigit(board.cell(2).notes, 2),
          "Ordinary entry does not auto-remove peer notes");

    check(candidateMask(board, 2) == maskOf("14"),
          "Candidates respond to neighboring player value");

    removePeerNotes(board, 3);

    check(!containsDigit(board.cell(2).notes, 2),
          "Optional peer removal removes matching mark");

    board.clear(3);

    check(candidateMask(board, 2) == maskOf("124"),
          "Clearing peer restores legal candidate");

    check(!containsDigit(board.cell(2).notes, 2),
          "Clearing peer does not invent pencil marks");

    board = Board{};

    for (std::size_t i = 1; i < 9; ++i) {
        board.setValue(i, static_cast<int>(i));
    }

    board.setValue(9, 9);

    check(candidateMask(board, 0) == 0,
          "Detect empty cell with no legal candidates");

    check(validate(board).valid(),
          "No-candidate board can be conflict-free");

    bool rejectedIndex = false;

    try {
        candidateMask(board, 81);
    } catch (const std::out_of_range&) {
        rejectedIndex = true;
    }

    check(rejectedIndex,
          "Reject invalid candidate lookup");

    rejectedIndex = false;

    try {
        removePeerNotes(board, 81);
    } catch (const std::out_of_range&) {
        rejectedIndex = true;
    }

    check(rejectedIndex,
          "Reject invalid peer-removal source");

    board.load(puzzle);

    const auto masks = allCandidates(board);

    bool consistent = true;

    for (std::size_t i = 0; i < CellCount; ++i) {
        consistent &=
            masks[i] == candidateMask(board, i);
    }

    check(consistent,
          "Bulk and individual candidate masks agree");

    bool allMasksValid = true;

    for (unsigned int mask = 0; mask <= AllNotes; ++mask) {
        board.setNotes(2, mask);

        if (board.cell(2).notes != mask) {
            allMasksValid = false;
        }

        std::size_t expected = 0;

        for (int digit = 1; digit <= 9; ++digit) {
            if (mask & (1u << (digit - 1))) {
                ++expected;
            }
        }

        if (noteCount(static_cast<NoteMask>(mask))
            != expected) {
            allMasksValid = false;
        }
    }

    check(allMasksValid,
          "All 512 possible note masks verified");

    check(sizeof(Board) == 324,
          "Board retains original 324-byte footprint");

    std::cout
        << "\n=== CANDIDATE AND NOTE TEST SUMMARY ===\n"
        << "Passed: " << passed << '\n'
        << "Failed: " << failed << '\n'
        << "Board size: " << sizeof(Board)
        << " bytes\n";

    return failed == 0
        ? EXIT_SUCCESS
        : EXIT_FAILURE;
}
