#include "Connect4Node.h"
#include <iostream>

// general functions

BOARD_SQUARE_STATE getOppositeMove(BOARD_SQUARE_STATE state)
{
	// Flip to the other player
	if (state == BOARD_SQUARE_STATE::CIRCLE)
	{
		return BOARD_SQUARE_STATE::CROSS;
	}
	else if (state == BOARD_SQUARE_STATE::CROSS)
	{
		return BOARD_SQUARE_STATE::CIRCLE;
	}
	else
		return BOARD_SQUARE_STATE::NONE;
}

char printNodeState(BOARD_SQUARE_STATE printState)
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



// class functions

Connect4Node::Connect4Node(int treeDepth) 
{
	isEndState = false;
	parent = nullptr;
	ranking = 0;
	activePlayer = BOARD_SQUARE_STATE::NONE;
	depth = treeDepth;
}

Connect4Node::~Connect4Node()
{
	// parent will be deleted by its parent so we don't need to clean it up here
	parent = nullptr;

	for (auto branch : branches)
	{
		delete branch;
	}
	branches.clear();
	availableMoves.clear();

}

/**
*  setGameState will set the game state for the node, as well as calling generatePossibleMoves to update status 
*/ 

void Connect4Node::setGameState(GameState newWorldState)
{
	worldState = newWorldState;
	generatePossibleMoves();
}


/**
*  generatePossibleMoves will calculate the possible mvoes from this node and set the isEndState variable appropriately
*  should only be called once when node's game state is defined
*/
void Connect4Node::generatePossibleMoves()
{
	//// Get list of possible moves
	//std::vector<int> possibleMoves = worldState.getPossibleMoves();

	//// if there are none, or the board has a winner, this is an end state
	//if (possibleMoves.size() == 0)
	//	isEndState = true;
	//if (worldState.checkWin() != BOARD_SQUARE_STATE::NONE)
	//	isEndState = true;

	//// get winning, blocking and bad moves
	//GameMoveList moveList = worldState.getMoveList(getOppositeMove(activePlayer));

	//// sort the list by quality
	//// store the index of the last move of a given quality in the array
	//// this way you dont need to keep track of qualities you know where to search in the array
	//// ignore that, only keep the index of the last move of the highest quality in the array, since you would always go for these

	//// if any possible move shows up in those lists, assign it a new move quality
	//for (int i : possibleMoves) {
	//	MOVE_QUALITY qual = NEUTRAL;
	//	if (moveList.winningMoves.count(i) > 0) qual = WIN;
	//	else if (moveList.blockingMoves.count(i) > 0) qual = BLOCK;
	//	else if (moveList.badMoves.count(i) > 0) qual = BAD;
	//	availableMoves.push_back(std::make_pair(i, qual));
	//}
	//std::sort(availableMoves.begin(), availableMoves.end(), [](auto& left, auto& right) { return left.second > right.second; });

	// Set available moves vector
	availableMoves = worldState.getMovesByQuality(getOppositeMove(activePlayer));

	// if there are none, or the board has a winner, this is an end state
	if (availableMoves.size() == 0)
		isEndState = true;
	if (worldState.checkWin() != BOARD_SQUARE_STATE::NONE)
		isEndState = true;
}


/*
* Select - will perform the Select step of the MCTS algorithm
*  will select down a path according to the selection policy until leaf is found 
*/
Connect4Node* Connect4Node::Select(float c)
{
	// if there are no child nodes, we expand this node
	if (branches.size() == 0  || availableMoves.size() > 0)
		return this;

	// Pick the child with the highest UCT value (to balance exploration and exploitation)
	return FindGreatestUCTValue(false, c)->Select(c);
	// 20% chance to pick a random child
	//int r = rand() % 10;
	//if (r < 2) {
	//	int randomBranch = rand() % branches.size();
	//	return branches[randomBranch]->Select();
	//}
	// Otherwise pick the highest ranking child
}

