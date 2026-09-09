#include <stdbool.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>

#include "position.h"

char piece_to_char(piece_t piece) {
    char c = ' ';
    switch (type(piece))
    {
    case PIECE_PAWN:
        c = 'p';
        break;
    case PIECE_KNIGHT:
        c = 'n';
        break;
    case PIECE_BISHOP:
        c = 'b';
        break;
    case PIECE_ROOK:
        c = 'r';
        break;
    case PIECE_QUEEN:
        c = 'q';
        break;
    case PIECE_KING:
        c = 'k';
        break;
    default:
        c = '-';
        break;
    }

    if (color(piece) == COLOR_WHITE) 
        c = toupper(c);

    return c;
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

void position_print_board(position_t *pos) {
    for (int rank = BOARD_RANK_COUNT - 1; rank >= 0; --rank) {
        for (int file = 0; file < BOARD_FILE_COUNT; ++file)
        {
            square_t square = {.rank = rank, .file = file};
            char piece = piece_to_char(get_piece(pos, square));
            printf("%c", piece);
        }
        printf("\n");
    }
    printf("\n");
}

void position_print_flags(position_t *pos) {
    printf("Side to move: %c\n", pos->flags.side_to_move == COLOR_WHITE ? 'w' : 'b');
    printf("Half moves: %d\n", pos->flags.half_moves);
    int ep_rank = pos->flags.en_passant_target.rank;
    int ep_file = pos->flags.en_passant_target.file;
    if (ep_rank != -1 && ep_file != -1)
        printf("En passant target: %c%d\n", ep_file + 'a', ep_rank + 1);
    else
        printf("En passant target: None\n");
    printf("Castling rights: %c%c%c%c\n", 
        pos->flags.can_white_ks_castle ? 'K' : '-',
        pos->flags.can_white_qs_castle ? 'Q' : '-',
        pos->flags.can_black_ks_castle ? 'k' : '-',
        pos->flags.can_black_qs_castle ? 'q' : '-');
    printf("\n");
}

void position_print(position_t *pos) {
    position_print_board(pos);
    position_print_flags(pos);
}

typedef struct {
    const char *str;
    int pos;
    int len;
} token_t;

token_t reader = {0};

static void fen_reader_init(const char* str) {
    reader.str = str;
    reader.len = strlen(reader.str);
    reader.pos = 0;
}

static bool is_at_end() {
    return reader.pos >= reader.len;
}

static char peek() {
    if (is_at_end()) return '\0';
    return reader.str[reader.pos];
}

static char peek_next() {
    if (reader.pos + 1 >= reader.len) return '\0';
    return reader.str[reader.pos + 1];
}

static char advance() {
    return reader.str[reader.pos++];
}

static bool match(char expected) {
    if (is_at_end()) return false;
    if (reader.str[reader.pos] != expected) return false;

    reader.pos++;
    return true;
}

static bool is_alpha(char c) {
    return  (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_';
}

static bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static bool is_alpha_numeric(char c) {
    return is_alpha(c) || is_digit(c);
}

static void fen_parse_error(const char *msg) {
    fprintf(stderr, "FEN parse error: %s\n", msg);
}

// rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;    

    fen_reader_init(fen);

    int rank = BOARD_RANK_COUNT - 1;
    int file = 0;

    while (!is_at_end())
    {
        char c = advance();
        if (is_alpha(c)) {
            pos->board[rank][file] = char_to_piece(c);
            file++;
        }
        else if(is_digit(c)) {
            for (int i = 0; i < c - '0'; ++i) {
                pos->board[rank][file] = PIECE_NONE;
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
    pos->flags.side_to_move = (advance() == 'w') ? COLOR_WHITE : COLOR_BLACK;
    if (is_at_end()) {
        fen_parse_error("Invalid side to move");
        return;
    }
    advance();
    if (is_at_end()) {
        fen_parse_error("Invalid side to move");
        return;
    } // ????

    // Возможность рокировок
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
        else if (c == ' ') {
            break;
        }
        else {
            fen_parse_error("Invalid castling rights");
            return;
        }
    }

    // Проходимое поле
    while (!is_at_end())
    {
        char c = advance();
        if (c == '-') {
            pos->flags.en_passant_target = SQUARE_NONE;
        }
        else if (isalpha(c)) {
            pos->flags.en_passant_target.file = c - 'a';
        }
        else if (isdigit(c)) {
            pos->flags.en_passant_target.rank = c - '0' - 1;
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
    char c = advance();
    if (is_digit(c)) {
        int ply_count = atoi(reader.str + reader.pos); // TODO: сделать лучше
        pos->flags.half_moves = ply_count;
    }

    position_print(pos);
}

void position_get_fen(position_t *pos, const char *fen) {

}