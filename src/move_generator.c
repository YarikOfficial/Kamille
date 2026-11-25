#include <stdio.h>
#include <ctype.h>

#include "move_generator.h"
#include "make_move.h"
#include "position.h"
#include "profile.h"

int get_pawn_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    int counter = 0;

    // Белый
    if (is_white(piece))
    {
        // Обычный
        square_t move = { square.rank + 1, square.file };
        if (match_piece(get_piece(pos, move), PIECE_NONE) && 
            square.rank + 1 < BOARD_RANK_COUNT)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (match_piece(get_piece(pos, move), PIECE_NONE) && 
            square.rank == WHITE_PAWN_START_RANK)
        {
            square_t double_move = { square.rank + 2, square.file };
            if (match_piece(get_piece(pos, double_move), PIECE_NONE) &&
                square.rank + 2 < BOARD_RANK_COUNT) 
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { square.rank + 1, square.file - 1 };
        if ((type(get_piece(pos, left_move)) != PIECE_NONE || 
             match_square(left_move, pos->flags.en_passant_target)) &&
            square.rank + 1 < BOARD_RANK_COUNT &&
            square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { square.rank + 1, square.file + 1 };
        if ((type(get_piece(pos, right_move)) != PIECE_NONE || 
             match_square(right_move, pos->flags.en_passant_target)) &&
            square.rank + 1 < BOARD_RANK_COUNT &&
            square.file + 1 < BOARD_FILE_COUNT)
        {
            return_targets[counter++] = right_move;
        }
    }
    // Черный
    else if (!is_white(piece))
    {
        // Обычный
        square_t move = { square.rank - 1, square.file };
        if (match_piece(get_piece(pos, move), PIECE_NONE) && 
            square.rank - 1 >= 0)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (match_piece(get_piece(pos, move), PIECE_NONE) && 
            square.rank == BLACK_PAWN_START_RANK)
        {
            square_t double_move = { square.rank - 2, square.file };
            if (match_piece(get_piece(pos, double_move), PIECE_NONE) && 
                square.rank - 2 >= 0)
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { square.rank - 1, square.file - 1 };
        if ((type(get_piece(pos, left_move)) != PIECE_NONE || 
             match_square(left_move, pos->flags.en_passant_target)) && 
            square.rank - 1 >= 0 && 
            square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { square.rank - 1, square.file + 1 };
        if ((type(get_piece(pos, right_move)) != PIECE_NONE || 
             match_square(right_move, pos->flags.en_passant_target)) && 
            square.rank - 1 >= 0 && 
            square.file + 1 < BOARD_FILE_COUNT) 
        {
            return_targets[counter++] = right_move;
        }
    }

    return counter;
}

int get_knight_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    (void)pos; (void)piece;

    int counter = 0;
    if (square.rank > 0 && square.file > 1) {
        return_targets[counter] = (square_t){
            .rank = square.rank - 1,
            .file = square.file - 2
        };
        counter++;
    }
    if (square.rank > 0 && square.file < BOARD_FILE_COUNT - 2) {
        return_targets[counter] = (square_t){
            .rank = square.rank - 1,
            .file = square.file + 2
        };
        counter++;
    }
    if (square.rank > 1 && square.file > 0){
        return_targets[counter] = (square_t){
            .rank = square.rank - 2,
            .file = square.file - 1
        };
        counter++;
    }
    if (square.rank > 1 && square.file < BOARD_FILE_COUNT - 1) {
        return_targets[counter] = (square_t){
            .rank = square.rank - 2,
            .file = square.file + 1
        };
        counter++;
    }
    if (square.rank < BOARD_RANK_COUNT - 1 && square.file > 1) {
        return_targets[counter] = (square_t){
            .rank = square.rank + 1,
            .file = square.file - 2
            };
        counter++;
    }
    if (square.rank < BOARD_RANK_COUNT - 1 && square.file < BOARD_FILE_COUNT - 2) {
        return_targets[counter] = (square_t){
            .rank = square.rank + 1,
            .file = square.file + 2
            };
        counter++;
    }
    if (square.rank < BOARD_RANK_COUNT - 2 && square.file > 0) {
        return_targets[counter] = (square_t){
            .rank = square.rank + 2,
            .file = square.file - 1
            };
        counter++;
    }
    if (square.rank < BOARD_RANK_COUNT - 2 && square.file < BOARD_FILE_COUNT - 1) {
        return_targets[counter] = (square_t){
            .rank = square.rank + 2,
            .file = square.file + 1
            };
        counter++;
    }
    return counter;
}

int get_bishop_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    (void)piece;
        
    int counter = 0;
    int rank = square.rank;
    int file = square.file;

    for (int i = 1; rank - i >= 0 && file - i >= 0; ++i)
    {
        return_targets[counter++] = (square_t){ rank - i, file - i };
        if (color(get_piece(pos, (square_t){rank - i, file - i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank - i >= 0 && file + i < BOARD_FILE_COUNT; ++i)
    {
        return_targets[counter++] = (square_t){ rank - i, file + i };
        if (color(get_piece(pos, (square_t){rank - i, file + i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank + i < BOARD_FILE_COUNT && file - i >= 0; ++i)
    {
        return_targets[counter++] = (square_t){ rank + i, file - i };
        if (color(get_piece(pos, (square_t){rank + i, file - i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank + i < BOARD_FILE_COUNT && file + i < BOARD_FILE_COUNT; ++i)
    {
        return_targets[counter++] = (square_t){ rank + i, file + i };
        if (color(get_piece(pos, (square_t){rank + i, file + i})) != COLOR_NONE) break;
    }

    return counter;
}

int get_rook_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    (void)piece;

    int counter = 0;

    int rank = square.rank - 1;
    int file = square.file;
    while (rank >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank--][file]) != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file;
    while (rank < BOARD_RANK_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank++][file]) != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file - 1;
    while (file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank][file--]) != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file + 1;
    while (file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank][file++]) != PIECE_NONE) break;
    }
    
    return counter;
}


int get_queen_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    (void)piece;

    int counter = 0;
    int rank = square.rank - 1;
    int file = square.file - 1;

    while (rank >= 0 && file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank--][file--]) != PIECE_NONE) break;
    }
    rank = square.rank - 1;
    file = square.file + 1;
    while (rank >= 0 && file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank--][file++]) != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file - 1;
    while (rank < BOARD_RANK_COUNT && file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank++][file--]) != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file + 1;
    while (rank < BOARD_RANK_COUNT && file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank++][file++]) != PIECE_NONE) break;
    }
    rank = square.rank - 1;
    file = square.file;
    while (rank >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank--][file]) != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file;
    while (rank < BOARD_RANK_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank++][file]) != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file - 1;
    while (file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank][file--]) != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file + 1;
    while (file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (type(pos->board[rank][file++]) != PIECE_NONE) break;
    }
    return counter;
}

