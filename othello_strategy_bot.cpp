#include <bits/stdc++.h>
using namespace std;

static const int BOARD_SIZE = 8;

// Cell values
enum CellValue { EMPTY = 0, BLACK = 1, WHITE = -1 };

struct MoveCoord {
    int row;
    int col;
    MoveCoord(int r = -1, int c = -1): row(r), col(c) {}
};

// Board structure with helper methods
struct OthelloBoard {
    int boardCells[BOARD_SIZE][BOARD_SIZE]; // -1 white, 0 empty, 1 black
    int blackDiscCount;
    int whiteDiscCount;

    OthelloBoard() { initializeBoard(); }

    void initializeBoard() {
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c)
                boardCells[r][c] = EMPTY;
        // Standard initial four discs
        boardCells[3][3] = WHITE;
        boardCells[3][4] = BLACK;
        boardCells[4][3] = BLACK;
        boardCells[4][4] = WHITE;
        recalculateDiscCounts();
    }

    void recalculateDiscCounts() {
        blackDiscCount = whiteDiscCount = 0;
        for (int r = 0; r < BOARD_SIZE; ++r)
            for (int c = 0; c < BOARD_SIZE; ++c) {
                if (boardCells[r][c] == BLACK) ++blackDiscCount;
                else if (boardCells[r][c] == WHITE) ++whiteDiscCount;
            }
    }

    bool isInsideBoard(int r, int c) const { return r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE; }
};

// Eight directions (row, col)
static const int DIRECTION_ROW[8] = {-1,-1,-1,0,0,1,1,1};
static const int DIRECTION_COL[8] = {-1,0,1,-1,1,-1,0,1};

// Positional weights (higher = better for occupying that square). Encourages corners, penalizes risky squares.
static const int POSITIONAL_WEIGHTS[BOARD_SIZE][BOARD_SIZE] = {
    {120, -20,  20,  5,  5, 20, -20, 120},
    {-20, -40,  -5, -5, -5, -5, -40, -20},
    {20,  -5,   15,  3,  3, 15,  -5,  20},
    {5,   -5,    3,  3,  3,  3,  -5,   5},
    {5,   -5,    3,  3,  3,  3,  -5,   5},
    {20,  -5,   15,  3,  3, 15,  -5,  20},
    {-20, -40,  -5, -5, -5, -5, -40, -20},
    {120, -20,  20,  5,  5, 20, -20, 120}
};

// Type alias used for returning flips or changed cells: pair<row, col>
using CellCoord = pair<int,int>;

// A legal move is described by the destination coordinate and the list of opponent discs that would flip.
vector<pair<MoveCoord, vector<CellCoord>>> generateLegalMovesWithFlips(const OthelloBoard &board, int playerToMove) {
    vector<pair<MoveCoord, vector<CellCoord>>> legalMoves;
    int opponent = -playerToMove;

    for (int r = 0; r < BOARD_SIZE; ++r) {
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board.boardCells[r][c] != EMPTY) continue; // must be an empty square
            vector<CellCoord> allFlippableCells;

            // check each direction for flippable sequences
            for (int d = 0; d < 8; ++d) {
                int rr = r + DIRECTION_ROW[d];
                int cc = c + DIRECTION_COL[d];
                vector<CellCoord> candidateFlips;

                // advance while encountering opponent discs
                while (board.isInsideBoard(rr, cc) && board.boardCells[rr][cc] == opponent) {
                    candidateFlips.emplace_back(rr, cc);
                    rr += DIRECTION_ROW[d];
                    cc += DIRECTION_COL[d];
                }

                // if we stopped on a friendly disc and we collected >=1 opponent disc, this direction is valid
                if (!candidateFlips.empty() && board.isInsideBoard(rr, cc) && board.boardCells[rr][cc] == playerToMove) {
                    allFlippableCells.insert(allFlippableCells.end(), candidateFlips.begin(), candidateFlips.end());
                }
            }

            if (!allFlippableCells.empty()) {
                legalMoves.emplace_back(MoveCoord(r, c), allFlippableCells);
            }
        }
    }

    return legalMoves;
}

// Apply a move and return the changed cell coordinates and their original values so the caller can undo.
pair<vector<CellCoord>, vector<int>> applyMoveAndReturnOldValues(OthelloBoard &board, const MoveCoord &move, const vector<CellCoord> &flippableCells, int playerToMove) {
    vector<CellCoord> changedCoords;
    vector<int> oldValues;

    if (move.row < 0) return {changedCoords, oldValues};

    // place the new disc
    changedCoords.emplace_back(move.row, move.col);
    oldValues.push_back(board.boardCells[move.row][move.col]);
    board.boardCells[move.row][move.col] = playerToMove;

    // flip the captured discs
    for (const auto &p : flippableCells) {
        changedCoords.emplace_back(p.first, p.second);
        oldValues.push_back(board.boardCells[p.first][p.second]);
        board.boardCells[p.first][p.second] = playerToMove;
    }

    board.recalculateDiscCounts();
    return {changedCoords, oldValues};
}

