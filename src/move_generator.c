#include "move_generator.h"

typedef struct move_vector_s {
    move_t *array;
    int size;
    int cap;
} move_vector_t;

move_vector_t* move_vector_init() {
    
}

void move_vector_free(move_vector_t *mv) {

}

void move_vector_push(move_t *move) {

}

void move_vector_set(move_t *move, int idx) {

}

move_vector_t* find_all_steps(square_t square, piece_t piece)
{
    switch (abs(piece))
    {
    case constant expression:
        /* code */
        break;
    
    default:
        break;
    }
}

move_vector_t* generate_moves(position_t *pos)
{
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank)
    {
        for (int file = 0; file < BOARD_FILE_COUNT; ++file)
        {
            if (pos->side_to_move && pos->board[rank][file] > 0)
            {
                square_t cur_square = {.rank = rank, .file = file};
                piece_t cur_piece
            }
        }
    }
}