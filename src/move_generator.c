#include <stdio.h>
#include <stdlib.h>

#include "move_generator.h"
#include "make_move.h"
#include "position.h"

move_vector_t* move_vector_init() {
    move_vector_t* new_vec = malloc(sizeof(move_vector_t));
    new_vec->cap = MOVE_VEC_CAP;
    new_vec->size = 0;
    new_vec->array = calloc(new_vec->cap, sizeof(move_t));
    return new_vec;
}

void move_vector_free(move_vector_t *mv) {
    free(mv->array);
    free(mv);
}

void move_vector_push(move_vector_t* vec, move_t move) {
    if (vec->cap == vec->size)
    {
        vec->array = realloc(vec->array, 2 * vec->size * sizeof(move_t));
        vec->cap = vec->cap * 2;
    }
    vec->array[vec->size] = move;
    vec->size++;
}

move_t move_vector_pop(move_vector_t* vec) {
    vec->size--;
    return(vec->array[vec->size]);
}

int get_pawn_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    int counter = 0;

    // Белый
    if (color(piece) == COLOR_WHITE)
    {
        // Обычный
        square_t move = { square.rank + 1, square.file };
        if (get_piece(pos, move) == PIECE_NONE && 
            square.rank + 1 < BOARD_RANK_COUNT)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (get_piece(pos, move) == PIECE_NONE && 
            square.rank == WHITE_PAWN_START_RANK)
        {
            square_t double_move = { square.rank + 2, square.file };
            if (get_piece(pos, double_move) == PIECE_NONE &&
                square.rank + 2 < BOARD_RANK_COUNT) 
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { square.rank + 1, square.file - 1 };
        if ((get_piece(pos, left_move) != PIECE_NONE || 
             match_square(left_move, pos->flags.en_passant_target)) &&
            square.rank + 1 < BOARD_RANK_COUNT &&
            square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { square.rank + 1, square.file + 1 };
        if ((get_piece(pos, right_move) != PIECE_NONE || 
             match_square(right_move, pos->flags.en_passant_target)) &&
            square.rank + 1 < BOARD_RANK_COUNT &&
            square.file + 1 < BOARD_FILE_COUNT)
        {
            return_targets[counter++] = right_move;
        }
    }
    // Черный
    else if (color(piece) == COLOR_BLACK)
    {
        // Обычный
        square_t move = { square.rank - 1, square.file };
        if (get_piece(pos, move) == PIECE_NONE && 
            square.rank - 1 >= 0)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (get_piece(pos, move) == PIECE_NONE && 
            square.rank == BLACK_PAWN_START_RANK)
        {
            square_t double_move = { square.rank - 2, square.file };
            if (get_piece(pos, double_move) == PIECE_NONE && 
                square.rank - 2 >= 0)
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { square.rank - 1, square.file - 1 };
        if ((get_piece(pos, left_move) != PIECE_NONE || 
             match_square(left_move, pos->flags.en_passant_target)) && 
            square.rank - 1 >= 0 && 
            square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { square.rank - 1, square.file + 1 };
        if ((get_piece(pos, right_move) != PIECE_NONE || 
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
    int counter = 0;

    int rank = square.rank - 1;
    int file = square.file;
    while (rank >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank--][file] != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file;
    while (rank < BOARD_RANK_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank++][file] != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file - 1;
    while (file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank][file--] != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file + 1;
    while (file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank][file++] != PIECE_NONE) break;
    }
    
    return counter;
}


int get_queen_moves(position_t* pos, square_t square, piece_t piece, square_t* return_targets)
{
    int counter = 0;
    int rank = square.rank - 1;
    int file = square.file - 1;

    while (rank >= 0 && file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank--][file--] != PIECE_NONE) break;
    }
    rank = square.rank - 1;
    file = square.file + 1;
    while (rank >= 0 && file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank--][file++] != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file - 1;
    while (rank < BOARD_RANK_COUNT && file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank++][file--] != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file + 1;
    while (rank < BOARD_RANK_COUNT && file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank++][file++] != PIECE_NONE) break;
    }
    rank = square.rank - 1;
    file = square.file;
    while (rank >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank--][file] != PIECE_NONE) break;
    }
    rank = square.rank + 1;
    file = square.file;
    while (rank < BOARD_RANK_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank++][file] != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file - 1;
    while (file >= 0)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank][file--] != PIECE_NONE) break;
    }
    rank = square.rank;
    file = square.file + 1;
    while (file < BOARD_FILE_COUNT)
    {
        return_targets[counter++] = (square_t){ rank, file };
        if (pos->board[rank][file++] != PIECE_NONE) break;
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
    if (((color(piece) == COLOR_WHITE && pos->flags.can_white_ks_castle) || 
        (color(piece) == COLOR_BLACK && pos->flags.can_black_ks_castle)) && 
        pos->board[square.rank][square.file + 1] == PIECE_NONE &&
        pos->board[square.rank][square.file + 2] == PIECE_NONE &&
        square.file < BOARD_FILE_COUNT - 3 )
    {
        return_targets[counter] = (square_t){
            .rank = square.rank,
            .file = square.file + 2
        };
        counter++;
    }
    if (((color(piece) == COLOR_WHITE && pos->flags.can_white_qs_castle) || 
        (color(piece) == COLOR_BLACK && pos->flags.can_black_qs_castle)) &&
        pos->board[square.rank][square.file - 1] == PIECE_NONE &&
        pos->board[square.rank][square.file - 2] == PIECE_NONE &&
        pos->board[square.rank][square.file - 3] == PIECE_NONE &&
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
        color(piece) == COLOR_WHITE && 
        match_square(to, WHITE_KS_KING_CASTLE) && 
        pos->flags.can_white_ks_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            color(piece) == COLOR_WHITE && 
            match_square(to, WHITE_QS_KING_CASTLE) && 
            pos->flags.can_white_qs_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            color(piece) == COLOR_BLACK && 
            match_square(to, BLACK_KS_KING_CASTLE) && 
            pos->flags.can_black_ks_castle) 
    {
        castle = true;
    }
    else if (type(piece) == PIECE_KING &&
            color(piece) == COLOR_BLACK && 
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

static bool is_attacked_by_pawn(position_t *pos, square_t square, color_t by_side)
{
    square_t from_left = { square.rank - by_side, square.file - 1 };
    square_t from_right = { square.rank - by_side, square.file + 1 };
    if (is_square_on_board(from_left)) {
        piece_t piece = get_piece(pos, from_left);
        if (type(piece) == PIECE_PAWN && color(piece) == by_side)
            return true;
    }
    if (is_square_on_board(from_right)) {
        piece_t piece = get_piece(pos, from_right);
        if (type(piece) == PIECE_PAWN && color(piece) == by_side) 
            return true;
    }
    return false;
}

static bool is_attacked_by_knight(position_t *pos, square_t square, color_t by_side)
{
    static const square_t knight_offsets[KNIGHT_OFFSETS_COUNT] = {
        { -2, -1 }, { -2, +1 }, { +2, -1 }, { +2, +1 },
        { -1, -2 }, { -1, +2 }, { +1, -2 }, { +1, +2 }
    };
    for (int i = 0; i < KNIGHT_OFFSETS_COUNT; ++i) {
        square_t from = square;
        from.file += knight_offsets[i].file;
        from.rank += knight_offsets[i].rank;

        if (!is_square_on_board(from)) continue;

        piece_t attacker = get_piece(pos, from);

        if (match_piece(attacker, PIECE_KNIGHT) && color(attacker) == by_side)
            return true;
    }
    return false;
}

static bool is_attacked_from_directions(position_t *pos, square_t square, color_t by_side)
{
    static const square_t directions[DIRECTIONS_COUNT] = {
        { -1, -1 }, { -1, +1 }, { +1, -1 }, { +1, +1 }, // Диагонали
        { -1,  0 }, { +1,  0 }, {  0, -1 }, {  0, +1 }  // Ортогонали
    };
    for (int i = 0; i < DIRECTIONS_COUNT; ++i)
    for (int j = 1;; ++j) {
        square_t from = square;
        from.file += directions[i].file * j;
        from.rank += directions[i].rank * j;

        // Останавливаемся на краях доски
        if (!is_square_on_board(from)) break;

        piece_t attacker = get_piece(pos, from);

        // Пропускаем пустые клетки
        if (match_piece(attacker, PIECE_NONE)) continue;
        // Останавливаемся на своих фигурах
        if (color(attacker) == opposite(by_side)) break;

        if (match_piece(attacker, PIECE_BISHOP) && i < DIRECTIONS_SEP) return true;
        else if (match_piece(attacker, PIECE_ROOK) && i >= DIRECTIONS_SEP) return true;
        else if (match_piece(attacker, PIECE_QUEEN)) return true;
        else if (match_piece(attacker, PIECE_KING) && j == 1) return true;
        else break;
    }

    return false;
}

static bool is_square_attacked(position_t *pos, square_t square, color_t by_side)
{
    return is_attacked_by_pawn(pos, square, by_side) ||
           is_attacked_by_knight(pos, square, by_side) || 
           is_attacked_from_directions(pos, square, by_side);
}

square_t find_king(position_t *pos, color_t side) {
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        square_t square = {.rank = rank, .file = file};
        piece_t piece = get_piece(pos, square);

        if (match_piece(piece, PIECE_KING) && color(piece) == side)
            return square;
    }
    return SQUARE_NONE;
}

static bool is_move_legal(position_t *pos, move_t *move)
{
    color_t side = side_to_move(pos);
    position_flags_t old_flags = pos->flags;

    make_move(pos, move);
    bool legal = !is_square_attacked(pos, find_king(pos, side), opposite(side));
    unmake_move(pos, old_flags, move);

    return legal;
}

move_vector_t* generate_moves(position_t *pos)
{
    // Создаем вектор для хранения ходов
    move_vector_t *moves = move_vector_init();

    // Перебираем все фигуры
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        square_t square = {.rank = rank, .file = file};
        piece_t piece = get_piece(pos, square);

        // Пропускаем пустые клетки
        if (type(piece) == PIECE_NONE) continue;
        // Оставляем только фигуры подходящего цвета
        if (is_white_move(pos) && (color(piece) == COLOR_BLACK)) continue;
        if (!is_white_move(pos) && (color(piece) == COLOR_WHITE)) continue;

        // Получаем возможные ходы
        square_t targets[BOARD_FILE_COUNT * BOARD_RANK_COUNT];
        int target_count = get_targets(pos, square, piece, targets);

        // Фильтруем ходы
        for (int i = 0; i < target_count; ++i) {
            // Отменяем взятие своих фигур
            piece_t capture = get_piece(pos, targets[i]);
            if (color(piece) == color(capture)) continue;

            if (is_white_move(pos) && targets[i].rank == WHITE_PAWN_PROMOTION_RANK && type(piece) == PIECE_PAWN ||
                !is_white_move(pos) && targets[i].rank == BLACK_PAWN_PROMOTION_RANK && type(piece) == PIECE_PAWN) 
            {
                move_t promote_queen = generate_move(pos, square, targets[i], piece, capture, PIECE_QUEEN * color(piece));
                move_t promote_rook = generate_move(pos, square, targets[i], piece, capture, PIECE_ROOK * color(piece));
                move_t promote_bishop = generate_move(pos, square, targets[i], piece, capture, PIECE_BISHOP * color(piece));
                move_t promote_knight = generate_move(pos, square, targets[i], piece, capture, PIECE_KNIGHT * color(piece));

                if (is_move_legal(pos, &promote_queen))
                    move_vector_push(moves, promote_queen);
                if (is_move_legal(pos, &promote_rook))
                    move_vector_push(moves, promote_rook);
                if (is_move_legal(pos, &promote_bishop))
                    move_vector_push(moves, promote_bishop);
                if (is_move_legal(pos, &promote_knight))
                    move_vector_push(moves, promote_knight);
            }
            else {
                move_t move = generate_move(pos, 
                    square, 
                    targets[i], 
                    piece, 
                    capture,
                    PIECE_NONE
                );
                if (is_move_legal(pos, &move))
                    move_vector_push(moves, move);
            }
        }
    }

    return moves;
}

void print_square(square_t square) {
    printf("%c%d", square.file + 'a', square.rank + 1);
}

void print_move(move_t *move, const char* msg) {
    printf("%s", msg);
    print_square(move->from);
    print_square(move->to);
    if (type(move->promote_to) != PIECE_NONE) 
        printf("%c", piece_to_char(move->promote_to));
    putchar('\n');
}

void print_move_verbose(position_t *pos, move_t *move, const char* msg) {
    print_move(move, msg);

    position_flags_t old_flags = pos->flags;
    make_move(pos, move);
    print_position(pos);
    unmake_move(pos, old_flags, move);
}