// Undo changes using the saved coordinates and old values
void restoreBoardFromOldValues(OthelloBoard &board, const vector<CellCoord> &changedCoords, const vector<int> &oldValues) {
    for (size_t i = 0; i < changedCoords.size(); ++i) {
        int r = changedCoords[i].first;
        int c = changedCoords[i].second;
        board.boardCells[r][c] = oldValues[i];
    }
    board.recalculateDiscCounts();
}

// Heuristic evaluation of board from the perspective of 'evaluationPlayer' (BLACK=1 or WHITE=-1).
// Larger positive = better for evaluationPlayer.
int evaluateBoardForPlayer(const OthelloBoard &board, int evaluationPlayer) {
    int evaluationOpponent = -evaluationPlayer;

    // 1) Material (disc difference)
    int materialDifference = (evaluationPlayer == BLACK) ? (board.blackDiscCount - board.whiteDiscCount) : (board.whiteDiscCount - board.blackDiscCount);

    // 2) Mobility (difference in available moves)
    int playerMoveCount = (int)generateLegalMovesWithFlips(board, evaluationPlayer).size();
    int opponentMoveCount = (int)generateLegalMovesWithFlips(board, evaluationOpponent).size();
    int mobilityScore = 0;
    if (playerMoveCount + opponentMoveCount != 0) {
        mobilityScore = 100 * (playerMoveCount - opponentMoveCount) / (playerMoveCount + opponentMoveCount);
    }

    // 3) Corner ownership (corners are very valuable)
    int cornerBonus = 0;
    const array<CellCoord,4> corners = { CellCoord{0,0}, CellCoord{0,7}, CellCoord{7,0}, CellCoord{7,7} };
    for (auto &corner : corners) {
        int val = board.boardCells[corner.first][corner.second];
        if (val == evaluationPlayer) cornerBonus += 25;
        else if (val == evaluationOpponent) cornerBonus -= 25;
    }

    // 4) Positional weights from the POSITIONAL_WEIGHTS table
    int positionalScore = 0;
    for (int r = 0; r < BOARD_SIZE; ++r)
        for (int c = 0; c < BOARD_SIZE; ++c) {
            if (board.boardCells[r][c] == evaluationPlayer) positionalScore += POSITIONAL_WEIGHTS[r][c];
            else if (board.boardCells[r][c] == evaluationOpponent) positionalScore -= POSITIONAL_WEIGHTS[r][c];
        }

    // Combine components with tuned multipliers (these are heuristic and can be adjusted)
    int score = 100 * materialDifference + 100 * mobilityScore + 800 * cornerBonus + positionalScore;
    return score;
}

// Candidate move used for move ordering in search
struct CandidateMove {
    MoveCoord destination;
    vector<CellCoord> discsToFlip;
    int orderingScore; // quick estimate for sorting children
    CandidateMove(const MoveCoord &m, const vector<CellCoord> &f, int s) : destination(m), discsToFlip(f), orderingScore(s) {}
};

