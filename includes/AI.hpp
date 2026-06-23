#ifndef AI_HPP
# define AI_HPP

# include "Board.hpp"
# include "Rules.hpp"

# include <cstddef>
# include <vector>

class AI
{
public:
	struct Move
	{
		std::size_t x;
		std::size_t y;
		bool found;
	};

	struct GameState
	{
		const Board &board;
		Board::Cell aiCell;
		Board::Cell humanCell;
		std::size_t aiCaptures;
		std::size_t humanCaptures;
		bool hasPendingLine;
		std::vector<Rules::Position> pendingLine;
	};

	static Move findBestMove(const GameState &state);

private:
	static bool isLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool moveWinsImmediately(const GameState &state, std::size_t x, std::size_t y, Board::Cell cell, std::size_t captures);
	static bool moveCapturesPendingLine(const GameState &state, std::size_t x, std::size_t y);
	static bool hasNeighbor(const Board &board, std::size_t x, std::size_t y);
	static Move makeMove(std::size_t x, std::size_t y);
	static Move noMove();
};

#endif
