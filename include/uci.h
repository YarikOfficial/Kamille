#pragma once

#define UCI_INPUT_DELIM " \r\n\t"
#define COMMAND_LIMIT 1042 * 16

void uci_repl();

// Closes the chess engine 
void uci_quit();
// Tells the engine to switch to UCI mode
void uci_uci();
// Used to let the engine know that the next position 
// it receives will be from a different game.
void uci_newgame();
// Used to synchronize the engine. 
// Use after sending a command that might take some time.
void uci_isready();
// Used to change the internal parameters of a chess engine.
void uci_setoption();
// Used to tell the engine to setup the provided position.
void uci_position();
// Tells the engine to start calculation.
void uci_go();
// Tells the engine to halt calculation as soon as possible.
void uci_stop();
// Tells the engine that the player has played the expected move.
void uci_ponderhit();