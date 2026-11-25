#!/bin/sh
fastchess -engine cmd=./build/Kamille name=Kamille \
          -engine cmd=./build/Kamille name=Kamille \
          -openings file=fastchess_book.epd order=random \
          -each tc=10 #option.Hash=64 \
          -rounds 2 \
          -repeat \
          -concurrency 4