#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <memory>
#include <string.h>
#include <random>
#include <cctype>
#include <string>
#include <sstream>


enum class PieceColor {
    WHITE,
    BLACK,
    NONE
};

enum class PieceType {
    PAWN,
    KNIGHT,
    BISHOP,
    ROOK,
    QUEEN,
    KING,
    NONE,
};

class Piece {
public:
    PieceColor color;
    PieceType type;

    struct Position {
        int x;
        int y;
        Position(int xPos, int yPos) : x(xPos), y(yPos) {}
    } currentPosition;

    Piece(PieceColor color, PieceType type, int startX, int startY) : color(color), type(type), currentPosition(startX, startY) {}
};

bool isPathClear(int x1, int y1, int x2, int y2, const std::unique_ptr<Piece> (&board)[8][8]) {
    // Determine direction of travel: -1, 0, or 1
    int stepX = (x2 == x1) ? 0 : (x2 > x1 ? 1 : -1);
    int stepY = (y2 == y1) ? 0 : (y2 > y1 ? 1 : -1);

    int currX = x1 + stepX;
    int currY = y1 + stepY;

    // Loop until we are just before the destination square
    while (currX != x2 || currY != y2) {
        // Check bounds
        if (currX < 0 || currX >= 8 || currY < 0 || currY >= 8) {
            return false;
        }
        if (board[currX][currY] != nullptr) {
            return false; // Found an obstruction
        }
        currX += stepX;
        currY += stepY;
    }
    return true;
}

bool validatePawnMove(int startX, int startY, int endX, int endY, const std::unique_ptr<Piece> (&board)[8][8]) {
    const auto& movingPiece = board[startX][startY];
    if (movingPiece == nullptr) return false;

    int direction = (movingPiece->color == PieceColor::WHITE) ? 1 : -1;
    int startRank = (movingPiece->color == PieceColor::WHITE) ? 1 : 6;

    int dx = endX - startX;
    int dy = endY - startY;

    // Moving forward (no capture)
    if (dx == 0) {
        // Single move
        if (dy == direction && board[endX][endY] == nullptr) {
            return true;
        }
        // Double move from starting position
        if (dy == 2 * direction && startY == startRank &&
            board[endX][endY] == nullptr &&
            board[startX][startY + direction] == nullptr) {
            return true;
        }
    }
    // Capturing
    else if (std::abs(dx) == 1 && dy == direction) {
        if (board[endX][endY] != nullptr &&
            board[endX][endY]->color != movingPiece->color) {
            return true;
        }
    }

    return false;
}

bool isValidMove(int startX, int startY, int endX, int endY, const std::unique_ptr<Piece> (&board)[8][8]) {
    // Fix bounds checking - should be 8, not 7
    if(startX < 0 || startX >= 8 || startY < 0 || startY >= 8) return false;
    if (endX < 0 || endX >= 8 || endY < 0 || endY >= 8) return false;

    const auto& movingPiece = board[startX][startY];
    if (movingPiece == nullptr) return false;

    const auto& targetSquare = board[endX][endY];
    if (targetSquare != nullptr && targetSquare->color == movingPiece->color) { return false;}

    int dy = std::abs(endY - startY);
    int dx = std::abs(endX - startX);

    // Specific piece logic
    switch (movingPiece->type) {
        case PieceType::ROOK:
            if (startX != endX && startY != endY) return false; // Must be straight line
            return isPathClear(startX, startY, endX, endY, board);

        case PieceType::BISHOP:
            if (dx != dy) return false; // Must be diagonal
            return isPathClear(startX, startY, endX, endY, board);

        case PieceType::QUEEN:
            if ((startX != endX && startY != endY) && (dx != dy)) return false;
            return isPathClear(startX, startY, endX, endY, board);

        case PieceType::KNIGHT:
            // Knights move in (2,1) or (1,2) combinations. Product is always 2.
            // Knights ignore path obstructions, so we don't call isPathClear.
            return (dx * dy == 2);

        case PieceType::KING:
            return (dx <= 1 && dy <= 1);

        case PieceType::PAWN:
            // Pawns are special because they move differently when taking
            return validatePawnMove(startX, startY, endX, endY, board);

        default:
            return false;
    }
}

void setupBoard(std::unique_ptr<Piece> board[8][8]) {
    // Initialize all positions to nullptr first
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            board[i][j] = nullptr;
        }
    }

    // Setting up the pawns
    for (int i = 0; i < 8; i++) {
        board[i][1] = std::make_unique<Piece>(PieceColor::WHITE, PieceType::PAWN, i, 1);
        board[i][6] = std::make_unique<Piece>(PieceColor::BLACK, PieceType::PAWN, i, 6);
    }

    PieceType backRank[] = {
        PieceType::ROOK, PieceType::KNIGHT, PieceType::BISHOP, PieceType::QUEEN,
        PieceType::KING, PieceType::BISHOP, PieceType::KNIGHT, PieceType::ROOK,
    };

    for(int i = 0; i < 8; i++) {
        board[i][0] = std::make_unique<Piece>(PieceColor::WHITE, backRank[i], i, 0);
        board[i][7] = std::make_unique<Piece>(PieceColor::BLACK, backRank[i], i, 7);
    }
}

