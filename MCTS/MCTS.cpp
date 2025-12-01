#include "MCTS.h"
//using namespace std;

bool validatePosition(int x, GameState gameState)
{
    if (x < 0 || x > 6)
    {
        std::cout << "Move invalid, select a column from 0-6!" << std::endl;
        return false;
    }

    if (gameState.gameBoard.board[x][5] != BOARD_SQUARE_STATE::NONE)
    {
        std::cout << "Move invalid, select an empty column!" << std::endl;
        return false;
    }

    return true;
}

bool checkGameOver(BOARD_SQUARE_STATE winner, GameState state, bool print)
{
    if (winner == BOARD_SQUARE_STATE::CIRCLE)
    {
        if (print) std::cout << "CIRCLE WINS!" << std::endl;
        return true;
    }
    else  if (winner == BOARD_SQUARE_STATE::CROSS)
    {
        if (print) std::cout << "CROSS WINS!" << std::endl;
        return true;
    }
    if (state.getPossibleMoves().size() == 0)
    {
        if (print) std::cout << "IT'S A DRAW" << std::endl;
        return true;
    }
    return false;
}

int getNumGames() {
    do {
        std::string input;
        std::cout << "How many games would you like to play? (hit enter for 250): ";
        std::getline(std::cin, input);

        try {
            int num;
            if (input.empty()) num = 250;
            else num = std::stoi(input);
            if (num > 0) return num;
            std::cout << "Not valid!" << std::endl;
        }
        catch (...) {
            std::cout << "Input a number!!!" << std::endl;
        }
    } while (true);
}

int getGameType() {
    do {
        std::string input;
        std::cout << "What type of game do you want? (hit enter for MCTS v MCTS)\n\
        0 - MCTS v Random\n\
        1 - MCTS v Player\n\
        2 - MCTS v MCTS\n\
        3 - Player v Player\n\
        4 - Player v Random\n\
        5 - Random v Random: ";
        std::getline(std::cin, input);

        try {
            int num;
            if (input.empty()) num = 2;
            else num = std::stoi(input);
            if (num >= 0 && num <= 5) return num;
            std::cout << "Not valid!" << std::endl;
        }
        catch(...) {
            std::cout << "Input a number!!!" << std::endl;
        }
    } while (true);
}

int main()
{    
    // initialise randomiser
    srand(time(NULL));

    // debug - for replaying a sequence of moves and seeing what the AI decides and why
    //std::vector<int> moves = { 1, 2, 1, 5, 4, 5, 1 };
    //GameState tempState;
    //MCTSPlayer tempMCTS(BOARD_SQUARE_STATE::CROSS);
    //BOARD_SQUARE_STATE starter = BOARD_SQUARE_STATE::CIRCLE;
    //for (int m : moves) {
    //    tempState.setAndApplyAction(GameAction(m, starter));
    //    starter = getOppositeMove(starter);
    //    tempState.printBoard();
    //}
    //tempState.getMoveList(starter, true);
    //tempMCTS.getAction(tempState);

    std::cout << "*** Connect 4 ***" << std::endl;

    // define the markers used by the AI and the player
    BOARD_SQUARE_STATE xMark = BOARD_SQUARE_STATE::CROSS;
    BOARD_SQUARE_STATE oMark = BOARD_SQUARE_STATE::CIRCLE;
    
    // creeate the player pointers
    Player* p1, * p2;

    // game setup
    int numGames = getNumGames();
    int gameType = getGameType();

    bool alternateStart = false; std::string input;
    std::cout << "Should the players each take turns starting? (any input = no, enter = yes): ";
    std::getline(std::cin, input);
    if (input.empty()) alternateStart = true;

    bool printGame = false; input.clear();
    if (gameType == 1 || gameType == 4 || gameType == 5) printGame = true;
    else {
        std::cout << "Display the game on screen as it happens? (MASSIVELY impacts runtime) (any input = yes, enter = no): ";
        std::getline(std::cin, input);
        if (!input.empty()) printGame = true;
    }

    // decide players
    // there's maybe a better way to do this, but idc
    switch (gameType) {
    case 0:
        p1 = new MCTSPlayer(xMark, printGame);
        p2 = new RandomPlayer(oMark);
        break;
    case 1:
        p1 = new MCTSPlayer(xMark, printGame);
        p2 = new RealPlayer(oMark);
        break;
    case 2:
        p1 = new MCTSPlayer(xMark, printGame);
        p2 = new MCTSPlayer(oMark, printGame);
        break;
    case 3:
        p1 = new RealPlayer(xMark);
        p2 = new RealPlayer(oMark);
        break;
    case 4:
        p1 = new RealPlayer(xMark);
        p2 = new RandomPlayer(oMark);
        break;
    case 5:
        p1 = new RandomPlayer(xMark);
        p2 = new RandomPlayer(oMark);
        break;
    default: // shouldn't need to hit this
        p1 = new MCTSPlayer(xMark, printGame);
        p2 = new RandomPlayer(oMark);
        break;
    }

    // run number of games
    for (int i = 0; i < numGames; i++) {
        gameLoop(p1, p2, printGame);
        if (alternateStart) std::swap(p1, p2);
        if (i % 20 == 0) std::cout << i << " games completed so far..." << std::endl;
    }

    // Swap players back to the original order
    if (alternateStart && numGames % 2 == 1) std::swap(p1, p2);

    // Output results
    std::cout << "Simulation complete!" << std::endl;
    std::cout << p1->name << " (" << getCharForState(p1->marker) << ") wins: " << p1->wins << std::endl;
    std::cout << p2->name << " (" << getCharForState(p2->marker) << ") wins: " << p2->wins << std::endl;

    // prevent auto-closing
    int whatever;
    std::cout << "Press any key to exit..." << std::endl;
    std::cin >> whatever;
}

