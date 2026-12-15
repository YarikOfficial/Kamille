#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./engines/Kamille_v1 name=Kamille_v1 \
          -openings file=./books/8moves_v3.pgn format=pgn order=random \
          -each tc=60+0.1 \
          -rounds 500 -repeat -concurrency 8 \
          -pgnout file="./build/games.pgn" append=false \
          -output format=fastchess \
          -log file=./build/fastchess.log level=info engine=true realtime=true append=false \
          -sprt elo0=0 elo1=30 alpha=0.05 beta=0.05