std::string positionToAlgebraic(int x, int y) {
    char file = 'a' + x;
    char rank = '1' + y;
    return std::string(1, file) + std::string(1, rank);
}

bool algebraicToPosition(const std::string& algebraic, int& x, int& y) {
    if (algebraic.length() < 2) return false;

    char file = algebraic[0];
    char rank = algebraic[1];

    if (file < 'a' || file > 'h' || rank < '1' || rank > '8') return false;

    x = file - 'a';
    y = rank - '1';
    return true;
}

bool isKingInCheck(PieceColor kingColor, const std::unique_ptr<Piece> (&board)[8][8]) {
    // Find the king's position
    int kingX = -1, kingY = -1;
    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            if (board[x][y] != nullptr &&
                board[x][y]->type == PieceType::KING &&
                board[x][y]->color == kingColor) {
                kingX = x;
                kingY = y;
                break;
            }
        }
        if (kingX != -1) break;
    }

    if (kingX == -1) return true; // King not found (should never happen)

    // Check if any opponent piece can attack the king
    for (int x = 0; x < 8; x++) {
        for (int y = 0; y < 8; y++) {
            if (board[x][y] != nullptr && board[x][y]->color != kingColor) {
                // If this piece can move to the king's square, it's check
                if (isValidMove(x, y, kingX, kingY, board)) {
                    return true;
                }
            }
        }
    }

    return false;
}

// Helper function to simulate a move on a copy of the board
bool simulateMoveAndCheckCheck(int startX, int startY, int endX, int endY,
                              PieceColor currentPlayer,
                              const std::unique_ptr<Piece> (&board)[8][8]) {

    // Create a temporary board to simulate the move
    std::unique_ptr<Piece> tempBoard[8][8];

    // Initialize all to nullptr
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            tempBoard[i][j] = nullptr;
        }
    }

    // Copy the current board state
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (board[i][j] != nullptr) {
                tempBoard[i][j] = std::make_unique<Piece>(
                    board[i][j]->color,
                    board[i][j]->type,
                    i, j
                );
            }
        }
    }

    // Make the move on the temporary board
    tempBoard[endX][endY] = std::move(tempBoard[startX][startY]);
    tempBoard[startX][startY] = nullptr;

    // Check if the king is in check after the move
    bool inCheck = isKingInCheck(currentPlayer, tempBoard);

    // Clean up temporary board
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            tempBoard[i][j] = nullptr;
        }
    }

    return inCheck;
}

bool isCheckmate(PieceColor currentPlayer, const std::unique_ptr<Piece> (&board)[8][8]) {
    // First check if the king is in check
    if (!isKingInCheck(currentPlayer, board)) {
        return false;
    }

    // Try all possible moves for all pieces of the current player
    for (int startX = 0; startX < 8; startX++) {
        for (int startY = 0; startY < 8; startY++) {
            if (board[startX][startY] != nullptr &&
                board[startX][startY]->color == currentPlayer) {

                // Try all possible destination squares
                for (int endX = 0; endX < 8; endX++) {
                    for (int endY = 0; endY < 8; endY++) {
                        if (isValidMove(startX, startY, endX, endY, board)) {
                            // Check if this move would leave the king in check
                            if (!simulateMoveAndCheckCheck(startX, startY, endX, endY,
                                                          currentPlayer, board)) {
                                return false; // Found a legal move
                            }
                        }
                    }
                }
            }
        }
    }

    return true; // No legal moves found
}

bool isStalemate(PieceColor currentPlayer, const std::unique_ptr<Piece> (&board)[8][8]) {
    // If king is in check, it's not stalemate
    if (isKingInCheck(currentPlayer, board)) {
        return false;
    }

    // Check if any legal moves exist
    for (int startX = 0; startX < 8; startX++) {
        for (int startY = 0; startY < 8; startY++) {
            if (board[startX][startY] != nullptr &&
                board[startX][startY]->color == currentPlayer) {

                for (int endX = 0; endX < 8; endX++) {
                    for (int endY = 0; endY < 8; endY++) {
                        if (isValidMove(startX, startY, endX, endY, board)) {
                            if (!simulateMoveAndCheckCheck(startX, startY, endX, endY,
                                                          currentPlayer, board)) {
                                return false; // Found a legal move
                            }
                        }
                    }
                }
            }
        }
    }

    return true; // No legal moves, but king not in check = stalemate
}

