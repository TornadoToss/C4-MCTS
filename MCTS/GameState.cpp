#include "GameState.h"
#include <cstddef>
#include <iostream>


GameState::GameState()
{
	
}

/**
* setAndApplyAction will update the game state with the provided action and update the game board 
*/
void GameState::setAndApplyAction(GameAction newAction)
{
	gameAction = newAction;

	// get the lowest empty space in a given column
	int y = 0;
	for (y; y < 6; y++) {
		if (gameBoard.board[newAction.col][y] == BOARD_SQUARE_STATE::NONE) break;
	}

	// update the board
	gameBoard.board[newAction.col][y] = newAction.playerMove;
}

/**
getPossibleMoves will return all possible moves from the stored board state
*/
std::vector<int> GameState::getPossibleMoves()
{
	std::vector<int> possibleMoves;

	for (int i = 0; i < 7; i++)
	{
		// top space is unoccupied so column isn't full
		if (gameBoard.board[i][5] == BOARD_SQUARE_STATE::NONE)
		{
			// if currently empty,add to possible moves
			possibleMoves.push_back(i);
		}
	}

	return possibleMoves;
}

std::vector<std::pair<int, MOVE_QUALITY>> GameState::getMovesByQuality(BOARD_SQUARE_STATE nextPlayer)
{
	std::vector<int> possibleMoves = getPossibleMoves();
	GameMoveList moveList = getMoveList(nextPlayer);

	std::vector<std::pair<int, MOVE_QUALITY>> movesByQual;
	for (int i : possibleMoves) {
		MOVE_QUALITY qual = NEUTRAL;
		if (moveList.winningMoves.count(i) > 0) qual = WIN;
		else if (moveList.blockingMoves.count(i) > 0) qual = BLOCK;
		else if (moveList.badMoves.count(i) > 0) qual = BAD;
		movesByQual.push_back(std::make_pair(i, qual));
	}
	std::sort(movesByQual.begin(), movesByQual.end(), [](auto& left, auto& right) { return left.second > right.second; });
	return movesByQual;
}

