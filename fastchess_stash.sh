#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./engines/stash_12 name=Stash_12 \
          -engine cmd=./engines/stash_17 name=Stash_17 \
          -engine cmd=./engines/stash_20 name=Stash_20 \
          -openings file=./books/8moves_v3.pgn format=pgn order=random \
          -tournament gauntlet \
          -each tc=120+1 \
          -rounds 250 -repeat -concurrency 14 \
          -pgnout file="./build/games.pgn" append=false \
          -output format=fastchess \
          -log file=./build/fastchess.log level=trace engine=true realtime=true append=false