void displayBoard(const std::unique_ptr<Piece> (&board)[8][8]) {
    std::cout << "\n  a b c d e f g h\n";
    std::cout << "  -----------------\n";

    for(int y = 7; y >= 0; --y) {
        std::cout << y + 1 << " ";
        for(int x = 0; x < 8; ++x) {
            if(board[x][y] == nullptr) {
                std::cout << ((x + y) % 2 == 0 ? "." : "#") << " ";
            } else {
                char c = ' ';
                switch(board[x][y]->type) {
                    case PieceType::PAWN: c = 'P'; break;
                    case PieceType::ROOK: c = 'R'; break;
                    case PieceType::KNIGHT: c = 'N'; break;
                    case PieceType::BISHOP: c = 'B'; break;
                    case PieceType::QUEEN: c = 'Q'; break;
                    case PieceType::KING: c = 'K'; break;
                    default: c = '?';
                }
                if(board[x][y]->color == PieceColor::BLACK) {
                    c = std::tolower(c);
                }
                std::cout << c << " ";
            }
        }
        std::cout << " " << y + 1 << "\n";
    }

    std::cout << "  -----------------\n";
    std::cout << "  a b c d e f g h\n";
}

// Main game loop
void playChess() {
    std::unique_ptr<Piece> board[8][8];
    setupBoard(board);

    PieceColor currentPlayer = PieceColor::WHITE;
    bool gameRunning = true;
    std::string input;

    std::cout << "Welcome to Chess!\n";
    std::cout << "Enter moves in algebraic notation (e.g., 'e2 e4')\n";
    std::cout << "Type 'quit' to exit, 'help' for commands\n\n";

    displayBoard(board);

    while (gameRunning) {
        // Check for check/checkmate/stalemate
        if (isKingInCheck(currentPlayer, board)) {
            if (isCheckmate(currentPlayer, board)) {
                std::cout << "\n♔ CHECKMATE! "
                          << (currentPlayer == PieceColor::WHITE ? "Black" : "White")
                          << " wins! ♔\n";
                break;
            } else {
                std::cout << "\n⚠ CHECK! "
                          << (currentPlayer == PieceColor::WHITE ? "White" : "Black")
                          << " king is in check! ⚠\n";
            }
        } else if (isStalemate(currentPlayer, board)) {
            std::cout << "\n🤝 STALEMATE! The game is a draw. 🤝\n";
            break;
        }

        // Get player input
        std::cout << "\n" << (currentPlayer == PieceColor::WHITE ? "White" : "Black")
                  << "'s turn. Enter move: ";
        std::getline(std::cin, input);

        // Convert to lowercase for easier processing
        std::transform(input.begin(), input.end(), input.begin(), ::tolower);

        // Handle commands
        if (input == "quit" || input == "exit") {
            std::cout << "Thanks for playing!\n";
            gameRunning = false;
            break;
        }

        if (input == "help") {
            std::cout << "\nCommands:\n";
            std::cout << "  - Enter moves as 'e2 e4' (start square, space, end square)\n";
            std::cout << "  - Type 'quit' to exit\n";
            std::cout << "  - Type 'board' to redisplay the board\n";
            std::cout << "  - Type 'moves' to see piece movement rules\n";
            continue;
        }

        if (input == "board") {
            displayBoard(board);
            continue;
        }

        if (input == "moves") {
            std::cout << "\nPiece Movement Rules:\n";
            std::cout << "  ♙ Pawn: Move forward 1, 2 from start, capture diagonally\n";
            std::cout << "  ♖ Rook: Move horizontally/vertically any distance\n";
            std::cout << "  ♘ Knight: Move in L-shape (2+1), jumps over pieces\n";
            std::cout << "  ♗ Bishop: Move diagonally any distance\n";
            std::cout << "  ♕ Queen: Move horizontally, vertically, or diagonally\n";
            std::cout << "  ♔ King: Move one square in any direction\n";
            continue;
        }

        // Parse move
        std::istringstream iss(input);
        std::string startStr, endStr;
        iss >> startStr >> endStr;

        if (startStr.empty() || endStr.empty()) {
            std::cout << "Invalid format! Use 'e2 e4' format.\n";
            continue;
        }

        int startX, startY, endX, endY;
        if (!algebraicToPosition(startStr, startX, startY) ||
            !algebraicToPosition(endStr, endX, endY)) {
            std::cout << "Invalid square! Use letters a-h and numbers 1-8.\n";
            continue;
        }

        if (board[startX][startY] == nullptr ||
            board[startX][startY]->color != currentPlayer) {
            std::cout << "That's not your piece!\n";
            continue;
        }

        // Validate move
        if (!isValidMove(startX, startY, endX, endY, board)) {
            std::cout << "Invalid move for that piece!\n";
            continue;
        }

        // Check if move would leave king in check
        if (simulateMoveAndCheckCheck(startX, startY, endX, endY, currentPlayer, board)) {
            std::cout << "Illegal move: Would leave your king in check!\n";
            continue;
        }

        // Make the move
        std::cout << "Moving " << startStr << " to " << endStr << "\n";
        board[endX][endY] = std::move(board[startX][startY]);
        board[startX][startY] = nullptr;

        // Update piece position
        if (board[endX][endY] != nullptr) {
            board[endX][endY]->currentPosition.x = endX;
            board[endX][endY]->currentPosition.y = endY;
        }

        // Display updated board
        displayBoard(board);

        // Switch players
        currentPlayer = (currentPlayer == PieceColor::WHITE) ?
                         PieceColor::BLACK : PieceColor::WHITE;
    }
}

// Main function
int main() {
    playChess();
    return 0;
}