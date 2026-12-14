#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./build/stockfish19 name=Stockfish \
                  option.UCI_LimitStrength=true option.UCI_Elo=2000 \
          -openings file=fastchess_book.epd order=random plies=4 \
          -each tc=10+0.1 \
          -rounds 20 -repeat -concurrency 4 \
          -pgnout file="./build/games.pgn" \
          -output format=cutechess \
          -log file=./build/fastchess.log level=trace engine=true realtime=true
          #-sprt 
