#include <stdlib.h>
#include <tgmath.h>

#include "move_generator.h"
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

int get_moves(square_t* targets, square_t cur_square, piece_t piece)
{
    int counter = 0;

    switch (abs(piece))
    {
        case PIECE_PAWN:
            // Возможность двойного хода
            if (piece > 0)
            {
                if (cur_square.rank == 1)
                {
                    targets[counter] = (square_t){
                    .file = cur_square.file, 
                    .rank = cur_square.rank + 2
                    };
                    counter++;
                }
                targets[counter] = (square_t){
                    .file = cur_square.file, 
                    .rank = cur_square.rank + 1
                };
                counter++;  
            }
            else if (piece < 0 && cur_square.rank == BOARD_RANK_COUNT - 2)
            {

                if (cur_square.rank == BOARD_RANK_COUNT - 2)
                {
                    targets[counter] = (square_t){
                    .file = cur_square.file, 
                    .rank = cur_square.rank - 2
                    };
                    counter++;
                }
                targets[counter] = (square_t){
                    .file = cur_square.file, 
                    .rank = cur_square.rank - 1
                };
                counter++;  
            }  
            break;
        
        case PIECE_KNIGHT:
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
        case PIECE_BISHOP:
            for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
            for (int file = 0; file < BOARD_FILE_COUNT; ++file)
            {
                if (abs(cur_square.rank - cur_square.file) == abs(rank - file) && !(cur_square.rank == rank && cur_square.file == file))
                {
                    targets[counter] = (square_t){
                        .rank = rank,
                        .file = file
                        };
                    counter++;
                }
            }
        case PIECE_ROOK:
            for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
            for (int file = 0; file < BOARD_FILE_COUNT; ++file)
            {
                if ((cur_square.rank == rank || cur_square.file == file) && !(cur_square.rank == rank && cur_square.file == file))
                {
                    targets[counter] = (square_t){
                        .rank = rank,
                        .file = file
                        };
                    counter++;
                }
            }
            
        case PIECE_QUEEN:
            for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
            for (int file = 0; file < BOARD_FILE_COUNT; ++file)
            {
                if ((cur_square.rank == rank || cur_square.file == file || abs(cur_square.rank - cur_square.file) == abs(rank - file)) && !(cur_square.rank == rank && cur_square.file == file))
                {
                    targets[counter] = (square_t){
                        .rank = rank,
                        .file = file
                        };
                    counter++;
                }
            }
            
        case PIECE_KING:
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
            else if (cur_square.file < BOARD_FILE_COUNT - 2)
            {
                targets[counter] = (square_t){
                    .rank = cur_square.rank,
                    .file = cur_square.file + 1
                    };
                counter++;
            }  
            
        default:
            break;
    }
    return counter;
}

move_vector_t* generate_moves(position_t *pos)
{
    move_vector_t *moves = move_vector_init();

    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        if (pos->board[rank][file] == 0) continue;
        if (pos->side_to_move == WHITE && pos->board[rank][file] < 0) continue;
        if (pos->side_to_move == BLACK && pos->board[rank][file] > 0) continue;

        square_t cur_square = {.rank = rank, .file = file};
        piece_t cur_piece = pos->board[rank][file];

        square_t targets[BOARD_FILE_COUNT * BOARD_RANK_COUNT];
        int target_count = 0;
        target_count = get_moves(targets, cur_square, cur_piece);

        for (int i = 0; i < target_count; ++i) {
            move_t move = {
                .from = cur_square,
                .to = targets[i],
                .piece = cur_piece,
                .capture = false,
                .promote_to = cur_piece,
                .castle = false,
                .en_passant = false
            };
            move_vector_push(moves, move);
        }
    }

    return moves;
}