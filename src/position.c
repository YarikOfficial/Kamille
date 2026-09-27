#include <string.h>
#include <ctype.h>

#include "evaluate.h"
#include "position.h"
#include "zobrist.h"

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
}

void position_print_flags(position_t *pos) {
    printf("Side to move: %c\n", pos->flags.side_to_move == COLOR_WHITE ? 'w' : 'b');
    printf("Half moves: %lu\n", pos->flags.half_moves);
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
}

void print_position(position_t *pos) {
    position_print_board(pos);
    position_print_flags(pos);
    printf("Evaluation: %d\n", evaluate(pos));
}

void position_set_fen(position_t *pos, const char *fen) {
    if (!pos) return;    

    memset(pos->board, PIECE_NONE, BOARD_RANK_COUNT * BOARD_FILE_COUNT);
    pos->hash_history_count = 0;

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
    pos->flags.en_passant_target = SQUARE_NONE;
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
    pos->flags.half_moves = 0;
    char c = advance();
    if (is_digit(c)) {
        int ply_count = atoi(reader.str + reader.pos); // TODO: сделать лучше
        pos->flags.half_moves = ply_count;
    }

    zobrist_compute(pos);
}

void position_get_fen(position_t *pos, const char *fen) {

}

square_t find_king(position_t *pos, color_t side) {
    for (int rank = 0; rank < BOARD_RANK_COUNT; ++rank) {
    for (int file = 0; file < BOARD_FILE_COUNT; ++file)
    {
        square_t square = {.rank = rank, .file = file};
        piece_t piece = get_piece(pos, square);

        if (match_piece(piece, PIECE_KING) && color(piece) == side)
            return square;
    }}
    return SQUARE_NONE;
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
    for (int i = 0; i < DIRECTIONS_COUNT; ++i) {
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
    }}

    return false;
}

bool is_square_attacked(position_t *pos, square_t square, color_t by_side)
{
    return is_attacked_by_pawn(pos, square, by_side) ||
           is_attacked_by_knight(pos, square, by_side) || 
           is_attacked_from_directions(pos, square, by_side);
}