/*
* Expand  - will perform the Expansion step of the MCTS algorithm
* will add a new node by randomly selecting from all possible moves
*/
Connect4Node* Connect4Node::Expand()
{
	
	if (isEndState || availableMoves.size()==0)
		return NULL; // if this is game end state, we cannot expand

	int endOfPossibleMoves = availableMoves.size();

	if (simulateThink) {
		// Find the index in the vector at which the quality decreases, so that when we pick a move,
		// it's of the highest available quality
		for (int i = 1; i < availableMoves.size(); i++) {
			if (availableMoves[i - 1].second > availableMoves[i].second) {
				endOfPossibleMoves = i;
				break;
			}
		}
	}

	// Pick a random move from the highest quality available
	int randomMove = rand() % endOfPossibleMoves;
	auto move = availableMoves[randomMove];
	std::erase(availableMoves, move);

	// create a new child node 
	Connect4Node* childNode = new Connect4Node(depth+1);
	childNode->setParent(this);
	childNode->setOwner(treeOwner);
	
	// set the thinking toggles
	childNode->setSimulateThink(simulateThink);
	childNode->setExpansionThink(expansionThink);

	// flip the marker to other player
	BOARD_SQUARE_STATE nextTurn = getOppositeMove(activePlayer);
	childNode->setActivePlayer(nextTurn);

	// create the new world state
	GameState newWorldState;
	newWorldState.gameBoard = this->worldState.gameBoard;
	GameAction newAction(move.first, nextTurn);

	// apply the move to the board and set the child's state
	newWorldState.setAndApplyAction(newAction);
	childNode->setGameState(newWorldState);
	
	// add the newly created node as a child of current node		
	branches.push_back(childNode);

	// reutrn node, for simulation
	return childNode;
}
#/*
* Simulate  - will perform the Simulate step of the MCTS algorithm
* will play random moves until a end state is found, which will trigger BackPropagation
*/
void Connect4Node::Simulate()
{
	// craete a copy of the node's game state as the starting point for the simulation
	GameState copyOfGameState = getGameState();

	// player who starts in the simulate is the opposite of the one who moved to create the current state
	BOARD_SQUARE_STATE playerTurn = getOppositeMove(copyOfGameState.gameAction.playerMove);
	bool endState = false;

	// check to see if this newly expanded node is a win state 
	BOARD_SQUARE_STATE winner = copyOfGameState.checkWin();
	
	// track how many moves we need to simulate before we reach an end state
	int numMovesPlayed = 0;

	if (winner != BOARD_SQUARE_STATE::NONE)
	{
		// we have a winner from the expanded state
		CalcResult(winner, numMovesPlayed);
		return;
	}

	// repeat until we reach an end state
	do {
		std::vector<int> possibleMoves = copyOfGameState.getPossibleMoves();

		// no possible moves, game must be a draw
		if (copyOfGameState.getPossibleMoves().size() == 0)
		{
			endState = true;
			CalcResult(BOARD_SQUARE_STATE::NONE, numMovesPlayed);
			return;
		}
		else
		{			
			int endOfPossibleMoves = copyOfGameState.getPossibleMoves().size();
			if (simulateThink) {
				// get possible moves from the current simulation state
				std::vector<std::pair<int, MOVE_QUALITY>> movesByQuality = copyOfGameState.getMovesByQuality(playerTurn);

				auto best = movesByQuality[0];
				// Find the index in the vector at which the quality decreases
				for (int i = 1; i < movesByQuality.size(); i++) {
					if (movesByQuality[i - 1].second > movesByQuality[i].second) {
						endOfPossibleMoves = i;
						break;
					}
				}

				// pick a random move of the highest available quality and apply it to the simulation state
				// this is effectively assuming both players will play the best moves available at any given time
				int randomMove = rand() % endOfPossibleMoves;
				GameAction newAction(movesByQuality[randomMove].first, playerTurn);
				copyOfGameState.setAndApplyAction(newAction);
			}

			else {
				// pick a random move from any possible move
				int randomMove = rand() % endOfPossibleMoves;
				GameAction newAction(possibleMoves[randomMove], playerTurn);
				copyOfGameState.setAndApplyAction(newAction);
			}

			//debug
			//copyOfGameState.printBoard();
			//std::cout << "supposed moves for " << getCharForState(playerTurn) << ":\n";
			//for (auto m : movesByQuality) {
			//	std::cout << m.first << " - " << m.second << "\n";
			//}
			//std::cout << std::endl;
		}

		// check if the last move was a winning one
		BOARD_SQUARE_STATE winner = copyOfGameState.checkWin();

		if (winner != BOARD_SQUARE_STATE::NONE)
		{
			// end state, game has been won
			CalcResult(winner, numMovesPlayed);
			endState = true;
			return;
		}
		// increment moves played counter
		numMovesPlayed++;

		// flip marker for next move
		playerTurn = getOppositeMove(playerTurn);

	} while (!endState);
}

