#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./build/stockfish19 name=Stockfish option.UCI_Elo=1500 \
          -openings file=fastchess_book.epd order=random plies=4 \
          -each tc=10 \
          -rounds 200 -repeat \
          -concurrency 4 \
          -pgnout "./build/games.pgn" \
          -output games