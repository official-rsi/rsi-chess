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

//Definition of input features Full_Threats of NNUE evaluation function

#ifndef NNUE_FEATURES_FULL_THREATS_INCLUDED
#define NNUE_FEATURES_FULL_THREATS_INCLUDED


#include <vector>

#include "../../misc.h"
#include "../../types.h"
#include "../nnue_common.h"

namespace Stockfish {
class Position;
}

namespace Stockfish::Eval::NNUE::Features {

// Pawn diagonal threats only target knights and rooks (pawn-pawn relationships
// are handled by the PP_3Wide feature set), so pawns have 4 valid targets.
static constexpr int numValidTargets[PIECE_NB] = {0, 4, 10, 8, 8, 10, 0, 0,
                                                  0, 4, 10, 8, 8, 10, 0, 0};

class FullThreats {
   public:
    // Hash value embedded in the evaluation file
    static constexpr u32 HashValue = 0x2c41eaeau;

    // Number of feature dimensions
    static constexpr IndexType Dimensions = 59808;

    // In memory the rows of weights are not ordered by feature but by what is on the board: every
    // threat has a block of four rows, for the perspective whose piece attacks and for the other
    // one, and the same two for the mirror image. With numbers as White uses them, a row is
    //     4 * threat + 2 * ((attacker on the files e to h) ^ (threat is odd)) + (attacker is black)
    // So the row for Black is the row for White ^ 1, or ^ 3 if the kings stand on different halves
    // of the board. This saves a second look into the tables, and both rows lie on one page.
    // Four rows fill one way of a first level cache of 32 KB. With the halves of every other block
    // exchanged, the threats of a piece do not all compete for the same quarter of it.
    // This returns the feature of every row, there are as many rows as features.
    static std::vector<u16> features_of_rows();

    // clang-format off
    static constexpr int map[PIECE_TYPE_NB-2][PIECE_TYPE_NB-2] = {
      {-1,  0, -1,  1, -1, -1},
      { 0,  1,  2,  3,  4, -1},
      { 0,  1,  2,  3, -1, -1},
      { 0,  1,  2,  3, -1, -1},
      { 0,  1,  2,  3,  4, -1},
      {-1, -1, -1, -1, -1, -1}
    };
    // clang-format on

    // Maximum number of simultaneously active features.
    static constexpr IndexType MaxActiveDimensions = 256;
    using DiffType                                 = DirtyThreats;

    // Number of a row, Dimensions or more if the threat is no feature
    static IndexType
    make_index(Color perspective, Piece attkr, Square from, Square to, Piece attkd, Square ksq);

    // List the rows of all active features, as rows to add
    static void list_active_rows(Color                   perspective,
                                 const Position&         pos,
                                 const ThreatWeightType* weights,
                                 RowLists&               lists);

    // List the rows of recently changed features. The other way round if the last move is taken
    // back.
    static void list_changed_rows(Color                   perspective,
                                  Square                  ksq,
                                  const DiffType&         diff,
                                  const ThreatWeightType* weights,
                                  RowLists&               lists,
                                  bool                    takeBack);
};

}  // namespace Stockfish::Eval::NNUE::Features

#endif  // #ifndef NNUE_FEATURES_FULL_THREATS_INCLUDED
