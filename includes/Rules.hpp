#ifndef RULES_HPP
# define RULES_HPP

# include "Board.hpp"

# include <cstddef>
# include <vector>

class Rules
{
public:
	struct Position
	{
		std::size_t x;
		std::size_t y;
	};

	static bool hasWon(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static std::vector<Position> findWinningLine(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static std::vector<Position> findCaptures(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool canOpponentCaptureLine(const Board &board, const std::vector<Position> &line, Board::Cell lineOwner);
	static bool capturesLine(const std::vector<Position> &captures, const std::vector<Position> &line);
	static bool isDoubleThree(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static int countFreeThrees(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);

private:
	static int countDirection(const Board &board, int x, int y, int dx, int dy, Board::Cell cell);
	static bool hasFreeThreeInDirection(const Board &board, int x, int y, int dx, int dy, Board::Cell cell);
	static bool createsOpenFour(const Board &board, int originalX, int originalY, int extensionX, int extensionY, int dx, int dy, Board::Cell cell);
	static bool segmentContains(int startX, int startY, int dx, int dy, int length, int x, int y);
	static Board::Cell opponentOf(Board::Cell cell);
	static bool containsPosition(const std::vector<Position> &positions, const Position &position);
	static bool isInBounds(int x, int y);
};

#endif