void gameLoop(Player* p1, Player* p2, bool printGame)
{
    bool gameOver = false;
    GameState mainGameState;
    BOARD_SQUARE_STATE winner;
    std::vector<int> movesPlayed;
    do {
        GameAction p1Move = p1->getAction(mainGameState);
        mainGameState.setAndApplyAction(p1Move);
        movesPlayed.push_back(p1Move.col);
        if (printGame) mainGameState.printBoard();
        //if (printGame) mainGameState.getMoveList(p2->marker, true);

        winner = mainGameState.checkWin(printGame);
        gameOver = checkGameOver(winner, mainGameState, printGame);
        if (gameOver) break;

        GameAction p2Move = p2->getAction(mainGameState);
        mainGameState.setAndApplyAction(p2Move);
        movesPlayed.push_back(p2Move.col);
        if (printGame) mainGameState.printBoard();
        //if (printGame) mainGameState.getMoveList(p1->marker, true);

        winner = mainGameState.checkWin(printGame);
        gameOver = checkGameOver(winner, mainGameState, printGame);
        if (gameOver) break;
    } while (!gameOver);

    // add to the winner's total
    if (winner == p1->marker) p1->wins++;
    else if (winner == p2->marker) p2->wins++;

    // debug
    //if (winner == BOARD_SQUARE_STATE::CIRCLE) {
    //    mainGameState.printBoard();
    //    std::cout << "\nMoves played: ";
    //    for (int i : movesPlayed) {
    //        std::cout << i << ", ";
    //    }
    //    std::cout << "\nStarting with " << p1->name << std::endl;
    //}
}

Player::Player()
{
}

MCTSPlayer::MCTSPlayer(BOARD_SQUARE_STATE mark, bool printGame)
{
    marker = mark;
    name = "MCTS Bot";
    gamePrint = printGame;

    do {
        try {
            float ep = 1.85f; std::string input;
            std::cout << "What should the exploration param be for the MCTS bot? (enter for 1.85): ";
            std::getline(std::cin, input);
            if (!input.empty()) ep = std::stof(input);
            if (ep > 0) { explorationParam = ep; break; }
            std::cout << "Input something above 0!" << std::endl;
        }
        catch (...) {
            std::cout << "Input a float!!" << std::endl;
        }
    } while (true);

    do {
        try {
            int runs = 1000; std::string input;
            std::cout << "How many runs should the MCTS bot do? (enter for 1000): ";
            std::getline(std::cin, input);
            if (!input.empty()) runs = std::stoi(input);
            if (runs > 0) { maxRuns = runs; break; }
            std::cout << "Input something above 0!" << std::endl;
        }
        catch (...) {
            std::cout << "Input an integer!!!!! Graaahhhhh!!!!" << std::endl;
        }
    } while (true);

    int thinkMode = 0;
    do {
        try {
            std::string input;
            std::cout << "Should the AI have improved selection in the Expand and Simulate steps? (enter for 'yes to both')\n\
            0 - Yes to both\n\
            1 - In simulate only\n\
            2 - In expansion only\n\
            3 - Neither: ";
            std::getline(std::cin, input);
            if (!input.empty()) thinkMode = std::stoi(input);
            if (thinkMode >= 0 && thinkMode <= 3) { break; }
            std::cout << "Input something between 0-3!" << std::endl;
        }
        catch (...) {
            std::cout << "PLEASE... just input an INTEGER..." << std::endl;
        }
    } while (true);

    bool simThink = false; bool expThink = false;
    switch (thinkMode) {
    case 0:
        simThink = true; expThink = true;
        break;
    case 1:
        simThink = true;
        break;
    case 2:
        expThink = true;
        break;
    case 3:
    default:
        break;
    }

    debugPrint = false; std::string input;
    std::cout << "Print decision and tree data for the AI after each move? (only suggested for MCTS v Player, for debug) (any input = yes, enter = no): ";
    std::getline(std::cin, input);
    if (!input.empty()) debugPrint = true;

    rootNode = new Connect4Node(0);
    rootNode->setExpansionThink(expThink);
    rootNode->setSimulateThink(simThink);
}

