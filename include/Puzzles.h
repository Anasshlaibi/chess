#pragma once
#include <string>
#include <vector>

struct ChessPuzzle {
    std::string title;
    std::string theme;
    std::string fen;
    std::string solutionUci;
    std::string hintText;
};

inline const std::vector<ChessPuzzle>& builtInPuzzles() {
    static const std::vector<ChessPuzzle> puzzles = {
        {
            "Back-Rank Knockout",
            "Mate in 1",
            "6k1/5ppp/8/8/8/8/5PPP/3R2K1 w - - 0 1",
            "d1d8",
            "The Black King is trapped behind its own pawns on the 8th rank!"
        },
        {
            "Scholar's Strike",
            "Mate in 1",
            "r1bqkb1r/pppp1ppp/2n2n2/4p2Q/2B1P3/8/PPPP1PPP/RNB1K1NR w KQkq - 4 4",
            "h5f7",
            "Both your Queen and Bishop aim at the weak f7 square."
        },
        {
            "Royal Knight Fork",
            "Knight Fork",
            "q3k3/8/8/3N4/8/8/8/4K3 w - - 0 1",
            "d5c7",
            "Jump your Knight to attack both the King on e8 and Queen on a8 at once!"
        },
        {
            "Queen & Bishop Battery",
            "Mate in 1",
            "5rk1/5ppp/8/8/6Q1/8/1B3PPP/6K1 w - - 0 1",
            "g4g7",
            "Your Bishop on b2 backs up the Queen on the long diagonal—strike g7!"
        },
        {
            "Arabian Corner Mate",
            "Mate in 1",
            "7k/5N1p/8/8/8/8/8/6RK w - - 0 1",
            "g1g8",
            "Your Knight guards g8 and cuts off h8—finish with the Rook!"
        },
        {
            "Smothered Mate",
            "Mate in 1",
            "6rk/6pp/8/4N3/8/8/8/6K1 w - - 0 1",
            "e5f7",
            "The Black King is completely boxed in—deliver mate with the Knight!"
        },
        {
            "Double Rook Ladder",
            "Mate in 1",
            "4k3/R7/8/8/8/8/1R6/4K3 w - - 0 1",
            "b2b8",
            "Your Rook on a7 seals the 7th rank—deliver checkmate on rank 8!"
        },
        {
            "Queen Diagonal Fork",
            "Winning Material",
            "4k3/8/8/r7/8/8/8/3QK3 w - - 0 1",
            "d1a4",
            "Give check on the a4-e8 diagonal while attacking the undefended Rook on a5!"
        },
        {
            "Promotion Checkmate",
            "Promotion Mate",
            "5k2/3P1P2/5K2/8/8/8/8/8 w - - 0 1",
            "d7d8q",
            "Promote your d-pawn to a Queen to seal checkmate!"
        },
        {
            "Free Queen Capture",
            "Tactical Vision",
            "4k3/8/8/3q4/8/2N5/8/4K3 w - - 0 1",
            "c3d5",
            "Spot the undefended Black Queen in the center and capture it!"
        }
    };
    return puzzles;
}
