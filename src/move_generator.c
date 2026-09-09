#include <math.h>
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

int get_pawn_moves(position_t* pos, square_t* return_targets, square_t cur_square, piece_t piece)
{
    int counter = 0;

    // Белый
    if (color(piece) == COLOR_WHITE)
    {
        // Обычный
        square_t move = { cur_square.rank + 1, cur_square.file };
        if (get_piece(pos, move) == PIECE_NONE && 
            cur_square.rank + 1 < BOARD_RANK_COUNT)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (get_piece(pos, move) == PIECE_NONE && 
            cur_square.rank == WHITE_PAWN_START_RANK)
        {
            square_t double_move = { cur_square.rank + 2, cur_square.file };
            if (get_piece(pos, double_move) == PIECE_NONE &&
                cur_square.rank + 2 < BOARD_RANK_COUNT) 
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { cur_square.rank + 1, cur_square.file - 1 };
        if ((get_piece(pos, left_move) != PIECE_NONE || 
             match_square(left_move, pos->flags.en_passant_target)) &&
            cur_square.rank + 1 < BOARD_RANK_COUNT &&
            cur_square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { cur_square.rank + 1, cur_square.file + 1 };
        if ((get_piece(pos, right_move) != PIECE_NONE || 
             match_square(right_move, pos->flags.en_passant_target)) &&
            cur_square.rank + 1 < BOARD_RANK_COUNT &&
            cur_square.file + 1 < BOARD_FILE_COUNT)
        {
            return_targets[counter++] = right_move;
        }
    }
    // Черный
    else if (color(piece) == COLOR_BLACK)
    {
        // Обычный
        square_t move = { cur_square.rank - 1, cur_square.file };
        if (get_piece(pos, move) == PIECE_NONE && 
            cur_square.rank - 1 >= 0)
        {
            return_targets[counter++] = move;
        }

        // Двойной
        if (get_piece(pos, move) == PIECE_NONE && 
            cur_square.rank == BLACK_PAWN_START_RANK)
        {
            square_t double_move = { cur_square.rank - 2, cur_square.file };
            if (get_piece(pos, double_move) == PIECE_NONE && 
                cur_square.rank - 2 >= 0)
            {
                return_targets[counter++] = double_move;
            }
        }

        // Взятие слева
        square_t left_move = { cur_square.rank - 1, cur_square.file - 1 };
        if (get_piece(pos, left_move) != PIECE_NONE || 
            match_square(left_move, pos->flags.en_passant_target) && 
            cur_square.rank - 1 >= 0 && 
            cur_square.file - 1 >= 0)
        {
            return_targets[counter++] = left_move;
        }

        // Взятие справа
        square_t right_move = { cur_square.rank - 1, cur_square.file + 1 };
        if (get_piece(pos, right_move) != PIECE_NONE || 
            match_square(right_move, pos->flags.en_passant_target) && 
            cur_square.rank - 1 >= 0 && 
            cur_square.file + 1 < BOARD_FILE_COUNT) 
        {
            return_targets[counter++] = right_move;
        }
    }

    return counter;
}

int get_knight_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece)
{
    int counter = 0;
    if (cur_square.rank > 0 && cur_square.file > 1) {
        targets[counter] = (square_t){
            .rank = cur_square.rank - 1,
            .file = cur_square.file - 2
        };
        counter++;
    }
    if (cur_square.rank > 0 && cur_square.file < BOARD_FILE_COUNT - 2) {
        targets[counter] = (square_t){
            .rank = cur_square.rank - 1,
            .file = cur_square.file + 2
        };
        counter++;
    }
    if (cur_square.rank > 1 && cur_square.file > 0){
        targets[counter] = (square_t){
            .rank = cur_square.rank - 2,
            .file = cur_square.file - 1
        };
        counter++;
    }
    if (cur_square.rank > 1 && cur_square.file < BOARD_FILE_COUNT - 1) {
        targets[counter] = (square_t){
            .rank = cur_square.rank - 2,
            .file = cur_square.file + 1
        };
        counter++;
    }
    if (cur_square.rank < BOARD_RANK_COUNT - 1 && cur_square.file > 1) {
        targets[counter] = (square_t){
            .rank = cur_square.rank + 1,
            .file = cur_square.file - 2
            };
        counter++;
    }
    if (cur_square.rank < BOARD_RANK_COUNT - 1 && cur_square.file < BOARD_FILE_COUNT - 2) {
        targets[counter] = (square_t){
            .rank = cur_square.rank + 1,
            .file = cur_square.file + 2
            };
        counter++;
    }
    if (cur_square.rank < BOARD_RANK_COUNT - 2 && cur_square.file > 0) {
        targets[counter] = (square_t){
            .rank = cur_square.rank + 2,
            .file = cur_square.file - 1
            };
        counter++;
    }
    if (cur_square.rank < BOARD_RANK_COUNT - 2 && cur_square.file < BOARD_FILE_COUNT - 1) {
        targets[counter] = (square_t){
            .rank = cur_square.rank + 2,
            .file = cur_square.file + 1
            };
        counter++;
    }
    return counter;
}

int get_bishop_moves(position_t* pos, square_t* return_targets, square_t square, piece_t piece)
{
    int counter = 0;
    int rank = square.rank;
    int file = square.file;

<<<<<<< Updated upstream
    int rank = cur_square.rank - 1;
    int file = cur_square.file - 1;
    while (rank >= 0 && file >= 0)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
        file--;
        counter++;
    }
    rank = cur_square.rank - 1;
    file = cur_square.file + 1;
    while (rank >= 0 && file < BOARD_FILE_COUNT)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
        file++;
        counter++;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file - 1;
    while (rank < BOARD_FILE_COUNT && file >= 0)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
        file--;
        counter++;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file + 1;
    while (rank < BOARD_FILE_COUNT && file < BOARD_FILE_COUNT)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
        file++;
        counter++;
=======
    for (int i = 1; rank - i > 0 && file - i > 0; ++i)
    {
        return_targets[counter++] = (square_t){ rank - i, file - i };
        if (color(get_piece(pos, (square_t){rank - i, file - i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank - i > 0 && file + i < BOARD_FILE_COUNT; ++i)
    {
        return_targets[counter++] = (square_t){ rank - i, file + i };
        if (color(get_piece(pos, (square_t){rank - i, file + i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank - i < BOARD_FILE_COUNT && file - i < BOARD_FILE_COUNT; ++i)
    {
        return_targets[counter++] = (square_t){ rank + i, file - i };
        if (color(get_piece(pos, (square_t){rank + i, file - i})) != COLOR_NONE) break;
    }

    for (int i = 1; rank + i < BOARD_FILE_COUNT && file + i < BOARD_FILE_COUNT; ++i)
    {
        return_targets[counter++] = (square_t){ rank + i, file + i };
        if (color(get_piece(pos, (square_t){rank + i, file + i})) != COLOR_NONE) break;
>>>>>>> Stashed changes
    }

    return counter;
}

int get_rook_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece)
{
    int counter = 0;

    int rank = cur_square.rank - 1;
    int file = cur_square.file;
    while (rank > 0)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
=======
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
        };
>>>>>>> Stashed changes
        counter++;
        if (pos->board[rank--][file] != PIECE_NONE) break;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file;
    while (rank < BOARD_RANK_COUNT)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
=======
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
        };
>>>>>>> Stashed changes
        counter++;
        if (pos->board[rank++][file] != PIECE_NONE) break;
    }
    rank = cur_square.rank;
    file = cur_square.file - 1;
    while (file > 0)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        file--;
=======
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
        };
>>>>>>> Stashed changes
        counter++;
        if (pos->board[rank][file--] != PIECE_NONE) break;
    }
    rank = cur_square.rank;
    file = cur_square.file + 1;
    while (file < BOARD_RANK_COUNT)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        file++;
=======
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
        };
>>>>>>> Stashed changes
        counter++;
        if (pos->board[rank][file++] != PIECE_NONE) break;
    }
    
    return counter;
}