// Minimax with alpha-beta pruning.
// - board: current board state
// - searchDepth: remaining depth to search
// - alpha, beta: alpha-beta bounds
// - currentPlayerToMove: which side is to move at this node
// - isMaximizingNode: is this node maximizing or minimizing?
// - rootPlayerPerspective: the player for which the top-level call requested the best move (constant across recursion)
// - bestMoveOut: output parameter that receives the best move found at this node
int minimaxAlphaBeta(OthelloBoard &board, int searchDepth, int alpha, int beta, int currentPlayerToMove, bool isMaximizingNode, int rootPlayerPerspective, MoveCoord &bestMoveOut) {
    // Generate legal moves for the current player
    auto legalMoves = generateLegalMovesWithFlips(board, currentPlayerToMove);

    // Terminal or leaf condition: if depth is 0, evaluate from root player's perspective
    if (searchDepth == 0) {
        return evaluateBoardForPlayer(board, rootPlayerPerspective);
    }

    // If current player has no legal moves, either pass the turn or game over if opponent also has none
    if (legalMoves.empty()) {
        auto opponentMoves = generateLegalMovesWithFlips(board, -currentPlayerToMove);
        if (opponentMoves.empty()) {
            // Game over: final material difference determines winner. Return a large magnitude score.
            int finalMaterial = (board.blackDiscCount - board.whiteDiscCount) * 10000;
            return (rootPlayerPerspective == BLACK) ? finalMaterial : -finalMaterial;
        }
        // Pass: simulate skipping this player's turn and search on opponent
        MoveCoord dummyMove;
        return minimaxAlphaBeta(board, searchDepth - 1, alpha, beta, -currentPlayerToMove, !isMaximizingNode, rootPlayerPerspective, dummyMove);
    }

    // Build candidate list with a quick ordering heuristic (positional weight + number of flips)
    vector<CandidateMove> candidates;
    candidates.reserve(legalMoves.size());
    for (auto &pairMove : legalMoves) {
        int quickScore = POSITIONAL_WEIGHTS[pairMove.first.row][pairMove.first.col] + (int)pairMove.second.size() * 10;
        candidates.emplace_back(pairMove.first, pairMove.second, quickScore);
    }

    // Sort: descending for maximizing nodes, ascending for minimizing nodes
    sort(candidates.begin(), candidates.end(), [&](const CandidateMove &a, const CandidateMove &b){
        return isMaximizingNode ? (a.orderingScore > b.orderingScore) : (a.orderingScore < b.orderingScore);
    });

    if (isMaximizingNode) {
        int value = INT_MIN;
        MoveCoord localBest;
        for (auto &cand : candidates) {
            // Apply candidate move and capture old values for undo
            auto [changedCoords, oldValues] = applyMoveAndReturnOldValues(board, cand.destination, cand.discsToFlip, currentPlayerToMove);

            MoveCoord childBest;
            int childValue = minimaxAlphaBeta(board, searchDepth - 1, alpha, beta, -currentPlayerToMove, false, rootPlayerPerspective, childBest);

            // Undo move
            restoreBoardFromOldValues(board, changedCoords, oldValues);

            if (childValue > value) {
                value = childValue;
                localBest = cand.destination;
            }
            alpha = max(alpha, value);
            if (alpha >= beta) {
                break; // beta cutoff
            }
        }
        bestMoveOut = localBest;
        return value;
    } else {
        int value = INT_MAX;
        MoveCoord localBest;
        for (auto &cand : candidates) {
            auto [changedCoords, oldValues] = applyMoveAndReturnOldValues(board, cand.destination, cand.discsToFlip, currentPlayerToMove);

            MoveCoord childBest;
            int childValue = minimaxAlphaBeta(board, searchDepth - 1, alpha, beta, -currentPlayerToMove, true, rootPlayerPerspective, childBest);

            restoreBoardFromOldValues(board, changedCoords, oldValues);

            if (childValue < value) {
                value = childValue;
                localBest = cand.destination;
            }
            beta = min(beta, value);
            if (alpha >= beta) {
                break; // alpha cutoff
            }
        }
        bestMoveOut = localBest;
        return value;
    }
}

// Utility: print the board to console
void printBoardToConsole(const OthelloBoard &board) {
    cout << "   ";
    for (int c = 0; c < BOARD_SIZE; ++c) cout << c << ' ';
    cout << '\n';
    for (int r = 0; r < BOARD_SIZE; ++r) {
        cout << r << "  ";
        for (int c = 0; c < BOARD_SIZE; ++c) {
            char ch = '.';
            if (board.boardCells[r][c] == BLACK) ch = 'B';
            else if (board.boardCells[r][c] == WHITE) ch = 'W';
            cout << ch << ' ';
        }
        cout << '\n';
    }
    cout << "Black discs: " << board.blackDiscCount << "   White discs: " << board.whiteDiscCount << "\n";
}

// Get only the move coordinates (no flips) for display
vector<MoveCoord> extractMoveCoords(const vector<pair<MoveCoord, vector<CellCoord>>> &movesWithFlips) {
    vector<MoveCoord> out;
    out.reserve(movesWithFlips.size());
    for (auto &p : movesWithFlips) out.push_back(p.first);
    return out;
}

