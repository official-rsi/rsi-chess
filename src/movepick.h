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

#ifndef MOVEPICK_H_INCLUDED
#define MOVEPICK_H_INCLUDED

#include <array>

#include "history.h"
#include "misc.h"
#include "movegen.h"
#include "types.h"

namespace Stockfish {

class Position;

namespace Search {
struct Stack;
}

enum Stages : i8;

// The MovePicker class is used to pick one legal move at a time from the
// current position. The most important method is next_move(), which emits one
// new legal move on every call, until there are no moves left, when
// Move::none() is returned. In order to improve the efficiency of the alpha-beta
// algorithm, MovePicker attempts to return the moves which are most likely to get
// a cut-off first.
class MovePicker {

   public:
    MovePicker(const MovePicker&)            = delete;
    MovePicker& operator=(const MovePicker&) = delete;
    MovePicker(const Position&,
               Move,
               Depth,
               const ButterflyHistory*,
               const LowPlyHistory*,
               const CapturePieceToHistory*,
               const SharedHistories*,
               const Search::Stack*);
    MovePicker(const Position&, Move, int, const CapturePieceToHistory*);
    Move next_move();
    void skip_quiet_moves() { skipQuiets = true; }

   private:
    template<GenType T>
    void generate_and_score();
    int  score_quiets();

    const PieceToHistory&     continuation_history(int pliesAgo) const;
    std::array<const i16*, 6> history_rows(Piece pc) const;
    void                      prefetch_history_rows() const;

    template<int Block>
    void finish_keys(int largest);
    template<int Block>
    Move pick_best();
    template<typename Pred>
    Move select(Pred);
    Move next_quiet(bool good);

    const Position&              pos;
    const ButterflyHistory*      mainHistory;
    const LowPlyHistory*         lowPlyHistory;
    const CapturePieceToHistory* captureHistory;
    const SharedHistories*       sharedHistory;
    const Search::Stack*         ss;
    Move                         ttMove;
    Stages                       stage;
    Stages                       first_stage;
    int                          threshold;
    Depth                        depth;
    bool                         skipQuiets = false;

    // The list of generated moves is not sorted. Every move has a key, and the next one to pick
    // is the one with the largest key below that of the last one. The keys are read in blocks.
    // Nearly always the first one holds the whole list, so that no branch depends on its length.
    static constexpr int CaptureBlock = 16;
    static constexpr int QuietBlock   = 48;

    int  size;     // number of moves in the list
    int  nextKey;  // the key of the best move that has not been picked yet
    int  keys[MAX_MOVES + QuietBlock];
    Move moves[MAX_MOVES];

    int  unordered = -1, nextUnordered = 0;  // the last quiet moves of the list, see next_quiet()
    int  badCaptureCount = 0, nextBadCapture = 0;
    Move badCaptures[MAX_MOVES];
};

}  // namespace Stockfish

#endif  // #ifndef MOVEPICK_H_INCLUDED