int get_king_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    int counter = 0;
    if (square.rank > 0) {
        if (square.file > 0)
        {
            return_targets[counter] = (square_t){
                .rank = square.rank - 1,
                .file = square.file - 1
            };
            counter++;
        }
        if (square.file < BOARD_FILE_COUNT - 1)
        {
            return_targets[counter] = (square_t){
                .rank = square.rank - 1,
                .file = square.file + 1
                };
            counter++;
        }
        return_targets[counter] = (square_t){
            .rank = square.rank - 1,
            .file = square.file
        };
        counter++;
    }
    if (square.rank < BOARD_RANK_COUNT - 1) {
        if (square.file > 0)
        {
            return_targets[counter] = (square_t){
                .rank = square.rank + 1,
                .file = square.file - 1
                };
            counter++;
        }
        if (square.file < BOARD_FILE_COUNT - 1)
        {
            return_targets[counter] = (square_t){
                .rank = square.rank + 1,
                .file = square.file + 1
            };
            counter++;
        }
        return_targets[counter] = (square_t){
            .rank = square.rank + 1,
            .file = square.file
        };
        counter++;
    }
    if (square.file > 0)
        {
            return_targets[counter] = (square_t){
                .rank = square.rank,
                .file = square.file - 1
        };
            counter++;
        }
    if (square.file < BOARD_FILE_COUNT - 1)
    {
        return_targets[counter] = (square_t){
            .rank = square.rank,
            .file = square.file + 1
        };
        counter++;
    }  
    if (((is_white(piece) && pos->flags.can_white_ks_castle) || 
        (!is_white(piece) && pos->flags.can_black_ks_castle)) && 
        match_piece(pos->board[square.rank][square.file + 1], PIECE_NONE) &&
        match_piece(pos->board[square.rank][square.file + 2], PIECE_NONE) &&
        square.file < BOARD_FILE_COUNT - 3 )
    {
        return_targets[counter] = (square_t){
            .rank = square.rank,
            .file = square.file + 2
        };
        counter++;
    }
    if (((is_white(piece) && pos->flags.can_white_qs_castle) || 
        (!is_white(piece) && pos->flags.can_black_qs_castle)) &&
        match_piece(pos->board[square.rank][square.file - 1], PIECE_NONE) &&
        match_piece(pos->board[square.rank][square.file - 2], PIECE_NONE) &&
        match_piece(pos->board[square.rank][square.file - 3], PIECE_NONE) &&
        square.file >= 3)
    {
        return_targets[counter] = (square_t){
            .rank = square.rank,
            .file = square.file - 2
        };
        counter++;
    }
    return counter;
}

