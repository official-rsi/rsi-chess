/*
  Stockfish, a UCI chess playing engine derived from Glaurung 2.1
  Copyright (C) 2004-2026 The Stockfish developers (see AUTHORS file)

  Stockfish is free software: you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation, either version 3 of the License, or
  (at your option) any later version.

  Stockfish is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "movepick.h"

#include <algorithm>  // IWYU pragma: keep
#include <array>
#include <cassert>
#include <limits>

#include "bitboard.h"
#include "misc.h"
#include "position.h"

namespace Stockfish {

enum Stages : i8 {
    TT,
    INIT_FIRST_STAGE,

    GOOD_CAPTURE,
    GOOD_QUIET,
    BAD_CAPTURE,
    BAD_QUIET,

    QSEARCH,

    EVASION,

    PROBCUT,
};

namespace {

// Fold the move-ordering weights into the lookup tables at compile time.
template<int Scale>
constexpr auto ScaledPieceValue = [] {
    std::array<int, PIECE_NB> values{};
    for (int i = 0; i < PIECE_NB; ++i)
        values[i] = Scale * PieceValue[i];
    return values;
}();

// Quiet moves with a score above this one are tried before the bad captures
constexpr int GoodQuietThreshold = -14000;

// The key of a move is KeyScale * score - index in the list. Descending keys therefore mean
// descending scores, and the order of generation among equal scores. This needs scores below 2^23,
// the largest ones are 2^20 + the value of a queen.
constexpr int KeyShift = 8;
constexpr int KeyScale = 1 << KeyShift;
constexpr int NoKey    = std::numeric_limits<int>::min();
static_assert(KeyScale >= MAX_MOVES);

constexpr int make_key(int score, int index) { return KeyScale * score - index; }
constexpr int index_of(int key) { return -key & (KeyScale - 1); }
constexpr int score_of(int key) { return (key + KeyScale - 1) >> KeyShift; }

}  // namespace


// Constructors of the MovePicker class. As arguments, we pass information
// to decide which class of moves to emit, to help sorting the (presumably)
// good moves first, and how important move ordering is at the current node.

// MovePicker constructor for the main search and for the quiescence search
MovePicker::MovePicker(const Position&              p,
                       Move                         ttm,
                       Depth                        d,
                       const ButterflyHistory*      mh,
                       const LowPlyHistory*         lph,
                       const CapturePieceToHistory* cph,
                       const PieceToHistory**       ch,
                       const SharedHistories*       sh,
                       int                          pl) :
    pos(p),
    mainHistory(mh),
    lowPlyHistory(lph),
    captureHistory(cph),
    continuationHistory(ch),
    sharedHistory(sh),
    ttMove(ttm),
    depth(d),
    ply(pl) {

    first_stage = pos.checkers() ? EVASION : depth > 0 ? GOOD_CAPTURE : QSEARCH;

    stage = ttm && pos.legal(ttm) ? TT : INIT_FIRST_STAGE;
}

// MovePicker constructor for ProbCut: we generate captures with Static Exchange
// Evaluation (SEE) greater than or equal to the given threshold.
MovePicker::MovePicker(const Position& p, Move ttm, int th, const CapturePieceToHistory* cph) :
    pos(p),
    captureHistory(cph),
    ttMove(ttm),
    threshold(th) {

    assert(!pos.checkers());

    first_stage = PROBCUT;
    stage       = ttm && pos.capture_stage(ttm) && pos.legal(ttm) ? TT : INIT_FIRST_STAGE;
}

// Generates the moves and assigns a numerical value to each, used for ordering.
// Captures are ordered by Most Valuable Victim (MVV), preferring captures
// with a good history. Quiet moves are ordered using the history tables.
template<GenType Type>
sf_never_inline void MovePicker::generate_and_score() {

    static_assert(Type == CAPTURES || Type == QUIETS || Type == EVASIONS, "Wrong type");

    const Color us = pos.side_to_move();

    [[maybe_unused]] Bitboard threatByLesser[KING + 1];
    if constexpr (Type == QUIETS)
    {
        threatByLesser[PAWN]   = 0;
        threatByLesser[KNIGHT] = threatByLesser[BISHOP] = pos.threats_by(PAWN);
        threatByLesser[ROOK] =
          pos.threats_by(KNIGHT) | pos.threats_by(BISHOP) | threatByLesser[KNIGHT];
        threatByLesser[QUEEN] = pos.threats_by(ROOK) | threatByLesser[ROOK];
        threatByLesser[KING]  = 0;
    }

    size = int(generate<Type>(pos, moves) - moves);

    [[maybe_unused]] const Bitboard threats =
      Type == CAPTURES && size ? pos.threats_by(ALL_PIECES) : 0;

    const auto* mainHist = Type != CAPTURES ? &(*mainHistory)[us] : nullptr;
    const auto* pawnHist = Type == QUIETS ? &sharedHistory->pawn_entry(pos) : nullptr;
    const auto* ch0      = Type != CAPTURES ? continuationHistory[0] : nullptr;
    const auto* ch1      = Type == QUIETS ? continuationHistory[1] : nullptr;
    const auto* ch2      = Type == QUIETS ? continuationHistory[2] : nullptr;
    const auto* ch3      = Type == QUIETS ? continuationHistory[3] : nullptr;
    const auto* ch5      = Type == QUIETS ? continuationHistory[5] : nullptr;
    const auto* lph =
      Type == QUIETS && ply < LOW_PLY_HISTORY_SIZE ? &(*lowPlyHistory)[ply] : nullptr;

    int best = NoKey;
    for (int i = 0; i < size; ++i)
    {
        const Move      m             = moves[i];
        const Square    from          = m.from_sq();
        const Square    to            = m.to_sq();
        const Piece     pc            = pos.moved_piece(m);
        const PieceType pt            = type_of(pc);
        const Piece     capturedPiece = pos.piece_on(to);

        int value;

        if constexpr (Type == CAPTURES)
            value =
              capture_entry(*captureHistory, pos, m, threats) + ScaledPieceValue<7>[capturedPiece];

        else if constexpr (Type == QUIETS)
        {
            // histories
            value = 2 * (*mainHist)[m.raw()];
            value += 2 * (*pawnHist)[pc][to];
            value += (*ch0)[pc][to];
            value += (*ch1)[pc][to];
            value += (*ch2)[pc][to];
            value += (*ch3)[pc][to];
            value += (*ch5)[pc][to];

            // penalty for moving to a square threatened by a lesser piece
            // or bonus for escaping an attack by a lesser piece.
            const int delta = bool(threatByLesser[pt] & from) - bool(threatByLesser[pt] & to);
            value += ScaledPieceValue<20>[pt] * delta;

            if (lph)
                value += 8 * (*lph)[m.raw()] / (1 + ply);

            // bonus for checks
            if ((pos.check_squares(pt) & to) && pos.see_ge(m, -75))
                value += 16384;
        }

        else  // Type == EVASIONS
        {
            if (pos.capture_stage(m))
                value = PieceValue[capturedPiece] + (1 << 20);
            else
                value = (*mainHist)[m.raw()] + (*ch0)[pc][to];
        }

        keys[i] = make_key(value, i);
        best    = std::max(best, keys[i]);
    }

    finish_keys<Type == QUIETS ? QuietBlock : CaptureBlock>(best);
}

// To be called when the keys have been written. The largest one is found on the way: to read them
// back in blocks at once would have to wait until the CPU has stored all of them.
template<int Block>
void MovePicker::finish_keys(int largest) {
    std::fill_n(keys + size, Block, NoKey);  // the last block is read as a whole
    nextKey = largest;
}

// Takes the best move out of the list and finds the one after it. On average only a few moves are
// picked from a list, so this costs less than sorting it.
template<int Block>
Move MovePicker::pick_best() {

    const int  key  = nextKey;
    const Move move = moves[index_of(key)];

    // Taken as unsigned numbers, the differences to the smaller keys are larger than all others.
    // There always is a smaller key, since the last one that is read is NoKey. A loop that counts
    // the blocks instead would be vectorized across them by GCC 11, which is very slow.
    u32        largest = 0;
    const int* block   = keys;
    const auto look_at = [&](int i) { largest = std::max(largest, u32(block[i]) - u32(key)); };
    do
        if constexpr (Block <= 16)
            // GCC would unroll so short a loop completely, and then not vectorize it
            ROLLED_FOR (int i = 0; i < Block; ++i)
                look_at(i);
        else
            for (int i = 0; i < Block; ++i)
                look_at(i);
    while ((block += Block)[-1] != NoKey);

    nextKey = int(largest + u32(key));
    return move;
}

// Returns the next capture or evasion satisfying a predicate function.
// This never returns the TT move, as it was emitted before.
template<typename Pred>
sf_never_inline Move MovePicker::select(Pred filter) {

    while (nextKey != NoKey)
    {
        const int  score = score_of(nextKey);
        const Move move  = pick_best<CaptureBlock>();

        if (move != ttMove && filter(move, score))
            return move;
    }

    return Move::none();
}

// Returns the next one of the good or of the bad quiet moves, i.e. of those with a score above
// GoodQuietThreshold and of the others. This never returns the TT move.
sf_never_inline Move MovePicker::next_quiet(bool good) {

    // Moves with at least this score are picked in descending order, those below it are not ordered
    const int limit = -3560 * depth;

    while (score_of(nextKey) >= (good ? std::max(limit, GoodQuietThreshold + 1) : limit))
        if (const Move move = pick_best<QuietBlock>(); move != ttMove)
            return move;

    if (good && limit <= GoodQuietThreshold)
        return Move::none();

    // Every move that has been picked makes room for the first one that has not. This is only to
    // keep the others in the order that the partial insertion sort of earlier versions left them in.
    if (unordered < 0)
    {
        // First look for the gaps, without a branch, as it can't be predicted where they are
        int gaps[MAX_MOVES], count = 0;
        for (int i = 0; i < size; ++i)
        {
            gaps[count] = i;
            count += keys[i] > nextKey;
        }
        for (int i = 0; i < count; ++i)
        {
            keys[gaps[i]]  = keys[i];
            moves[gaps[i]] = moves[i];
        }
        unordered = nextUnordered = count;
    }

    while (nextUnordered < size)
    {
        const int i = nextUnordered++;
        if ((score_of(keys[i]) > GoodQuietThreshold) == good && moves[i] != ttMove)
            return moves[i];
    }

    nextUnordered = unordered;  // once more for the bad ones
    return Move::none();
}

// This is the most important method of the MovePicker class. We emit one
// new legal move on every call until there are no more moves left,
// picking the move with the highest score from a list of generated moves.
// What it calls is never inlined, so that it stays small enough to be inlined into the search
// itself: there the CPU predicts the jump to the current stage much better.
Move MovePicker::next_move() {

dispatch:
    switch (stage)
    {

    case TT :
        stage = INIT_FIRST_STAGE;
        return ttMove;

    case INIT_FIRST_STAGE :
        if (first_stage == EVASION)
            generate_and_score<EVASIONS>();
        else
            generate_and_score<CAPTURES>();

        stage = first_stage;
        if (first_stage != GOOD_CAPTURE)
            goto dispatch;
        [[fallthrough]];

    case GOOD_CAPTURE :
        if (const Move move = select([&](Move m, int score) {
                if (pos.see_ge(m, -score / 18))
                    return true;
                badCaptures[badCaptureCount++] = m;
                return false;
            }))
            return move;

        if (!skipQuiets)
            generate_and_score<QUIETS>();

        stage = GOOD_QUIET;
        [[fallthrough]];

    case GOOD_QUIET :
        if (!skipQuiets)
            if (const Move move = next_quiet(true))
                return move;

        stage = BAD_CAPTURE;
        [[fallthrough]];

    case BAD_CAPTURE :
        if (nextBadCapture < badCaptureCount)
            return badCaptures[nextBadCapture++];

        stage = BAD_QUIET;
        [[fallthrough]];

    case BAD_QUIET :
        return skipQuiets ? Move::none() : next_quiet(false);

    case QSEARCH :
    case EVASION :
        return select([](Move, int) { return true; });

    case PROBCUT :
        return select([&](Move m, int) { return pos.see_ge(m, threshold); });

    default :
        assert(false);
        sf_unreachable();
    }
}

}  // namespace Stockfish