int get_queen_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece)
{
    int counter = 0;
    int rank = cur_square.rank - 1;
    int file = cur_square.file - 1;
<<<<<<< Updated upstream
    while (rank >= 0 && file >= 0)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
=======

    while (rank > 0 && file > 0)
    {
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
        file--;
        counter++;
        if (pos->board[rank--][file--] != PIECE_NONE) break;
    }
    rank = cur_square.rank - 1;
    file = cur_square.file + 1;
<<<<<<< Updated upstream
    while (rank >= 0 && file < BOARD_FILE_COUNT)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
    while (rank > 0 && file < BOARD_FILE_COUNT)
    {
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
        file++;
        counter++;
        if (pos->board[rank--][file++] != PIECE_NONE) break;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file - 1;
<<<<<<< Updated upstream
    while (rank < BOARD_FILE_COUNT && file >= 0)
    {
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
    while (rank < BOARD_FILE_COUNT && file >0)
    {
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
        file--;
        counter++;
        if (pos->board[rank++][file--] != PIECE_NONE) break;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file + 1;
    while (rank < BOARD_FILE_COUNT && file < BOARD_FILE_COUNT)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
        file++;
        counter++;
        if (pos->board[rank++][file++] != PIECE_NONE) break;
    }
    rank = cur_square.rank - 1;
    file = cur_square.file;
    while (rank > 0)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank--;
        counter++;
        if (pos->board[rank--][file] != PIECE_NONE) break;
    }
    rank = cur_square.rank + 1;
    file = cur_square.file;
    while (rank < BOARD_RANK_COUNT)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        rank++;
        counter++;
        if (pos->board[rank++][file] != PIECE_NONE) break;
    }
    rank = cur_square.rank;
    file = cur_square.file - 1;
    while (file > 0)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        file--;
        counter++;
        if (pos->board[rank][file--] != PIECE_NONE) break;
    }
    rank = cur_square.rank;
    file = cur_square.file + 1;
    while (file < BOARD_RANK_COUNT)
    {
<<<<<<< Updated upstream
        if (pos->board[rank][file] != PIECE_NONE) break;
=======
>>>>>>> Stashed changes
        targets[counter] = (square_t){
            .rank = rank,
            .file = file
            };
        file++;
        counter++;
        if (pos->board[rank][file++] != PIECE_NONE) break;
    }
    return counter;
}

