#include "fen.h"
#include "position.h"
#include "zobrist.h"

#include <string.h>
#include <ctype.h>
#include <stdlib.h>

token_t reader = {0};

static void fen_reader_init(const char* str) {
    reader.str = str;
    reader.len = strlen(reader.str);
    reader.pos = 0;
}

static inline bool is_at_end() {
    return reader.pos >= reader.len;
}

static inline char peek() {
    if (is_at_end()) return '\0';
    return reader.str[reader.pos];
}

static inline char peek_next() {
    if (reader.pos + 1 >= reader.len) return '\0';
    return reader.str[reader.pos + 1];
}

static inline char advance() {
    return reader.str[reader.pos++];
}

static inline bool match(char expected) {
    if (is_at_end()) return false;
    if (reader.str[reader.pos] != expected) return false;

    reader.pos++;
    return true;
}

piece_t char_to_piece(char c)
{
    piece_t piece = PIECE_NONE;
    switch (c)
    {
    case 'p':
        piece = BLACK_PAWN;
        break;
    case 'n':
        piece = BLACK_KNIGHT;
        break;
    case 'b':
        piece = BLACK_BISHOP;
        break;
    case 'r':
        piece = BLACK_ROOK;
        break;
    case 'q':
        piece = BLACK_QUEEN;
        break;
    case 'k':
        piece = BLACK_KING;
        break;
    case 'P':
        piece = WHITE_PAWN;
        break;
    case 'N':
        piece = WHITE_KNIGHT;
        break;
    case 'B':
        piece = WHITE_BISHOP;
        break;
    case 'R':
        piece = WHITE_ROOK;
        break;
    case 'Q':
        piece = WHITE_QUEEN;
        break;
    case 'K':
        piece = WHITE_KING;
        break;
    default:
        piece = PIECE_NONE;
        break;
    }

    return piece;
}

void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;    

    // Обнуляем битборды
    memset(pos->pieces, 0, sizeof(pos->pieces));
    memset(pos->occupancy, 0, sizeof(pos->occupancy));
    for (square_t sq = SQ_A1; sq <= SQ_H8; ++sq)
        pos->mailbox[sq] = PIECE_NONE;

    fen_reader_init(fen);

    int8_t rank = RANKS - 1;
    int8_t file = 0;

    while (!is_at_end())
    {
        char c = advance();
        if (is_alpha(c)) {
            piece_t piece = char_to_piece(c);
            square_t sq = to_square(rank, file);
            piece_set(pos, piece, sq);
            file++;
        }
        else if(is_digit(c)) {
            for (int i = 0; i < c - '0'; ++i) {
                file++;
            }
        }
        else if(c == '/') {
            file = 0;
            rank--;
        }
        else if(c == ' ') {
            break;
        }
        else {
            fen_parse_error("Invalid board layout");
            return;
        }
    }

    // Очерёдность хода
    pos->flags.side_to_move = WHITE;
    while (!is_at_end()) {
        char c = advance();
        if (c == 'w') 
            pos->flags.side_to_move = WHITE;
        else if (c == 'b') 
            pos->flags.side_to_move = BLACK;
        else if (c == ' ')
            break;
        else {
            fen_parse_error("Invalid side to move");
            return;
        }
    }

    // Возможность рокировок
    pos->flags.can_white_ks_castle = false;
    pos->flags.can_white_qs_castle = false;
    pos->flags.can_black_ks_castle = false; 
    pos->flags.can_black_qs_castle = false;
    while (!is_at_end())
    {
        char c = advance();

        if (c == 'K') {
            pos->flags.can_white_ks_castle = true;
        }
        else if (c == 'Q') {
            pos->flags.can_white_qs_castle = true;
        }
        else if (c == 'k') {
            pos->flags.can_black_ks_castle = true;
        }
        else if (c == 'q') {
            pos->flags.can_black_qs_castle = true;
        }
        else if (c == '-') {
            continue;
        }
        else if (c == ' ') {
            break;
        }
        else {
            fen_parse_error("Invalid castling rights");
            return;
        }
    }

    // Проходимое поле
    pos->flags.ep_target = SQUARE_NONE;
    file = -1;
    rank = -1;
    while (!is_at_end())
    {
        char c = advance();
        if (c == '-') {
            pos->flags.ep_target = SQUARE_NONE;
            break;
        }
        else if (isalpha(c)) {
            file = c - 'a';
        }
        else if (isdigit(c)) {
            rank = c - '0' - 1;
        }
        else if (c == ' ') {
            pos->flags.ep_target = to_square(rank, file);
            break;
        }
        else {
            fen_parse_error("Invalid en passant target");
            return;
        }
    }

    // Количество сделанных полуходов
    pos->flags.halfmoves = 0;
    char c = advance();
    if (is_digit(c)) {
        int ply_count = atoi(reader.str + reader.pos); // TODO: сделать лучше
        pos->flags.halfmoves = ply_count;
    }

    // Zobrist
    pos->hash_history_count = 0;
    pos_hash_push(pos, zobrist_compute(pos));
}
