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

//Definition of input features FullThreats of NNUE evaluation function

#include "full_threats.h"

#include <array>
#include <initializer_list>

#include "../../attacks.h"
#include "../../bitboard.h"
#include "../../misc.h"
#include "../../position.h"
#include "../../types.h"
#include "../nnue_common.h"

namespace Stockfish::Eval::NNUE::Features {

struct alignas(64) ThreatLUTs {
    // [attacker][attacked][from < to]
    std::array<std::array<std::array<u32, 2>, PIECE_NB>, PIECE_NB> lut1{};
    // [pt][from][to]
    std::array<std::array<std::array<u16, SQUARE_NB>, SQUARE_NB>, PIECE_TYPE_NB> lut2{};
    // [pt][from]: number of threats from the squares of the files a to d before this one
    std::array<std::array<u16, SQUARE_NB>, PIECE_TYPE_NB> before{};
};

constexpr std::array<Piece, 12> AllPieces = {
  W_PAWN, W_KNIGHT, W_BISHOP, W_ROOK, W_QUEEN, W_KING,
  B_PAWN, B_KNIGHT, B_BISHOP, B_ROOK, B_QUEEN, B_KING,
};

constexpr auto init_threat_luts() {
    ThreatLUTs                     tables{};
    std::array<u16, PIECE_TYPE_NB> offsets{};

    for (PieceType pt : {PAWN, KNIGHT, BISHOP, ROOK, QUEEN, KING})
    {
        u16 offset = 0, before = 0;
        for (Square from = SQ_A1; from <= SQ_H8; ++from)
        {
            // Pawns attack downward for lower targets, upward for higher ones
            const Bitboard below = Attacks::attacks_bb(pt, from, BLACK);
            const Bitboard above = Attacks::attacks_bb(pt, from, WHITE);
            auto&          row   = tables.lut2[pt][from];

            for (Square to = SQ_A1; to <= SQ_H8; ++to)
                row[to] =
                  offset + constexpr_popcount(((1ULL << to) - 1) & (to < from ? below : above));

            tables.before[pt][from] = before;

            if (pt != PAWN || (from >= SQ_A2 && from <= SQ_H7))
            {
                offset += constexpr_popcount(above);
                before += file_of(from) <= FILE_D ? constexpr_popcount(above) : 0;
            }
        }

        offsets[pt] = offset;
    }

    IndexType cumulativeOffset = 0;
    for (Piece attacker : AllPieces)
    {
        const PieceType attackerType          = type_of(attacker);
        const IndexType cumulativePieceOffset = offsets[attackerType];
        const IndexType validTargets          = numValidTargets[attacker];

        for (Piece attacked : AllPieces)
        {
            bool      enemy        = (attacker ^ attacked) == 8;
            PieceType attackedType = type_of(attacked);

            int  map           = FullThreats::map[attackerType - 1][attackedType - 1];
            bool semi_excluded = attackerType == attackedType && (enemy || attackerType != PAWN);
            IndexType feature =
              cumulativeOffset
              + (color_of(attacked) * (validTargets / 2) + map) * cumulativePieceOffset;

            bool excluded                      = map < 0;
            tables.lut1[attacker][attacked][0] = excluded ? FullThreats::Dimensions : feature;
            tables.lut1[attacker][attacked][1] =
              excluded || semi_excluded ? FullThreats::Dimensions : feature;
        }

        cumulativeOffset += validTargets * cumulativePieceOffset;
    }

    return tables;
}

constexpr ThreatLUTs threat_luts = init_threat_luts();

// Feature for White with her king on the files e to h, Dimensions or more if there is none.
// Two pieces of the same type threaten each other, and only the threat downwards is a feature.
// Not inlined: MSVC would calculate wrong rows in the loop of features_of_rows().
static sf_never_inline IndexType feature_index(Piece  attacker,
                                               Square from,
                                               Square to,
                                               Piece  attacked) {
    return threat_luts.lut1[attacker][attacked][from < to]
         + threat_luts.lut2[type_of(attacker)][from][to];
}

// The number of a row is the sum of two parts, as the index of a feature is. Both are stored times
// four, and bit 1 of the sum tells whether the threat has to be listed. One of two mutual threats is
// enough: the one downwards or, between White and Black, White's. So the pieces give 0 for never, 1
// for downwards only and 2 for always, and the squares add 1 if the threat goes downwards.
struct alignas(64) RowLUTs {
    // [attacked][attacker]
    std::array<u32, PIECE_NB * PIECE_NB> pieces{};
    // [pt][from][to], squares as the side of the attacker sees them
    std::array<u16, PIECE_TYPE_NB * SQUARE_NB * SQUARE_NB> squares{};
};

constexpr RowLUTs row_luts = [] {
    RowLUTs tables{};

    for (Piece attacker : AllPieces)
        for (Piece attacked : AllPieces)
        {
            const Color us     = color_of(attacker);
            const auto& first  = threat_luts.lut1[attacker ^ (8 * us)][attacked ^ (8 * us)];
            const bool  mutual = first[0] != first[1];
            const bool  enemy  = color_of(attacked) != us;

            if (first[0] == FullThreats::Dimensions)
                continue;

            // 0: never, 1: if it goes downwards, 2: always
            const int listed = !mutual ? 2 : enemy ? 2 * (us == WHITE) : 1;

            // Half of the features of two pieces have the attacker on the files a to d
            tables.pieces[attacked * PIECE_NB + attacker] = 4 * (4 * (first[0] / 2) + us) + listed;
        }

    for (PieceType pt : {PAWN, KNIGHT, BISHOP, ROOK, QUEEN})
        for (Square from = SQ_A1; from <= SQ_H8; ++from)
        {
            const int      half    = file_of(from) >= FILE_E;
            const int      mirror  = 7 * half;
            const auto&    row     = threat_luts.lut2[pt][int(from) ^ mirror];
            const int      first   = threat_luts.before[pt][int(from) ^ mirror] - row[0];
            const Bitboard attacks = Attacks::attacks_bb(pt, from, WHITE);

            for (int to = SQ_A1; to <= SQ_H8; ++to)
                if (attacks >> to & 1)
                {
                    const int threat = first + row[to ^ mirror];
                    tables.squares[(pt * SQUARE_NB + from) * SQUARE_NB + to] =
                      u16(4 * (4 * threat + 2 * (half ^ (threat & 1))) + (from > to));
                }
        }

    return tables;
}();

// The sum of both parts, for White with her king on the files e to h. The bits of a threat are the
// indices of the tables, except that the squares have to be turned for a black attacker.
static u32 row_number(DirtyThreat threat) {
    static_assert(DirtyThreat::ThreatenedSqOffset == 0 && DirtyThreat::PcSqOffset == 6
                  && DirtyThreat::PcOffset == 12 && DirtyThreat::ThreatenedPcOffset == 16);

    const u32 raw  = threat.raw();
    const u32 turn = (raw >> 15 & 1) * (56 << 6 | 56);

    return row_luts.pieces[raw >> 12 & 0xff] + row_luts.squares[(raw ^ turn) & 0x7fff];
}

// What changes in the bits of a threat if both squares are mirrored for a king on the files a to d
static u32 mirror_bits(Square ksq) { return OrientTBL[ksq] * (1 << 6 | 1); }

std::vector<u16> FullThreats::features_of_rows() {
    std::vector<u16> features(Dimensions);

    for (Piece attacker : AllPieces)
        for (Piece attacked : AllPieces)
        {
            const PieceType pt = type_of(attacker);
            if (map[pt - 1][type_of(attacked) - 1] < 0)
                continue;

            for (Square from = SQ_A1; from <= SQ_H8; ++from)
            {
                if (pt == PAWN && (from < SQ_A2 || from > SQ_H7))
                    continue;

                Bitboard attacks = Attacks::attacks_bb(pt, from, color_of(attacker));
                while (attacks)
                {
                    const Square    to      = pop_lsb(attacks);
                    const IndexType row     = row_number({attacker, attacked, from, to, true}) / 4;
                    const IndexType feature = feature_index(attacker, from, to, attacked);

                    // Of two mutual threats one is a feature, the rows of both belong to it
                    features[row] = u16(
                      feature < Dimensions ? feature : feature_index(attacked, to, from, attacker));
                }
            }
        }

    return features;
}

void FullThreats::list_active_rows(Color                   perspective,
                                   const Position&         pos,
                                   const ThreatWeightType* weights,
                                   RowLists&               lists) {
    const u32      mirror             = mirror_bits(pos.square<KING>(perspective));
    const Bitboard occupied           = pos.pieces();
    const Bitboard pawnTargets        = pos.pieces(KNIGHT, ROOK);
    const Bitboard minorSliderTargets = pos.pieces(PAWN, KNIGHT, BISHOP, ROOK);
    const Bitboard queenTargets       = pos.pieces(PAWN, KNIGHT, BISHOP, ROOK, QUEEN);

    const auto push = [&](Piece attacker, Piece attacked, Square from, Square to) {
        const DirtyThreat threat(attacker, attacked, from, to, true);
        const u32         number = row_number(threat.raw() ^ mirror);
        lists.push(RowLists::row(weights, number / 4 ^ perspective), true, number & 2);
    };

    auto process_pawn_attacks = [&](Color c, Direction attkDir) {
        const Bitboard cPawns  = pos.pieces(c, PAWN);
        Bitboard       attacks = shift(cPawns, attkDir) & pawnTargets;
        while (attacks)
        {
            Square to = pop_lsb(attacks);
            push(make_piece(c, PAWN), pos.piece_on(to), to - attkDir, to);
        }
    };

    process_pawn_attacks(WHITE, NORTH_EAST);
    process_pawn_attacks(WHITE, NORTH_WEST);

    process_pawn_attacks(BLACK, SOUTH_WEST);
    process_pawn_attacks(BLACK, SOUTH_EAST);

    for (Color c : {WHITE, BLACK})
    {
        for (PieceType pt = KNIGHT; pt < KING; ++pt)
        {
            Piece    attacker = make_piece(c, pt);
            Bitboard bb       = pos.pieces(c, pt);
            Bitboard targets  = pt == KNIGHT || pt == QUEEN ? queenTargets : minorSliderTargets;
            while (bb)
            {
                Square   from    = pop_lsb(bb);
                Bitboard attacks = Attacks::attacks_bb(pt, from, occupied) & targets;
                while (attacks)
                {
                    Square to = pop_lsb(attacks);
                    push(attacker, pos.piece_on(to), from, to);
                }
            }
        }
    }
}

void FullThreats::list_changed_rows(Color                   perspective,
                                    Square                  ksq,
                                    const DiffType&         diff,
                                    const ThreatWeightType* weights,
                                    RowLists&               lists,
                                    bool                    takeBack) {
    const u32 mirror = mirror_bits(ksq);

    for (const auto& dirty : diff.list)
    {
        const u32 number = row_number(dirty.raw() ^ mirror);
        lists.push(RowLists::fetched_row(weights, number / 4 ^ perspective),
                   dirty.add() != takeBack, number & 2);
    }
}

}  // namespace Stockfish::Eval::NNUE::Features