int get_targets(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    switch (type(piece))
    {
        case PIECE_PAWN:
            return get_pawn_moves(pos, square, piece, return_targets);
        case PIECE_KNIGHT:
            return get_knight_moves(pos, square, piece, return_targets);
        case PIECE_BISHOP:
            return get_bishop_moves(pos, square, piece, return_targets);
        case PIECE_ROOK:
            return get_rook_moves(pos, square, piece, return_targets);
        case PIECE_QUEEN:
            return get_queen_moves(pos, square, piece, return_targets);
        case PIECE_KING:
            return get_king_moves(pos, square, piece, return_targets);
        default:
            return 0;
    }
}

move_t generate_move(position_t *pos, square_t from, square_t to, 
                     piece_t piece, piece_t capture, piece_t promote_to)
{
    // Это взятие на проходе?
    bool en_passant = false;
    if (to.file == pos->flags.en_passant_target.file &&
        to.rank == pos->flags.en_passant_target.rank &&
        type(piece) == PIECE_PAWN)
    {
        en_passant = true;
    }

    // Это рокировка?
    bool castle = false;
    if (type(piece) == PIECE_KING &&
        is_white(piece) && 
        match_square(to, WHITE_KS_KING_CASTLE) && 
        pos->flags.can_white_ks_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            is_white(piece) && 
            match_square(to, WHITE_QS_KING_CASTLE) && 
            pos->flags.can_white_qs_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            !is_white(piece) && 
            match_square(to, BLACK_KS_KING_CASTLE) && 
            pos->flags.can_black_ks_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            !is_white(piece) && 
            match_square(to, BLACK_QS_KING_CASTLE) && 
            pos->flags.can_black_qs_castle) 
    {
        castle = true;
    }
    
    move_t move = {
        .from = from,
        .to = to,
        .piece = piece,
        .capture = capture,
        .promote_to = promote_to,
        .castle = castle,
        .en_passant = en_passant
    };

    return move;
}

static bool is_castle_attacked(position_t *pos, color_t side, move_t *move) 
{
    if (!move->castle) return false;

    // Замок под атакой? (Рокировка вправо)
    for (int i = move->from.file; i <= move->to.file; ++i) {
        square_t to_right = { move->from.rank, i };
        if (is_square_attacked(pos, to_right, opposite(side))) return true;
    }

    // Замок под атакой? (Рокировка влево)
    for (int i = move->from.file; i >= move->to.file; --i) {
        square_t to_left = { move->from.rank, i };
        if (is_square_attacked(pos, to_left, opposite(side))) return true;
    }

    return false;
}

bool is_move_legal(position_t *pos, move_t *move)
{
    color_t side = side_to_move(pos);
    position_flags_t old_flags = pos->flags;

    make_move(pos, move);
    bool legal = !is_king_in_check(pos, side) && !is_castle_attacked(pos, side, move);
    unmake_move(pos, old_flags, move);

    return legal;
}

