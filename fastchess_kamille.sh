#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille_latest \
          -engine cmd=./engines/Kamille_v1 name=Kamille_v1 \
          -engine cmd=./engines/Kamille_v1 name=Kamille_v2 \
          -openings file=./books/8moves_v3.pgn format=pgn order=random \
          -each tc=120+1 \
          -tournament gauntlet \
          -rounds 100 -repeat -concurrency 14 \
          -pgnout file="./build/games.pgn" append=false \
          -output format=fastchess \
          -log file=./build/fastchess.log level=trace engine=true realtime=true append=false
