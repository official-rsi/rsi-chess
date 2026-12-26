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

#include "pp_3wide.h"

#include <algorithm>
#include <array>
#include <initializer_list>

#include "../../bitboard.h"
#include "../../misc.h"
#include "../../position.h"
#include "../../types.h"
#include "../nnue_common.h"

namespace Stockfish::Eval::NNUE::Features {

// The numbers of the rows for White if the first pawn is white, ^ 1 if it is black. A pair can be
// looked up from both of its pawns, that leads to the same row.
struct PairLUT {
    // [different colors][first pawn][second pawn], squares as the side of each pawn sees them.
    // Zero for what is no pair.
    std::array<std::array<std::array<u16, SQUARE_NB>, SQUARE_NB>, 2> rows{};
    IndexType                                                        end = PP_3Wide::IndexBase;
};

constexpr PairLUT pair_lut = [] {
    PairLUT lut{};

    for (int mixed : {0, 1})
        for (int a = SQ_A2; a <= SQ_H7; ++a)
            for (int b = SQ_A2; b <= SQ_H7; ++b)
            {
                const int files = (a & 7) - (b & 7);
                if (files < -1 || files > 1 || (a == b && !mixed) || lut.rows[mixed][a][b])
                    continue;

                // A block of four rows: the pair and its mirror image, from both of its pawns.
                // The halves of every other block are exchanged.
                const auto set = [&](int first, int second, int row) {
                    if (!lut.rows[mixed][first][second])
                        lut.rows[mixed][first][second] = u16(lut.end + (row ^ (lut.end / 2 & 2)));
                };
                set(a, b, 0);
                set(b, a, mixed);
                set(a ^ 7, b ^ 7, 2);
                set(b ^ 7, a ^ 7, 2 + mixed);
                lut.end += 4;
            }

    return lut;
}();

static_assert(pair_lut.end == PP_3Wide::IndexBase + PP_3Wide::RowCount);

std::vector<u16> PP_3Wide::features_of_rows() {
    std::vector<u16> features(RowCount);

    // Number of a pawn for White with her king on the files e to h, the square as its side sees it
    const auto pawn_id = [](int color, int square) {
        return color == WHITE ? square - SQ_A2 : 48 + (square ^ 56) - SQ_A2;
    };

    for (int color : {WHITE, BLACK})
        for (int mixed : {0, 1})
            for (int a = SQ_A2; a <= SQ_H7; ++a)
                for (int b = SQ_A2; b <= SQ_H7; ++b)
                    if (const int row = pair_lut.rows[mixed][a][b])
                        for (int half : {0, 1})
                        {
                            const int id0 = pawn_id(color, a ^ (7 * half));
                            const int id1 = pawn_id(color ^ mixed, b ^ (7 * half));
                            const int hi = std::max(id0, id1), lo = std::min(id0, id1);

                            features[(row ^ color ^ (2 * half)) - IndexBase] =
                              u16(hi * (hi - 1) / 2 + lo);
                        }

    return features;
}

// Calls push(index) for the rows of every pair of the updated pawns with each other and with the
// unchanged ones
template<typename Push>
static void for_each_pair(
  Color perspective, Square ksq, Bitboard updated, Bitboard pawnsW, Bitboard pawnsB, Push&& push) {
    const int      mirror    = OrientTBL[ksq];
    const Bitboard unchanged = (pawnsW | pawnsB) & ~updated;
    for (Bitboard u = updated; u;)
    {
        const Square   a        = pop_lsb(u);
        const Bitboard partners = pawn_pair_bb(a) & (unchanged | u);
        const Color    aCol     = (pawnsB & a) ? BLACK : WHITE;

        const auto pairs = [&](Bitboard others, Color c) {
            const auto& rows = pair_lut.rows[c != aCol][int(a) ^ mirror ^ (56 * aCol)];
            while (others)
                push(rows[int(pop_lsb(others)) ^ mirror ^ (56 * c)] ^ aCol ^ perspective);
        };

        pairs(pawnsB & partners, BLACK);
        pairs(pawnsW & partners, WHITE);
    }
}

void PP_3Wide::list_active_rows(Color                   perspective,
                                const Position&         pos,
                                const ThreatWeightType* weights,
                                RowLists&               lists) {
    const Bitboard white = pos.pieces(WHITE, PAWN);
    const Bitboard black = pos.pieces(BLACK, PAWN);

    for_each_pair(perspective, pos.square<KING>(perspective), white | black, white, black,
                  [&](IndexType index) { lists.push(RowLists::row(weights, index), true); });
}

void PP_3Wide::list_changed_rows(Color                   perspective,
                                 Square                  ksq,
                                 const DiffType&         diff,
                                 const ThreatWeightType* weights,
                                 RowLists&               lists,
                                 bool                    takeBack) {
    const Bitboard whiteBefore = diff.before[WHITE];
    const Bitboard blackBefore = diff.before[BLACK];
    const Bitboard whiteAfter  = diff.after[WHITE];
    const Bitboard blackAfter  = diff.after[BLACK];

    if (whiteBefore == whiteAfter && blackBefore == blackAfter)
        return;

    for_each_pair(perspective, ksq, (whiteAfter & ~whiteBefore) | (blackAfter & ~blackBefore),
                  whiteAfter, blackAfter, [&](IndexType index) {
                      lists.push(RowLists::fetched_row(weights, index), !takeBack);
                  });
    for_each_pair(perspective, ksq, (whiteBefore & ~whiteAfter) | (blackBefore & ~blackAfter),
                  whiteBefore, blackBefore, [&](IndexType index) {
                      lists.push(RowLists::fetched_row(weights, index), takeBack);
                  });
}

}  // namespace Stockfish::Eval::NNUE::Features
