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

#if defined(USE_AVX512ICL)
    #include <immintrin.h>
#endif

#include "bitboard.h"
#include "misc.h"
#include "position.h"
#include "search.h"
// IWYU pragma: no_include "syzygy/tbprobe.h"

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

#ifdef USE_AVX512ICL

// The histories by [piece][to] summed up, one row of 64 squares for each type of our pieces
struct alignas(64) QuietSums {
    int rows[PIECE_TYPE_NB][SQUARE_NB];

    // Place of a square in its row, as the unpack instructions leave them
    static constexpr auto Slots = [] {
        std::array<u8, SQUARE_NB> slots{};
        for (int s = 0; s < SQUARE_NB; ++s)
            slots[s] = u8((s & 35) | ((s & 4) << 2) | ((s & 24) >> 1));
        return slots;
    }();

    // The first history counts twice. Other threads may write single entries meanwhile, a load sees
    // each of them either old or new.
    void set_row(PieceType pt, const std::array<const i16*, 6>& histories) {

        const __m512i twoOne = _mm512_set1_epi32(0x00010002);
        const __m512i oneOne = _mm512_set1_epi16(1);

        for (int i = 0; i < SQUARE_NB; i += 32)
        {
            const auto load = [&](int h) { return _mm512_loadu_si512(histories[h] + i); };

            const __m512i h0 = load(0), h1 = load(1), h2 = load(2);
            const __m512i h3 = load(3), h4 = load(4), h5 = load(5);

            __m512i lo = _mm512_madd_epi16(_mm512_unpacklo_epi16(h0, h1), twoOne);
            __m512i hi = _mm512_madd_epi16(_mm512_unpackhi_epi16(h0, h1), twoOne);
            lo         = _mm512_dpwssd_epi32(lo, _mm512_unpacklo_epi16(h2, h3), oneOne);
            hi         = _mm512_dpwssd_epi32(hi, _mm512_unpackhi_epi16(h2, h3), oneOne);
            lo         = _mm512_dpwssd_epi32(lo, _mm512_unpacklo_epi16(h4, h5), oneOne);
            hi         = _mm512_dpwssd_epi32(hi, _mm512_unpackhi_epi16(h4, h5), oneOne);

            _mm512_store_si512(&rows[pt][i], lo);
            _mm512_store_si512(&rows[pt][i + 16], hi);
        }
    }
};

// One bit for each type of piece, so that a byte can hold a set of them
constexpr int type_bit(PieceType pt) { return 128 >> pt; }

// Transposes the bitboards of all types of pieces: byte s of the result is the set of those types
// whose bitboard contains square s.
__m512i types_by_square(const Bitboard* byType) {
    static constexpr auto ByRank = [] {
        std::array<u8, 64> index{};
        for (int i = 0; i < 64; ++i)
            index[i] = u8(8 * (i % 8) + i / 8);
        return index;
    }();

    const __m512i ranks =
      _mm512_permutexvar_epi8(_mm512_loadu_si512(ByRank.data()), _mm512_loadu_si512(byType));
    return _mm512_gf2p8affine_epi64_epi8(_mm512_set1_epi64(0x8040201008040201), ranks, 0);
}

// The values at 16 places of a table, loaded one by one: gather instructions are slower
// on AMD CPUs and, since the microcode updates against Downfall, on Intel CPUs.
template<typename T>
__m512i look_up(const T* table, __m512i places) {
    alignas(64) u32 p[16];
    _mm512_store_si512(p, places);

    const auto at = [&](int i) { return int(table[p[i]]); };

    return _mm512_setr_epi32(at(0), at(1), at(2), at(3), at(4), at(5), at(6), at(7), at(8), at(9),
                             at(10), at(11), at(12), at(13), at(14), at(15));
}

