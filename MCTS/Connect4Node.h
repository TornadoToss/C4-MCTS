#pragma once

#include <vector>
#include <stack>
#include "GameBoard.h"
#include "GameState.h"

class Connect4Node
{
public:
	Connect4Node(int treeDepth);
	~Connect4Node();

	//gets and sets
	void setGameState(GameState newState);
	GameState getGameState() { return worldState; }

	bool getIsEndState() { return isEndState; }
	std::vector<Connect4Node*> getBranches() { return branches; }
	int getRanking() { return ranking; }	
	int getNumVisits() { return numVisits; }

	void setActivePlayer(BOARD_SQUARE_STATE active) { activePlayer = active; }
	BOARD_SQUARE_STATE getActivePlayer() { return activePlayer; }

	void setParent(Connect4Node* newParent) { parent = newParent; }
	void setOwner(BOARD_SQUARE_STATE owner) { treeOwner = owner; };
	//void setDepth(int d) { depth = d; }

	// MCTS toggles
	void setSimulateThink(bool think) { simulateThink = think; }
	void setExpansionThink(bool think) { expansionThink = think; }

	// MCTS steps
	Connect4Node* Select(float c);
	Connect4Node* Expand();
	void Simulate();
	void Backpropagate(int reward);

	// tree functions
	Connect4Node* FindHighestRankingChild(bool report);
	Connect4Node* FindGreatestUCTValue(bool report, float c);
	void resetNode();
	void CalcResult(BOARD_SQUARE_STATE winner, int numMoves);

	void printTreeInfo(int indent);
	
private:
	int ranking; // ranking is updated via back propagation
	int numVisits = 0; // number of times this node is visited in backpropagation
	std::vector<Connect4Node*> branches; // child nodes
	Connect4Node* parent; // parent node
	GameState worldState; // game state at this node
	bool isEndState; // if eitehr game is won or no moves possible
	std::vector<std::pair<int, MOVE_QUALITY>> availableMoves; // unexplored branches
	BOARD_SQUARE_STATE activePlayer; // the player who moved to create this state - child nodes should use opposite marker
	int depth; // the depth of this node in the tree (root is 0, first children are 1 etc)

	void generatePossibleMoves();
	bool simulateThink = false;
	bool expansionThink = false;
	BOARD_SQUARE_STATE treeOwner; // the marker that owns the tree
};

BOARD_SQUARE_STATE getOppositeMove(BOARD_SQUARE_STATE state);
