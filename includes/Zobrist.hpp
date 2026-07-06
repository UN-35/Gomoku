#ifndef ZOBRIST_HPP
# define ZOBRIST_HPP

# include "Board.hpp"
# include "Rules.hpp"

# include <cstddef>
# include <cstdint>
# include <vector>

class Zobrist
{
public:
	static std::uint64_t hash(const Board &board, Board::Cell sideToMove,
		std::size_t blackCaptures, std::size_t whiteCaptures,
		bool hasPendingLine, Board::Cell pendingWinner,
		const std::vector<Rules::Position> &pendingLine);
	static std::uint64_t stoneValue(std::size_t x, std::size_t y, Board::Cell cell);
	static std::uint64_t sideValue(Board::Cell sideToMove);
	static std::uint64_t capturesValue(Board::Cell cell, std::size_t captures);
	static std::uint64_t pendingValue(bool hasPendingLine, Board::Cell pendingWinner,
		const std::vector<Rules::Position> &pendingLine);

private:
	static void init();
	static std::uint64_t randomValue(std::uint64_t &state);
	static std::size_t cellIndex(Board::Cell cell);

	static bool s_initialized;
	static std::uint64_t s_cells[Board::Size][Board::Size][2];
	static std::uint64_t s_side[2];
	static std::uint64_t s_captures[2][11];
	static std::uint64_t s_pendingFlag;
	static std::uint64_t s_pendingWinner[2];
	static std::uint64_t s_pendingCells[Board::Size][Board::Size];
};

#endif
