#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./build/Kamille_v1 name=Kamille_v1 \
          -openings file=fastchess_book.epd order=random plies=4 \
          -each tc=10+0.1 \
          -rounds 50 -repeat -concurrency 8 \
          -pgnout file="./build/games.pgn" \
          -output format=cutechess \
          -log file=./build/fastchess.log level=trace engine=true realtime=true

        #-sprt 
        #   -engine cmd=./build/DeepSeekEngine name=ScratchEngine \
        #   -engine cmd=./build/stockfish19 name=Stockfish \
        #   -engine cmd=./build/CodingAdventureBot name=CodingAdventureBot \
        #           option.UCI_LimitStrength=true option.UCI_Elo=2800 \