#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./build/Kamille_v1 name=Kamille_v1 \
          -openings file=fastchess_book.epd format=epd order=random \
          -each tc=30+0.1 \
          -rounds 1000 -repeat -concurrency 8 \
          -pgnout file="./build/games.pgn" append=false \
          -output format=fastchess \
          -log file=./build/fastchess.log level=info engine=true realtime=true append=false \
          -sprt elo0=0 elo1=5 alpha=0.05 beta=0.05
        #   -engine cmd=./build/DeepSeekEngine name=ScratchEngine \
        #   -engine cmd=./build/stockfish19 name=Stockfish \
        #   -engine cmd=./build/CodingAdventureBot name=CodingAdventureBot \
        #           option.UCI_LimitStrength=true option.UCI_Elo=2800 \