/*
* CalcResult will handle when the board is in a final state, either win or draw

*/

void Connect4Node::CalcResult(BOARD_SQUARE_STATE winner, int numMoves)
{
	if (winner == treeOwner)
	{
		// award at least 1, but increase the award based on how many moves we had to simulate to win
		// so that moves that win faster from the current (real) board state are more likely to be chosen
		// depth cannot be 0 (reserved for rootnode) so max score is 4-(0+1) = 3
		int scoreAward = std::max(1, 4 - (depth + numMoves));
		Backpropagate(scoreAward);
	}
	else if (winner == getOppositeMove(treeOwner))
	{
		// remove nothing by default, but strongly punish if depth is 1 (first child) and numMoves is 0 (instant loss)
		// so that moves that lose immediately from the current (real) board state are much less likely to be chosen
		// (immediately losing is never a good idea)
		int scoreAward = 0;
		if (depth <= 1 && numMoves == 0) scoreAward = -5;
		Backpropagate(scoreAward);
	}
	else 
	{
		Backpropagate(0);
	}
}

void Connect4Node::printTreeInfo(int indent)
{
	if (branches.size() == 0) return;
	for (auto b : branches) {
		if (parent == NULL) std::cout << "\n";
		for (int i = 0; i < indent; i++) { std::cout << "   "; }
		std::cout << getCharForState(b->getGameState().gameAction.playerMove) << " move at column " << b->getGameState().gameAction.col << ": " << b->getRanking() << "/" << b->getNumVisits() << "\n";
		b->printTreeInfo(indent + 1);
	}
}

#/*
* Backpropagate  - will perform the Backpropagate step of the MCTS algorithm
* the result will be returned back up the tree branches to the root node
*/

void Connect4Node::Backpropagate(int result)
{
	//if (result > 0) ranking += result;
	ranking += result;
	numVisits++;

	// if we're not at the root, update the parent with the result
	if (this->parent != NULL)
		this->parent->Backpropagate(result);
}

/*
* FindHighestRankingChild will determine which of this node's children has the highest metric
*/

Connect4Node* Connect4Node::FindHighestRankingChild(bool report)
{
	if (branches.size() == 0)
		return NULL;

	float maxWinRate = 0;
	int maxIndex = 0;

	for (int i = 0; i < branches.size(); i++)
	{
		float winRate = (float)branches[i]->getRanking() / (float)branches[i]->numVisits;
		if (report) std::cout << "COL: " << branches[i]->worldState.gameAction.col << " - WR: " << winRate << " - Visits: " << branches[i]->numVisits << std::endl;
		if (winRate> maxWinRate)
		{
			maxIndex = i;
			maxWinRate = winRate;
		}
	}

	return branches[maxIndex];
}

Connect4Node* Connect4Node::FindGreatestUCTValue(bool report, float c)
{
	if (branches.size() == 0) return NULL;

	float maxUCT = 0;
	int maxIndex = 0;

	for (int i = 0; i < branches.size(); i++)
	{
		float winRate = (float)branches[i]->getRanking() / (float)branches[i]->numVisits;
		float UCT = winRate + (c * (sqrt(log(numVisits) / (float)branches[i]->numVisits)));

		if (report) std::cout << "UCT val: " << UCT << " At column: " << branches[i]->worldState.gameAction.col << std::endl;
		if (UCT > maxUCT)
		{
			maxIndex = i;
			maxUCT = UCT;
		}
	}
	return branches[maxIndex];
}

/*
* resetNode will CLEAR POINTERS TO PREVENT MEMORY LEAKS!!! then return the node to its default values
*/
void Connect4Node::resetNode()
{
	if (branches.size() == 0) return;
	for (auto b : branches) {
		b->resetNode();
	}
	for (auto b : branches) {
		delete b;
	}
	branches.clear();
	ranking = 0;
	numVisits = 0;
	availableMoves.clear();
}