int get_king_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece)
{
    int counter = 0;
    if (cur_square.rank > 0) {
        if (cur_square.file > 0)
        {
            targets[counter] = (square_t){
                .rank = cur_square.rank - 1,
                .file = cur_square.file - 1
                };
            counter++;
        }
        if (cur_square.file < BOARD_FILE_COUNT - 2)
        {
            targets[counter] = (square_t){
                .rank = cur_square.rank - 1,
                .file = cur_square.file + 1
                };
            counter++;
        }
        targets[counter] = (square_t){
            .rank = cur_square.rank - 1,
            .file = cur_square.file
            };
        counter++;
    }
    if (cur_square.rank < BOARD_FILE_COUNT - 2) {
        if (cur_square.file > 0)
        {
            targets[counter] = (square_t){
                .rank = cur_square.rank + 1,
                .file = cur_square.file - 1
                };
            counter++;
        }
        if (cur_square.file < BOARD_FILE_COUNT - 2)
        {
            targets[counter] = (square_t){
                .rank = cur_square.rank + 1,
                .file = cur_square.file + 1
                };
            counter++;
        }
        targets[counter] = (square_t){
            .rank = cur_square.rank + 1,
            .file = cur_square.file
            };
        counter++;
    }
    if (cur_square.file > 0)
        {
            targets[counter] = (square_t){
                .rank = cur_square.rank,
                .file = cur_square.file - 1
                };
            counter++;
        }
    if (cur_square.file < BOARD_FILE_COUNT - 2)
    {
        targets[counter] = (square_t){
            .rank = cur_square.rank,
            .file = cur_square.file + 1
            };
        counter++;
    }  
    if (((color(piece) == COLOR_WHITE && pos->flags.can_white_ks_castle) || 
        (color(piece) == COLOR_BLACK && pos->flags.can_black_ks_castle)) && 
        pos->board[cur_square.rank][cur_square.file + 1] == PIECE_NONE &&
        pos->board[cur_square.rank][cur_square.file + 2] == PIECE_NONE &&
        cur_square.file < BOARD_FILE_COUNT - 3 )
    {
        targets[counter] = (square_t){
            .rank = cur_square.rank,
            .file = cur_square.file + 2
            };
        counter++;
    }
    if (((color(piece) == COLOR_WHITE && pos->flags.can_white_qs_castle) || 
        (color(piece) == COLOR_BLACK && pos->flags.can_black_qs_castle)) &&
        pos->board[cur_square.rank][cur_square.file - 1] == PIECE_NONE &&
        pos->board[cur_square.rank][cur_square.file - 2] == PIECE_NONE &&
        pos->board[cur_square.rank][cur_square.file - 3] == PIECE_NONE &&
        cur_square.file > 1)
    {
        targets[counter] = (square_t){
            .rank = cur_square.rank,
            .file = cur_square.file - 2
            };
        counter++;
    }
    return counter;
}

int get_moves(position_t* pos, square_t* targets, square_t cur_square, piece_t piece)
{
    switch (type(piece))
    {
        case PIECE_PAWN:
            return get_pawn_moves(pos, targets, cur_square, piece);
        case PIECE_KNIGHT:
            return get_knight_moves(pos, targets, cur_square, piece);
        case PIECE_BISHOP:
            return get_bishop_moves(pos, targets, cur_square, piece);
        case PIECE_ROOK:
            return get_rook_moves(pos, targets, cur_square, piece);
        case PIECE_QUEEN:
            return get_queen_moves(pos, targets, cur_square, piece);
        case PIECE_KING:
            return get_king_moves(pos, targets, cur_square, piece);
        default:
            return 0;
    }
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
        if (piece == PIECE_NONE) continue;
        // Оставляем только фигуры подходящего цвета
        if (is_white_move(pos) && color(piece) == COLOR_BLACK) continue;
        if (!is_white_move(pos) && color(piece) == COLOR_WHITE) continue;

        // Получаем возможные ходы
        square_t targets[BOARD_FILE_COUNT * BOARD_RANK_COUNT];
        int target_count = get_moves(pos, targets, square, piece);

        // Фильтруем ходы
        for (int i = 0; i < target_count; ++i) {
            if (color(piece) == color(pos->board[targets[i].rank][targets[i].file])) continue;
            
            move_t move = {
                .from = square,
                .to = targets[i],
                .piece = piece,
                .capture = pos->board[targets[i].rank][targets[i].file],
                .promote_to = piece,
                .castle = false,
                .en_passant = false
            };
            move_vector_push(moves, move);
        }
    }

    return moves;
}