int oppositeSide(int player) { return -player; }

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    OthelloBoard board;

    cout << "Othello (Reversi) — Readable Minimax AI\n";
    cout << "Choose mode:\n1) Human (Black) vs AI (White)\n2) AI (Black) vs Human (White)\n3) AI vs AI\nEnter choice (1/2/3): ";
    int modeChoice;
    if (!(cin >> modeChoice)) return 0;

    int humanPlayer = 0; // 0 => no human, 1 => black, -1 => white
    if (modeChoice == 1) humanPlayer = BLACK;
    if (modeChoice == 2) humanPlayer = WHITE;
    if (modeChoice == 3) humanPlayer = 0;

    int currentPlayerToMove = BLACK; // black starts
    int searchDepth = 5; // default
    cout << "Enter AI search depth (recommended 4-6; higher = stronger but slower): ";
    cin >> searchDepth;
    if (searchDepth < 1) searchDepth = 4;

    while (true) {
        printBoardToConsole(board);
        auto legalMovesWithFlips = generateLegalMovesWithFlips(board, currentPlayerToMove);
        auto legalMoveList = extractMoveCoords(legalMovesWithFlips);

        if (legalMoveList.empty()) {
            // if both players have no moves -> game over
            auto opponentMoves = generateLegalMovesWithFlips(board, oppositeSide(currentPlayerToMove));
            if (opponentMoves.empty()) {
                cout << "No moves for both players. Game over.\n";
                if (board.blackDiscCount > board.whiteDiscCount) cout << "Black wins!\n";
                else if (board.whiteDiscCount > board.blackDiscCount) cout << "White wins!\n";
                else cout << "Draw!\n";
                break;
            } else {
                cout << ((currentPlayerToMove == BLACK) ? "Black" : "White") << " has no legal moves. Passing turn.\n";
                currentPlayerToMove = oppositeSide(currentPlayerToMove);
                continue;
            }
        }

        bool isHumanTurn = (humanPlayer != 0 && currentPlayerToMove == humanPlayer);

        if (isHumanTurn) {
            cout << "Your turn (" << (currentPlayerToMove == BLACK ? "Black" : "White") << "). Legal moves: ";
            for (auto &m: legalMoveList) cout << "(" << m.row << "," << m.col << ") ";
            cout << "\nEnter move as: row col\n";

            int r, c;
            while (true) {
                if (!(cin >> r >> c)) {
                    cout << "Invalid input. Try again: ";
                    cin.clear();
                    string skip; getline(cin, skip);
                    continue;
                }
                bool found = false;
                vector<CellCoord> flipsToApply;
                for (auto &p : legalMovesWithFlips) {
                    if (p.first.row == r && p.first.col == c) { flipsToApply = p.second; found = true; break; }
                }
                if (!found) {
                    cout << "Move not legal. Enter a legal move: ";
                    continue;
                }
                // Apply move
                applyMoveAndReturnOldValues(board, MoveCoord(r,c), flipsToApply, currentPlayerToMove);
                break;
            }
        } else {
            // AI's turn
            cout << "AI (" << (currentPlayerToMove == BLACK ? "Black" : "White") << ") is thinking...\n";
            MoveCoord bestFoundMove;
            int bestScore = minimaxAlphaBeta(board, searchDepth, INT_MIN/2, INT_MAX/2, currentPlayerToMove, true, currentPlayerToMove, bestFoundMove);

            // Look up flips for the chosen move
            vector<CellCoord> flipsForChosen;
            bool found = false;
            for (auto &p : legalMovesWithFlips) {
                if (p.first.row == bestFoundMove.row && p.first.col == bestFoundMove.col) { flipsForChosen = p.second; found = true; break; }
            }
            if (!found) {
                // fallback: take the first legal move
                bestFoundMove = legalMoveList[0];
                flipsForChosen = legalMovesWithFlips[0].second;
            }
            cout << "AI chooses: (" << bestFoundMove.row << "," << bestFoundMove.col << ")  score=" << bestScore << "\n";
            applyMoveAndReturnOldValues(board, bestFoundMove, flipsForChosen, currentPlayerToMove);
        }

        // Switch side
        currentPlayerToMove = oppositeSide(currentPlayerToMove);
    }

    return 0;
}