// getMoveList will return all moves that either result in connect 4, or block a possible connect 4
GameMoveList GameState::getMoveList(BOARD_SQUARE_STATE thisTurn, bool print)
{
	std::map<int, int> winningMoves;
	std::map<int, int> blockingMoves;
	std::map<int, int> badMoves;

	// Number of pieces of the same state type in a row
	int inARow = 0;
	// What state these pieces are
	BOARD_SQUARE_STATE rowType = BOARD_SQUARE_STATE::NONE;
	// What column a gap exists in for a potential row of 4
	int gapAt = -1;

	// for each row:
	// for col 0-3:
	// for the next 4 cols:
	// if state::none, gap at column
	// if !none, rowtype is that type
	// if 3 cols are of rowtype and one is none, you have a potential hit
	// if any col is of not rowtype, or theres more than 1 gap, break

	// check each row for a match
	// (i goes up y axis, j iterates left along x axis)
	for (int i = 0; i < 6; i++)
	{
		for (int j = 0; j <= 3; j++) {
			gapAt = -1;
			inARow = 0;
			rowType = BOARD_SQUARE_STATE::NONE;

			for (int c = 0; c <= 3; c++) {
				// gap found - break if gap already exists, set gap to this otherwise
				if (gameBoard.board[j + c][i] == BOARD_SQUARE_STATE::NONE) {
					if (gapAt != -1) break;
					gapAt = c;
				}
				// counter of some type found
				else {
					// if it's the first counter we've found, set rowtype
					if (rowType == BOARD_SQUARE_STATE::NONE) rowType = gameBoard.board[j + c][i];

					// counter of same type found
					if (gameBoard.board[j + c][i] == rowType) {
						inARow++;
					}
					// counter of opposite type found, die
					else break;
				}
			}
			// if we found 3 counters and a gap, there's a good move at the gap position
			// TODO: check that for y > 0, the gap has a piece in (y-1) so that a piece in that column would actually line up
			// if it doesn't, but would create a piece in (y-1), the move would actually be bad
			if (gapAt != -1 && inARow == 3) {
				if (print) std::cout << "horizontal" << std::endl;
				if (i == 0 || gameBoard.board[j + gapAt][i - 1] != BOARD_SQUARE_STATE::NONE) {
					if (rowType == thisTurn) winningMoves[j + gapAt]++;
					else blockingMoves[j + gapAt]++;
				}
				else if (i == 1 && gameBoard.board[j + gapAt][0] == BOARD_SQUARE_STATE::NONE) badMoves[j + gapAt]++;
				else if (i>1 && gameBoard.board[j+gapAt][i-1] == BOARD_SQUARE_STATE::NONE && gameBoard.board[j+gapAt][i-2] != BOARD_SQUARE_STATE::NONE) 
					badMoves[j + gapAt]++;
			}
		}
	}

	// for each column:
	// break if full (y = 5 is not none)
	// break if not enough to make 4 (y = 2 is none)
	// from the first not-empty space, if the two below are of the same type, good move

	// Check each column
	// (i goes along x axis, j goes down along y)
	for (int i = 0; i < 7; i++)
	{
		// skip columns that are full
		while (gameBoard.board[i][5] != BOARD_SQUARE_STATE::NONE && i < 7) i++;
		if (i == 7) break;

		for (int j = 5; j >= 2; j--) {
			// Continue downward until we find the first piece in the column
			if (gameBoard.board[i][j] == BOARD_SQUARE_STATE::NONE) continue;

			// If the two pieces below the top piece are the same type, this is 3 in a row, hence good move
			rowType = gameBoard.board[i][j];
			if (gameBoard.board[i][j - 1] == rowType && gameBoard.board[i][j - 2] == rowType) {
				if (print) std::cout << "vertical" << std::endl;
				if (rowType == thisTurn) winningMoves[i]++;
				else blockingMoves[i]++;
			}
			// Break since we don't need to evaluate for 3-in-a-row below the top piece
			break;
		}
	}

	// Check up-right diagonals
	const int initX[6] = { 0, 0, 0, 1, 2, 3 };
	const int initY[6] = { 2, 1, 0, 0, 0, 0 };
	for (int i = 0; i < 6; i++) {
		int x = initX[i];
		int y = initY[i];

		do {
			gapAt = -1;
			inARow = 0;
			rowType = BOARD_SQUARE_STATE::NONE;
			// check the next 4 along from the current x/y pos
			for (int c = 0; c <= 3; c++) {
				// gap found - break if gap already exists, set gap to this otherwise
				if (gameBoard.board[x + c][y + c] == BOARD_SQUARE_STATE::NONE) {
					if (gapAt != -1) break;
					gapAt = c;
				}
				// counter of some type found
				else {
					// if it's the first counter we've found, set rowtype
					if (rowType == BOARD_SQUARE_STATE::NONE) rowType = gameBoard.board[x + c][y + c];

					// counter of same type found
					if (gameBoard.board[x + c][y + c] == rowType) {
						inARow++;
					}
					// counter of opposite type found, die
					else break;
				}
			}
			// if we found 3 counters and a gap, there may be a good or bad move at the gap position,
			// depending on whether or not a piece in that column would result in connect 4 now, or next turn
			if (gapAt != -1 && inARow == 3) {
				if (print) std::cout << "up right diag" << std::endl;
				if (y + gapAt == 0 || gameBoard.board[x + gapAt][y + gapAt - 1] != BOARD_SQUARE_STATE::NONE) {
					if (rowType == thisTurn) winningMoves[x + gapAt]++;
					else blockingMoves[x + gapAt]++;
				}
				else if (y+gapAt == 1 && gameBoard.board[x + gapAt][0] == BOARD_SQUARE_STATE::NONE) badMoves[x + gapAt]++;
				else if (y+gapAt > 1 && gameBoard.board[x + gapAt][y+gapAt - 1] == BOARD_SQUARE_STATE::NONE && gameBoard.board[x + gapAt][y+gapAt - 2] != BOARD_SQUARE_STATE::NONE)
					badMoves[x + gapAt]++;
			}
			// Increment X and Y, and if the space 3 along would be OOB on either axis, go to the next initX/Y pos for checking
			x++; y++;
			if ((x + 3) > 6 || (y + 3) > 5) break;
		} while (true);
	}

	// Check down-right diagonals
	for (int i = 0; i < 6; i++) {
		int x = initX[i];
		int y = 5 - initY[i];

		do {
			gapAt = -1;
			inARow = 0;
			rowType = BOARD_SQUARE_STATE::NONE;

			// check the next 4 along from the current x/y pos
			for (int c = 0; c <= 3; c++) {
				// gap found - break if gap already exists, set gap to this otherwise
				if (gameBoard.board[x + c][y - c] == BOARD_SQUARE_STATE::NONE) {
					if (gapAt != -1) break;
					gapAt = c;
				}
				// counter of some type found
				else {
					// if it's the first counter we've found, set rowtype
					if (rowType == BOARD_SQUARE_STATE::NONE) rowType = gameBoard.board[x + c][y - c];

					// counter of same type found
					if (gameBoard.board[x + c][y - c] == rowType) {
						inARow++;
					}
					// counter of opposite type found, die
					else break;
				}
			}
			// if we found 3 counters and a gap, there may be a good or bad move at the gap position,
			// depending on whether or not a piece in that column would result in connect 4 now, or next turn
			if (gapAt != -1 && inARow == 3) {
				if (print) std::cout << "down right diag" << std::endl;
				if (y - gapAt == 0 || gameBoard.board[x + gapAt][y - gapAt - 1] != BOARD_SQUARE_STATE::NONE) {
					if (rowType == thisTurn) winningMoves[x + gapAt]++;
					else blockingMoves[x + gapAt]++;
				}
				else if (y - gapAt == 1 && gameBoard.board[x + gapAt][0] == BOARD_SQUARE_STATE::NONE) badMoves[x + gapAt]++;
				else if (y - gapAt > 1 && gameBoard.board[x + gapAt][y - gapAt - 1] == BOARD_SQUARE_STATE::NONE && gameBoard.board[x + gapAt][y - gapAt - 2] != BOARD_SQUARE_STATE::NONE)
					badMoves[x + gapAt]++;
			}
			// Increment X and Y, and if the space 3 along would be OOB on either axis, go to the next initX/Y pos for checking
			x++; y--;
			if ((x + 3) > 6 || (y - 3) < 0) break;
		} while (true);
	}

	GameMoveList moveList;
	moveList.winningMoves = winningMoves;
	moveList.blockingMoves = blockingMoves;
	moveList.badMoves = badMoves;
	if (!print) return moveList;

	if (winningMoves.size() > 0) {
		std::cout << "Winning moves for " << thisTurn << " at columns : ";
		for (auto g : winningMoves) {
			std::cout << g.first << ", ";
		}
		std::cout << std::endl;
		//printBoard();
	}
	if (blockingMoves.size() > 0) {
		std::cout << "Blocking moves at columns: ";
		for (auto bl : blockingMoves) {
			std::cout << bl.first << ", ";
		}
		std::cout << std::endl;
	}
	if (badMoves.size() > 0) {
		std::cout << "Bad moves at columns: ";
		for (auto b : badMoves) {
			std::cout << b.first << ", ";
		}
		std::cout << std::endl;
	}
	
	return moveList;
}


