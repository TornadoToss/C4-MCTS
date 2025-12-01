#pragma once

#include "GameBoard.h"
#include <vector>
#include <algorithm>

class GameState
{
public:
	GameBoard gameBoard;
	GameAction gameAction;

	GameState();

	void setAndApplyAction(GameAction newAction);
	std::vector<int> getPossibleMoves();
	std::vector<std::pair<int, MOVE_QUALITY>> getMovesByQuality(BOARD_SQUARE_STATE nextPlayer);
	GameMoveList getMoveList(BOARD_SQUARE_STATE thisTurn, bool print = false);
	void printBoard();
	BOARD_SQUARE_STATE checkWin(bool printWinType = false);

};

char getCharForState(BOARD_SQUARE_STATE printState);
