#include "fen.h"
#include "position.h"
#include "zobrist.h"

#include <string.h>
#include <ctype.h>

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
    int sign = islower(c) ? -1 : 1;
    switch (tolower(c))
    {
    case 'p':
        piece = PIECE_PAWN * sign;
        break;
    case 'n':
        piece = PIECE_KNIGHT * sign;
        break;
    case 'b':
        piece = PIECE_BISHOP * sign;
        break;
    case 'r':
        piece = PIECE_ROOK * sign;
        break;
    case 'q':
        piece = PIECE_QUEEN * sign;
        break;
    case 'k':
        piece = PIECE_KING * sign;
        break;
    default:
        piece = PIECE_NONE;
        break;
    }

    return piece;
}

void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;    

    memset(pos->board, PIECE_NONE, BOARD_RANKS * BOARD_FILES);

    fen_reader_init(fen);

    int rank = BOARD_RANKS - 1;
    int file = 0;

    while (!is_at_end())
    {
        char c = advance();
        if (is_alpha(c)) {
            piece_t piece = char_to_piece(c);
            square_t square = (square_t){rank, file};
            set_piece(pos, square, piece);

            if (match_piece(piece, PIECE_KING))
                pos->kings[is_white(piece)] = square;

            file++;
        }
        else if(is_digit(c)) {
            for (int i = 0; i < c - '0'; ++i) {
                set_empty(pos, rank, file);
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
    pos->flags.side_to_move = COLOR_WHITE;
    while (!is_at_end()) {
        char c = advance();
        if (c == 'w') 
            pos->flags.side_to_move = COLOR_WHITE;
        else if (c == 'b') 
            pos->flags.side_to_move = COLOR_BLACK;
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
    while (!is_at_end())
    {
        char c = advance();
        if (c == '-') {
            pos->flags.ep_target = SQUARE_NONE;
        }
        else if (isalpha(c)) {
            pos->flags.ep_target.file = c - 'a';
        }
        else if (isdigit(c)) {
            pos->flags.ep_target.rank = c - '0' - 1;
        }
        else if (c == ' ') {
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
    position_hash_push(pos, zobrist_compute(pos));
}