/**
* getCharForState will return a character to represent each BOARD_SQUARE_STATE
*/
char getCharForState(BOARD_SQUARE_STATE printState)
{
	// Print characters for specific states
	switch (printState)
	{
	case BOARD_SQUARE_STATE::NONE:
		return '.';
	case BOARD_SQUARE_STATE::CROSS:
		return 'X';
	case BOARD_SQUARE_STATE::CIRCLE:
		return 'O';
	}

	return ' ';
}

/**
* printBoard will output the current game state to the command line
*/
void GameState::printBoard() {
	// i = y axis, j = x axis
	std::cout << "  0   1   2   3   4   5   6\n";
	for (int i = 5; i >= 0; i--)
	{
		std::cout << "|";
		for (int j = 0; j < 7; j++)
		{
			std::cout << " " << getCharForState(gameBoard.board[j][i]) << " |";
		}
		std::cout << "\n";
	}
	std::cout << std::endl;
}

/**
* checkWin will check if the stored board state is a winning one for either marker
*/
BOARD_SQUARE_STATE GameState::checkWin(bool printWinType)
{
	// Number of pieces of the same state type in a row
	int inARow = 0;
	// What state these pieces are
	BOARD_SQUARE_STATE rowType = BOARD_SQUARE_STATE::NONE;

	// check each row for a match
	// (i goes up y axis, j iterates left along x axis)
	for (int i = 0; i < 6; i++)
	{
		rowType = gameBoard.board[0][i];
		inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);

		for (int j = 1; j < 7; j++) {
			// If the next piece is the same type as the last one, and it's not empty
			if (rowType == gameBoard.board[j][i] && rowType != BOARD_SQUARE_STATE::NONE)
			{
				inARow++;
				if (inARow == 4) { if (printWinType) std::cout << "Horizontal in row " << i << "\n";  return rowType; }
			}
			else {
				rowType = gameBoard.board[j][i];
				inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);
			}
		}
	}

	// Check each column
	// (i goes along x axis, j goes up along y)
	for (int i = 0; i < 7; i++)
	{
		rowType = gameBoard.board[i][0];

		// Skip columns where the bottom is empty (as all spaces above will be empty too due to gravity)
		while (rowType == BOARD_SQUARE_STATE::NONE && i < 6) { 
			i++;
			rowType = gameBoard.board[i][0];
		}
		inARow = 1;

		for (int j = 1; j < 6; j++) {
			// If the next piece is the same type as the last one, and it's not empty
			if (rowType == gameBoard.board[i][j] && rowType != BOARD_SQUARE_STATE::NONE)
			{
				inARow++;
				if (inARow == 4) { if (printWinType) std::cout << "Vertical in column " << i << "\n";  return rowType; }
			}
			else {
				rowType = gameBoard.board[i][j];
				inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);
			}
		}
	}

	// Check up-right diagonals
	const int initX[6] = { 0, 0, 0, 1, 2, 3 };
	const int initY[6] = { 2, 1, 0, 0, 0, 0 };
	for (int i = 0; i < 6; i++) {
		int x = initX[i];
		int y = initY[i];
		rowType = gameBoard.board[x][y];
		inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);

		while (x < 6 && y < 5) {
			x++; y++;
			if (rowType == gameBoard.board[x][y] && rowType != BOARD_SQUARE_STATE::NONE)
			{
				inARow++;
				if (inARow == 4) { 
					if (printWinType) std::cout << "Diagonal going up-right from " << initX[i] << ", " << initY[i] << " ending at " << x << ", " << y << "\n";
					return rowType; 
				}
			}
			else {
				rowType = gameBoard.board[x][y];
				inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);
			}
		}
	}

	// Check down right diagonals
	for (int i = 0; i < 6; i++) {
		int x = initX[i];
		int y = 5 - initY[i];
		rowType = gameBoard.board[x][y];
		inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);

		while (x < 5 && y > 0) {
			x++; y--;
			if (rowType == gameBoard.board[x][y] && rowType != BOARD_SQUARE_STATE::NONE)
			{
				inARow++;	
				if (inARow == 4) {
					if (printWinType) std::cout << "Diagonal going down-right from " << initX[i] << ", " << 5-initY[i] << " ending at " << x << ", " << y << "\n";
					return rowType;
				}
			}
			else {
				rowType = gameBoard.board[x][y];
				inARow = (rowType == BOARD_SQUARE_STATE::NONE ? 0 : 1);
			}
		}
	}

	// If no-one wins return the default state
	return BOARD_SQUARE_STATE::NONE;
}