#endif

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
                       const SharedHistories*       sh,
                       const Search::Stack*         stack) :
    pos(p),
    mainHistory(mh),
    lowPlyHistory(lph),
    captureHistory(cph),
    sharedHistory(sh),
    ss(stack),
    ttMove(ttm),
    depth(d) {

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

inline const PieceToHistory& MovePicker::continuation_history(int pliesAgo) const {
    return *(ss - pliesAgo)->continuationHistory;
}

// The histories that are summed up for the quiet moves of a piece, each one a row of 64 squares
inline std::array<const i16*, 6> MovePicker::history_rows(Piece pc) const {

    const auto row = [](const auto& entries) {
        static_assert(sizeof(entries) == sizeof(i16) * SQUARE_NB);
        return reinterpret_cast<const i16*>(&entries);
    };

    return {row(sharedHistory->pawn_entry(pos)[pc]), row(continuation_history(1)[pc]),
            row(continuation_history(2)[pc]),        row(continuation_history(3)[pc]),
            row(continuation_history(4)[pc]),        row(continuation_history(6)[pc])};
}

// The scores of the quiet moves need these rows for every type of piece that we have. Often they are
// not in the first caches, or another thread has written there since, so all of them are requested
// early. Always inline, because GCC 12 and 13 drop the calls of a function that only prefetches.
// Not on x86 CPUs without AVX2: on Ivy Bridge every prefetch takes 43 cycles.
sf_always_inline void MovePicker::prefetch_history_rows() const {

#if !defined(USE_SSE2) || defined(USE_AVX2)
    const Color us = pos.side_to_move();

    for (PieceType pt = PAWN; pt <= KING; ++pt)
    {
        // For a type that we do not have, those of the king once more: this needs no branch
        const Piece pc = make_piece(us, pos.pieces(us, pt) ? pt : KING);

        for (const i16* row : history_rows(pc))
        {
            prefetch(row);
            prefetch(row + SQUARE_NB / 2);
        }
    }
#endif
}

// Generates captures or evasions and assigns a numerical value to each, used for ordering.
// Captures are ordered by Most Valuable Victim (MVV), preferring captures with a good history.
template<GenType Type>
sf_never_inline void MovePicker::generate_and_score() {

    static_assert(Type == CAPTURES || Type == EVASIONS, "Wrong type");

    // The quiet moves come next, unless a capture is good enough
    if (Type == CAPTURES && first_stage == GOOD_CAPTURE)
        prefetch_history_rows();

    size = int(generate<Type>(pos, moves) - moves);

    [[maybe_unused]] const Bitboard threats =
      Type == CAPTURES && size ? pos.threats_by(ALL_PIECES) : 0;

    int best = NoKey;
    for (int i = 0; i < size; ++i)
    {
        const Move   m             = moves[i];
        const Square to            = m.to_sq();
        const Piece  capturedPiece = pos.piece_on(to);

        int value;

        if constexpr (Type == CAPTURES)
            value =
              capture_entry(*captureHistory, pos, m, threats) + ScaledPieceValue<7>[capturedPiece];

        else if (pos.capture_stage(m))
            value = PieceValue[capturedPiece] + (1 << 20);

        else
            value = (*mainHistory)[pos.side_to_move()][m.raw()]
                  + continuation_history(1)[pos.moved_piece(m)][to];

        keys[i] = make_key(value, i);
        best    = std::max(best, keys[i]);
    }
    finish_keys<CaptureBlock>(best);
}

#ifdef USE_AVX512ICL

// Generates the quiet moves and scores them with the histories, 16 at a time.
// Returns the largest key.
int MovePicker::score_quiets() {

    // For each type of piece, those that are worth less
    alignas(64) static constexpr auto LesserTypes = [] {
        std::array<int, PIECE_NB> types{};
        types[KNIGHT] = types[BISHOP] = type_bit(PAWN);
        types[ROOK]                   = types[KNIGHT] | type_bit(KNIGHT) | type_bit(BISHOP);
        types[QUEEN]                  = types[ROOK] | type_bit(ROOK);
        return types;
    }();

    const Color us       = pos.side_to_move();
    const auto& mainHist = (*mainHistory)[us];

    // Adding the histories up by rows reads every cache line once, and all rows at the same time
    QuietSums sums;
    for (PieceType pt = PAWN; pt <= KING; ++pt)
        if (pos.pieces(us, pt))
            sums.set_row(pt, history_rows(make_piece(us, pt)));

    size = int(generate<QUIETS>(pos, moves) - moves);

    // One byte for each square
    const __m512i board   = _mm512_loadu_si512(pos.piece_array().data());
    const __m512i slots   = _mm512_loadu_si512(QuietSums::Slots.data());
    const __m512i threats = types_by_square(pos.all_threats());
    const __m512i checks  = types_by_square(pos.all_check_squares());

    // Both take the index from the lowest bits of each 32-bit lane
    const auto by_square = [](__m512i bytes, __m512i squares) {
        return _mm512_maskz_permutexvar_epi8(0x1111111111111111, squares, bytes);
    };
    const auto by_type = [](const auto& table, __m512i types) {
        return _mm512_permutexvar_epi32(types, _mm512_loadu_si512(table.data()));
    };

    const __m512i lanes = _mm512_cvtepu8_epi32(_mm512_castsi512_si128(AllSquares));
    const __m512i noKey = _mm512_set1_epi32(NoKey);
    __m512i       best  = noKey;

    for (int i = 0; i < size; i += 16)
    {
        const u16     valid = u16(_bzhi_u32(0xFFFF, size - i));
        const __m512i m     = _mm512_maskz_cvtepu16_epi32(
          valid, _mm256_loadu_si256(reinterpret_cast<const __m256i*>(moves + i)));
        const __m512i from = _mm512_srli_epi32(m, Move::FromSqShift);
        const __m512i pt   = _mm512_and_si512(by_square(board, from), _mm512_set1_epi32(7));

        // histories
        const __m512i cell = _mm512_add_epi32(_mm512_slli_epi32(pt, 6), by_square(slots, m));
        const __m512i main = look_up(reinterpret_cast<const i16*>(&mainHist), m);
        __m512i       value =
          _mm512_add_epi32(look_up(&sums.rows[0][0], cell), _mm512_slli_epi32(main, 1));

        // penalty for moving to a square threatened by a lesser piece
        // or bonus for escaping an attack by a lesser piece.
        const __m512i lesser = by_type(LesserTypes, pt);
        const __m512i weight = by_type(ScaledPieceValue<20>, pt);
        const u16     into   = _mm512_test_epi32_mask(by_square(threats, m), lesser);
        const u16     outOf  = _mm512_test_epi32_mask(by_square(threats, from), lesser);
        value                = _mm512_mask_sub_epi32(value, into, value, weight);
        value                = _mm512_mask_add_epi32(value, outOf, value, weight);

        // bonus for checks
        const __m512i typeBit  = _mm512_srlv_epi32(_mm512_set1_epi32(type_bit(NO_PIECE_TYPE)), pt);
        const u16     checking = _mm512_mask_test_epi32_mask(valid, by_square(checks, m), typeBit);
        u32           good     = 0;
        for (u32 b = checking; b; b &= b - 1)
            good |= u32(pos.see_ge(moves[i + lsb(b)], -75)) << lsb(b);
        value = _mm512_mask_add_epi32(value, u16(good), value, _mm512_set1_epi32(16384));

        // make_key()
        const __m512i index = _mm512_add_epi32(lanes, _mm512_set1_epi32(i));
        const __m512i key =
          _mm512_mask_sub_epi32(noKey, valid, _mm512_slli_epi32(value, KeyShift), index);
        _mm512_storeu_si512(keys + i, key);
        best = _mm512_max_epi32(best, key);
    }

    return _mm512_reduce_max_epi32(best);
}

#else

// Generates the quiet moves and scores them with the histories. Returns the largest key.
int MovePicker::score_quiets() {

    const Color us = pos.side_to_move();

    MoveGroup        groups[MAX_GROUPS];
    const MoveGroup* end = generate<QUIETS>(pos, groups);

    Bitboard threatByLesser[KING + 1];
    threatByLesser[PAWN]   = 0;
    threatByLesser[KNIGHT] = threatByLesser[BISHOP] = pos.threats_by(PAWN);
    threatByLesser[ROOK] = pos.threats_by(KNIGHT) | pos.threats_by(BISHOP) | threatByLesser[KNIGHT];
    threatByLesser[QUEEN] = pos.threats_by(ROOK) | threatByLesser[ROOK];
    threatByLesser[KING]  = 0;

    const auto& mainHist = (*mainHistory)[us];

    // Six tables by [piece][to], all read at the same place
    const auto* pawnHist = &sharedHistory->pawn_entry(pos)[NO_PIECE][SQ_A1];
    const auto* ch1      = &continuation_history(1)[NO_PIECE][SQ_A1];
    const auto* ch2      = &continuation_history(2)[NO_PIECE][SQ_A1];
    const auto* ch3      = &continuation_history(3)[NO_PIECE][SQ_A1];
    const auto* ch4      = &continuation_history(4)[NO_PIECE][SQ_A1];
    const auto* ch6      = &continuation_history(6)[NO_PIECE][SQ_A1];

    int n = 0, best = NoKey;

    for (const MoveGroup* group = groups; group != end; ++group)
    {
        const int       start  = n;
        const PieceType pt     = group->pt;
        const usize     row    = SQUARE_NB * usize(make_piece(us, pt));
        const Bitboard  lesser = threatByLesser[pt];

        // bonus for escaping an attack by a lesser piece
        // and penalty for moving to a square threatened by one
        const int weight    = ScaledPieceValue<20>[pt];
        const int escape    = lesser & group->from ? weight : 0;
        const int threats[] = {escape, escape - weight};

        for (Bitboard b = group->targets; b; ++n)
        {
            const usize to   = pop_lsb(b);
            const usize move = group->first + group->step * to;
            const usize cell = row + to;

            int value = 2 * mainHist[move];
            value += 2 * pawnHist[cell];
            value += ch1[cell];
            value += ch2[cell];
            value += ch3[cell];
            value += ch4[cell];
            value += ch6[cell];
            value += threats[lesser >> to & 1];

            moves[n] = Move(u16(move));
            keys[n]  = make_key(value, n);
            best     = std::max(best, keys[n]);
        }

        // Bonus for checks. There are few of them, so they are looked for afterwards: the targets
        // below its square tell the place of a move.
        for (Bitboard b = group->targets & pos.check_squares(pt); b;)
        {
            const Square to = pop_lsb(b);
            const int    i  = start + popcount(group->targets & (square_bb(to) - 1));

            if (pos.see_ge(moves[i], -75))
                best = std::max(best, keys[i] += KeyScale * 16384);
        }
    }

    size = n;
    return best;
}

#endif

template<>
sf_never_inline void MovePicker::generate_and_score<QUIETS>() {

    int best = score_quiets();

    const int ply = ss->ply;
    if (ply < LOW_PLY_HISTORY_SIZE)
    {
        best = NoKey;
        for (int i = 0; i < size; ++i)
        {
            keys[i] += KeyScale * (8 * (*lowPlyHistory)[ply][moves[i].raw()] / (1 + ply));
            best = std::max(best, keys[i]);
        }
    }

    finish_keys<QuietBlock>(best);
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