int generate_all(position_t *pos, move_t *moves)
{
    int move_count = 0;
    // Перебираем все фигуры
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank) {
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        square_t square = {.rank = rank, .file = file};
        piece_t piece = get_piece(pos, square);

        // Пропускаем пустые клетки
        if (match_piece(piece, PIECE_NONE)) continue;
        // Оставляем только фигуры подходящего цвета
        if (is_white_move(pos) && (!is_white(piece))) continue;
        if (!is_white_move(pos) && (is_white(piece))) continue;

        // Получаем возможные ходы
        square_t targets[BOARD_FILE_COUNT * BOARD_RANK_COUNT];
        int target_count = get_targets(pos, square, piece, targets);

        // Фильтруем ходы
        for (int i = 0; i < target_count; ++i) {
            // Отменяем взятие своих фигур
            piece_t capture = get_piece(pos, targets[i]);
            if (color(piece) == color(capture)) continue;

            if ((is_white_move(pos) && targets[i].rank == WHITE_PAWN_PROMOTION_RANK && type(piece) == PIECE_PAWN) ||
                (!is_white_move(pos) && targets[i].rank == BLACK_PAWN_PROMOTION_RANK && type(piece) == PIECE_PAWN)) 
            {
                moves[move_count++] = generate_move(pos, square, targets[i], piece, capture, PIECE_QUEEN * color(piece));
                moves[move_count++] = generate_move(pos, square, targets[i], piece, capture, PIECE_ROOK * color(piece));
                moves[move_count++] = generate_move(pos, square, targets[i], piece, capture, PIECE_BISHOP * color(piece));
                moves[move_count++] = generate_move(pos, square, targets[i], piece, capture, PIECE_KNIGHT * color(piece));
            }
            else {
                move_t move = generate_move(pos, 
                    square, 
                    targets[i], 
                    piece, 
                    capture,
                    PIECE_NONE
                );
                moves[move_count++] = move;
            }
        }
    }}
    
    return move_count;
}

/*
void bishopmoves(int mover, struct movelisttype * movelist, int nsquare) {
   int loop, otherp;
   int bishopdir[4] = {0xf, 0x11, -0x11, -0xf};
   struct movetype pmove;

   otherp = opponent[mover];
   pmove.startsq = nsquare;
   pmove.piece = board.square[nsquare].piece;
   pmove.special = EMPTY;
   for (loop = 0; loop < 4; loop++) {
      pmove.endsq = nsquare + bishopdir[loop];
      pmove.capture = nocapture;
      while (!(pmove.endsq & 0x88) && (board.square[pmove.endsq].colour == EMPTY)) {
         addmove(mover, &pmove, movelist);
         pmove.endsq += bishopdir[loop];
      }
      if (!(pmove.endsq & 0x88) && (board.square[pmove.endsq].colour == otherp)) {
         pmove.capture = board.square[pmove.endsq].piece;
         addmove(mover, &pmove, movelist);
      }
   }
}
*/

int generate_legal(position_t *pos, move_t *moves) {
    move_t all[MOVE_BUFFER_LIMIT];
    PROF_START(11, "LEG - Pseudo Generation");
    int n = generate_all(pos, all);
    PROF_END(11);

    int move_count = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t *move = &all[i];

        PROF_START(12, "LEG - Legal Check");
        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
        PROF_END(12);
    }
    
    return move_count;
}

int generate_volatile(position_t *pos, move_t *moves) {
    move_t all[MOVE_BUFFER_LIMIT];
    PROF_START(8, "VOL - Pseudo Generation");
    int n = generate_all(pos, all);
    PROF_END(8);

    int move_count = 0;
    for (int i = 0; i < n; ++i)
    {
        move_t *move = &all[i];

        PROF_START(9, "VOL - Noisy check");
        bool noisy = !match_piece(move->capture, PIECE_NONE)
                  || move->en_passant
                  || !match_piece(move->promote_to, PIECE_NONE);
        PROF_END(9);

        // Если тихий ход
        if (!noisy) {
            PROF_START(10, "VOL - Check check");
            position_flags_t old_flags = pos->flags;
            make_move(pos, move);
            bool gives_check = is_king_in_check(pos, side_to_move(pos));
            unmake_move(pos, old_flags, move);
            PROF_END(10);

            // И без шаха, то пропускаем
            if (!gives_check) continue;
        }

        if (is_move_legal(pos, move))
            moves[move_count++] = *move;
    }

    return move_count;
}

void print_square(square_t square) {
    printf("%c%d", square.file + 'a', square.rank + 1);
}

void print_move(move_t *move, const char* msg) {
    printf("%s", msg);
    print_square(move->from);
    print_square(move->to);
    if (type(move->promote_to) != PIECE_NONE) 
        printf("%c", tolower(piece_to_char(move->promote_to)));
    putchar('\n');
}

void print_move_verbose(position_t *pos, move_t *move, const char* msg) {
    print_move(move, msg);

    position_flags_t old_flags = pos->flags;
    make_move(pos, move);
    print_position(pos);
    unmake_move(pos, old_flags, move);
}