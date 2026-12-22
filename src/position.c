#include "position.h"
#include "bitboard.h"
#include "chess_types.h"

char piece_to_char(piece_t piece) {
    char c;
    switch (piece)
    {
    case BLACK_PAWN:
        c = 'p';
        break;
    case BLACK_KNIGHT:
        c = 'n';
        break;
    case BLACK_BISHOP:
        c = 'b';
        break;
    case BLACK_ROOK:
        c = 'r';
        break;
    case BLACK_QUEEN:
        c = 'q';
        break;
    case BLACK_KING:
        c = 'k';
        break;
    case WHITE_PAWN:
        c = 'P';
        break;
    case WHITE_KNIGHT:
        c = 'N';
        break;
    case WHITE_BISHOP:
        c = 'B';
        break;
    case WHITE_ROOK:
        c = 'R';
        break;
    case WHITE_QUEEN:
        c = 'Q';
        break;
    case WHITE_KING:
        c = 'K';
        break;
    default:
        c = '-';
        break;
    }

    return c;
}

square_t get_smallest_attacker(position_t *pos, square_t sq, color_t by_side) {
    assert(is_square_valid(sq));
    assert(by_side == WHITE || by_side == BLACK);

    bb_t occ = occupancy_all(pos);
    
    bb_t bb = bb_attacks_pawn(sq, opposite(by_side)) & get_piece_bb(pos, PAWN, by_side);
    if (bb) return bb_pop(&bb);

    bb = bb_attacks_knight(sq) & get_piece_bb(pos, KNIGHT, by_side);
    if (bb) return bb_pop(&bb);

    bb_t bishop_attacks = bb_attacks_bishop(sq, occ);
    bb = bishop_attacks & get_piece_bb(pos, BISHOP, by_side);
    if (bb) return bb_pop(&bb);

    bb_t rook_attacks = bb_attacks_rook(sq, occ);
    bb = rook_attacks & get_piece_bb(pos, ROOK, by_side);
    if (bb) return bb_pop(&bb);

    bb = (bishop_attacks | rook_attacks) & get_piece_bb(pos, QUEEN, by_side);
    if (bb) return bb_pop(&bb);

    bb = bb_attacks_king(sq) & get_piece_bb(pos, KING, by_side);
    if (bb) return bb_pop(&bb);

    return SQUARE_NONE;
}

bool is_square_attacked(position_t *pos, square_t sq, color_t by_side) {
    assert(is_square_valid(sq));
    assert(by_side == WHITE || by_side == BLACK);

    if (bb_attacks_pawn(sq, opposite(by_side)) & get_piece_bb(pos, PAWN, by_side))
        return true;

    if (bb_attacks_knight(sq) & get_piece_bb(pos, KNIGHT, by_side))
        return true;

    if (bb_attacks_king(sq) & get_piece_bb(pos, KING, by_side))
        return true;

    bb_t occ = occupancy_all(pos);
    bb_t bishops_queens = get_piece_bb(pos, BISHOP, by_side) | get_piece_bb(pos, QUEEN, by_side);
    if (bb_attacks_bishop(sq, occ) & bishops_queens)
        return true;

    bb_t rooks_queens = get_piece_bb(pos, ROOK, by_side) | get_piece_bb(pos, QUEEN, by_side);
    if(bb_attacks_rook(sq, occ) & rooks_queens)
        return true;

    return false;
}