/*
======================== EXPLANATION (SECTION-BY-SECTION) ========================

1) Top-level overview
   - The program implements Othello (Reversi) with an AI using minimax + alpha-beta pruning.
   - All variables and function names are spelled out to be clear what they represent.

2) Constants and enums
   - BOARD_SIZE: board dimension (8).
   - enum CellValue: the three possible cell states: EMPTY (0), BLACK (1), WHITE (-1).

3) MoveCoord struct
   - Simple container for a move coordinate (row, col). Defaults to (-1,-1) when invalid.

4) OthelloBoard struct
   - boardCells[r][c]: 2D integer grid holding current board state.
   - blackDiscCount, whiteDiscCount: cached counts to avoid recomputing repeatedly.
   - initializeBoard(): sets up the standard starting four discs and recalculates counts.
   - recalculateDiscCounts(): iterates grid and updates disc counters.
   - isInsideBoard(r,c): helper to check bounds.

   Why this design? Keeping board state together in a struct makes passing it in recursion easy
   and keeps related helpers (`recalculateDiscCounts`) colocated.

5) Direction arrays and positional weights
   - DIRECTION_ROW / DIRECTION_COL: 8 neighbor directions used during move generation.
   - POSITIONAL_WEIGHTS: an 8x8 table giving a heuristic value to occupying each square.
     Corners are highly positive, some squares adjacent to corners are heavily negative.

6) generateLegalMovesWithFlips(board, playerToMove)
   - For each empty square, scan in all 8 directions.
   - In each direction, collect consecutive opponent discs. When (and only when) that
     sequence is terminated by a friendly disc, those opponent discs become flippable.
   - If any direction produced flippable discs, the empty cell is a legal move; the function
     returns the list of flips for that move.
   - Return type: vector of pairs (MoveCoord, vector of (row,col) flips).

   This function is central: it both determines legal moves and tells the engine exactly
   which discs will change when applying a move (important for undoing moves cleanly).

7) applyMoveAndReturnOldValues(board, move, flippableCells, playerToMove)
   - Applies the move: places the player's disc at the destination and flips every cell in
     flippableCells to the player's color.
   - Before changing a cell we record its coordinates and original value in parallel vectors
     so the caller may undo the move exactly.
   - After changes, recalculate disc counts.
   - Return value: pair( changedCoordinates, oldValues ). These two arrays are the inputs
     for restoreBoardFromOldValues.

   Using this pattern (capture old values, apply, then restore) keeps recursion safe and
   avoids copying the entire board at every node.

8) restoreBoardFromOldValues(board, changedCoords, oldValues)
   - Restores each changed cell to its prior value.
   - Then recalculates disc counts.

9) evaluateBoardForPlayer(board, evaluationPlayer)
   - Computes a single integer score from the perspective of evaluationPlayer.
   - Components:
       a) materialDifference: disc count difference (scaled by 100 later)
       b) mobilityScore: normalized difference in the number of legal moves (0..100 range)
       c) cornerBonus: +25 per corner owned by evaluationPlayer, -25 per corner owned by opponent
       d) positionalScore: sum of POSITIONAL_WEIGHTS for every occupied square, added for
          evaluationPlayer's discs and subtracted for the opponent's discs.
   - Final score = 100*material + 100*mobility + 800*cornerBonus + positionalScore.
   - Note: these multipliers are heuristic and chosen to produce reasonable play; they can be
     tuned for different styles (aggressive, positional, endgame-aware, etc.).

10) CandidateMove and move ordering
    - Before searching children we prepare CandidateMove objects with a quick ordering score:
      POSITIONAL_WEIGHTS[dest] + 10 * number_of_flips. This is a cheap approximation to
      pick likely-good moves earlier, improving alpha-beta pruning.

11) minimaxAlphaBeta(...)
    - Signature includes rootPlayerPerspective. That value is constant for a single top-level
      search and allows us to always evaluate leaf nodes with respect to the original caller.
    - Behavior:
        * If searchDepth==0: return evaluation for root player (leaf node).
        * If current player has no legal moves:
            - If opponent also has no moves: game over -> return very large final material score.
            - Otherwise: it's a pass; recursively search with opponent to move and decreased depth.
        * Otherwise: generate ordered children and apply minimax with alpha-beta pruning.
    - Implementation notes:
        * For each candidate: apply move (saving old values), recurse, then undo.
        * Maintain alpha/beta and perform cutoffs when possible.

12) I/O + game loop (main)
    - Mode choices: human vs AI, AI vs human, AI vs AI.
    - Ask the user for search depth (recommended 4-6 for a balance of speed/strength).
    - Game loop:
        * Print board
        * Generate legal moves for current player
        * If none, check opponent; if both none -> game over; else pass
        * If human turn: prompt for input; validate and apply
        * If AI turn: call minimaxAlphaBeta with rootPlayerPerspective=current player
          and apply the chosen move
        * Switch the side to move

13) Extensions & suggestions (next steps)
    - Iterative deepening with a time limit: call minimax with increasing depths and stop when
      time runs out; return the best move from the last completed iteration.
    - Transposition table (Zobrist hashing + unordered_map): cache results of previously seen
      positions (greatly speeds up search in practice).
    - Bitboards: represent each color's discs as a 64-bit integer for extremely fast move
      generation and flipping operations. This is how high-performance Othello engines work.
    - More advanced heuristics: stability, frontier disc count, parity, endgame exact search.

=========================================================================================
*/
