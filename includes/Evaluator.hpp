#ifndef EVALUATOR_HPP
# define EVALUATOR_HPP

# include "Board.hpp"

# include <cstddef>

class Evaluator
{
public:
	static int evaluatePosition(const Board &board, Board::Cell player, Board::Cell opponent,
		std::size_t playerCaptures, std::size_t opponentCaptures);

private:
	static int evaluatePlayer(const Board &board, Board::Cell player);
	static int evaluateLine(const Board &board, Board::Cell player, int startX, int startY, int dx, int dy);
	static int scoreWindow(int stones, int empty, bool openBefore, bool openAfter);
	static int countImmediateCaptureOpportunities(const Board &board, Board::Cell player);
	static bool isLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell player);
	static bool isInBounds(int x, int y);
};

#endif
