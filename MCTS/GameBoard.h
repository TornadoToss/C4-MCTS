#pragma once
#include "vector"
#include "map"

// define enum's and structs used in the game
enum BOARD_SQUARE_STATE { NONE, CIRCLE, CROSS };
enum MOVE_QUALITY {BAD, NEUTRAL, BLOCK, WIN};

struct GameBoard
{
	BOARD_SQUARE_STATE board[7][6]{ { BOARD_SQUARE_STATE::NONE } };
};

struct GameAction
{
	int col;
	BOARD_SQUARE_STATE playerMove;

public:
	GameAction(int newCol, BOARD_SQUARE_STATE move)
	{
		col = newCol;
		playerMove = move;
	}

	GameAction()
	{
		playerMove = BOARD_SQUARE_STATE::NONE;
		col = 0;
	}
};

struct GameMoveList
{
	std::map<int, int> winningMoves;
	std::map<int, int> blockingMoves;
	std::map<int, int> badMoves;
};