RealPlayer::RealPlayer(BOARD_SQUARE_STATE mark)
{
    marker = mark;
    name = "Human";
}

RandomPlayer::RandomPlayer(BOARD_SQUARE_STATE mark)
{
    marker = mark;
    name = "Random Bot";
}

GameAction RandomPlayer::getAction(GameState currentState)
{
    std::vector<int> possibleMoves = currentState.getPossibleMoves();

    // i certainly hope this is never the case
    if (possibleMoves.size() == 0)
    {
        return GameAction();
    }

    int randomMove = rand() % possibleMoves.size();
    GameAction randomAction(possibleMoves[randomMove], marker);
    return randomAction;
}

GameAction MCTSPlayer::getAction(GameState currentState)
{
    if (debugPrint) std::cout << "AI is thinking...." << std::endl;
    rootNode->setActivePlayer(getOppositeMove(marker)); // the AI will move first from empty state
    rootNode->setOwner(marker);
    rootNode->setGameState(currentState);

    // define a cmount
    int runCount = 0;
    int failAmount = 0;

    // Apply the MCTS algorithm to determine the AI's move
    // - will run for maximum of MAX_RUNS iterations
    do {

        // Select - choose a node that will be expanded
        Connect4Node* selectedNode = rootNode->Select(explorationParam);

        // Expand - expand the tree from this node
        Connect4Node* expandedNode = selectedNode->Expand();

        // expandedNode will be NULL if it's a leaf node and simulation is not possible
        if (!expandedNode == NULL)
        {
            // Simulate & Backpropagate - Simulate to an end point, startin with aiMarker turn. 
            //  - then back propagate the result to the root node
            expandedNode->Simulate();

            // Reset the number of consecutive fails
            failAmount = 0;
        }
        else {
            // Increase the amount of times we failed to expand
            failAmount++;

            // If this is several times in a row, we're done deciding an action
            // This happens when the first branch immediately wins for the AI
            // Since it cannot expand due to being an end state, it will never have a chance to create a winrate < 1
            // Because the expansion function creates branches in order, where creating a win state is prioritised,
            // we know the first branch must be a win, and because FindHighestRankingChild goes through branches in order,
            // we know it will be picked for the best action - hence, this usually is not a problem
            if (failAmount > 3) break;
        }

        runCount++;

    } while (runCount < maxRuns);

    // perform the action - find child node with highest ranking
    Connect4Node* highestChild = rootNode->FindHighestRankingChild(debugPrint);
    GameAction bestAction = highestChild->getGameState().gameAction;
    bestAction.playerMove = marker;
    if (gamePrint) std::cout << "The AI selected move is " << bestAction.col << std::endl;

    if (debugPrint) {
        rootNode->printTreeInfo(0);
        std::cout << std::endl;
    }
    rootNode->resetNode();
    return bestAction;
}

GameAction RealPlayer::getAction(GameState currentState)
{
    bool validMove = true;
    int col = -1;

    do {

        col = -1;
        std::cout << "P1 - Enter the column to put a piece in: ";
        std::cin >> col;

        // validate the numerical input 
        validMove = validatePosition(col, currentState);

    } while (!validMove);

    //apply the player's move to the board
    GameAction playerAction;
    playerAction.col = col;
    playerAction.playerMove = marker;
    return playerAction;
}
