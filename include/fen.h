#pragma once

#include "position.h"

#include <stdio.h>

#define FEN_STARTPOS "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"
#define FEN_TOKEN_DELIM " "

// FEN PARSING
typedef struct {
    const char *str;
    int pos;
    int len;
} token_t;

void position_set_fen(position_t *pos, const char *fen);

piece_t char_to_piece(char c);

static inline bool is_alpha(char c) {
    return  (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_';
}

static inline bool is_digit(char c) {
    return c >= '0' && c <= '9';
}

static inline bool is_alpha_numeric(char c) {
    return is_alpha(c) || is_digit(c);
}

static inline void fen_parse_error(const char *msg) {
    fprintf(stderr, "FEN parse error: %s\n", msg);
}