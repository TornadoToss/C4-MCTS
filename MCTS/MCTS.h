#pragma once
#include "GameState.h"
#include "Connect4Node.h"
#include "string"
#include <iostream>
#include <sstream>

const int MAX_RUNS = 10000;
bool validatePosition(int x, GameState gameState);
bool checkGameOver(BOARD_SQUARE_STATE winner, GameState state, bool print);

class Player {
public:
	Player();
	//Player(BOARD_SQUARE_STATE mark);
	virtual GameAction getAction(GameState currentState) = 0;
	std::string name;
	int wins = 0;
    BOARD_SQUARE_STATE marker;
};

class MCTSPlayer : public Player {
public:
	MCTSPlayer(BOARD_SQUARE_STATE mark, bool gamePrint);
	virtual GameAction getAction(GameState currentState) override;
private:
	bool gamePrint;
    bool debugPrint;
	Connect4Node* rootNode;
    float explorationParam = 1.85f;
    int maxRuns = 1000;
};

class RealPlayer : public Player {
public:
	RealPlayer(BOARD_SQUARE_STATE mark);
	virtual GameAction getAction(GameState currentState) override;
};

class RandomPlayer : public Player {
public:
    RandomPlayer(BOARD_SQUARE_STATE mark);
    virtual GameAction getAction(GameState currentState) override;
};

void gameLoop(Player* p1, Player* p2, bool printGame);