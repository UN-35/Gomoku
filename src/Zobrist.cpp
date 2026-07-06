#include "Zobrist.hpp"

bool Zobrist::s_initialized = false;
std::uint64_t Zobrist::s_cells[Board::Size][Board::Size][2];
std::uint64_t Zobrist::s_side[2];
std::uint64_t Zobrist::s_captures[2][11];
std::uint64_t Zobrist::s_pendingFlag;
std::uint64_t Zobrist::s_pendingWinner[2];
std::uint64_t Zobrist::s_pendingCells[Board::Size][Board::Size];

std::uint64_t Zobrist::hash(const Board &board, Board::Cell sideToMove,
	std::size_t blackCaptures, std::size_t whiteCaptures,
	bool hasPendingLine, Board::Cell pendingWinner,
	const std::vector<Rules::Position> &pendingLine)
{
	std::uint64_t value = 0;

	init();
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			const Board::Cell cell = board.getCell(x, y);

			if (cell == Board::Black || cell == Board::White)
				value ^= s_cells[y][x][cellIndex(cell)];
		}
	}
	if (sideToMove == Board::Black || sideToMove == Board::White)
		value ^= s_side[cellIndex(sideToMove)];
	if (blackCaptures > 10)
		blackCaptures = 10;
	if (whiteCaptures > 10)
		whiteCaptures = 10;
	value ^= s_captures[0][blackCaptures];
	value ^= s_captures[1][whiteCaptures];
	if (hasPendingLine)
	{
		value ^= s_pendingFlag;
		if (pendingWinner == Board::Black || pendingWinner == Board::White)
			value ^= s_pendingWinner[cellIndex(pendingWinner)];
		for (std::size_t i = 0; i < pendingLine.size(); ++i)
		{
			if (pendingLine[i].x < Board::Size && pendingLine[i].y < Board::Size)
				value ^= s_pendingCells[pendingLine[i].y][pendingLine[i].x];
		}
	}
	return value;
}

std::uint64_t Zobrist::stoneValue(std::size_t x, std::size_t y, Board::Cell cell)
{
	init();
	if (x >= Board::Size || y >= Board::Size
		|| (cell != Board::Black && cell != Board::White))
		return 0;
	return s_cells[y][x][cellIndex(cell)];
}

std::uint64_t Zobrist::sideValue(Board::Cell sideToMove)
{
	init();
	if (sideToMove != Board::Black && sideToMove != Board::White)
		return 0;
	return s_side[cellIndex(sideToMove)];
}

std::uint64_t Zobrist::capturesValue(Board::Cell cell, std::size_t captures)
{
	init();
	if (cell != Board::Black && cell != Board::White)
		return 0;
	if (captures > 10)
		captures = 10;
	return s_captures[cellIndex(cell)][captures];
}

std::uint64_t Zobrist::pendingValue(bool hasPendingLine, Board::Cell pendingWinner,
	const std::vector<Rules::Position> &pendingLine)
{
	std::uint64_t value = 0;

	init();
	if (!hasPendingLine)
		return 0;
	value ^= s_pendingFlag;
	if (pendingWinner == Board::Black || pendingWinner == Board::White)
		value ^= s_pendingWinner[cellIndex(pendingWinner)];
	for (std::size_t i = 0; i < pendingLine.size(); ++i)
	{
		if (pendingLine[i].x < Board::Size && pendingLine[i].y < Board::Size)
			value ^= s_pendingCells[pendingLine[i].y][pendingLine[i].x];
	}
	return value;
}

void Zobrist::init()
{
	std::uint64_t state = 0x9e3779b97f4a7c15ULL;

	if (s_initialized)
		return;
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			for (std::size_t cell = 0; cell < 2; ++cell)
				s_cells[y][x][cell] = randomValue(state);
			s_pendingCells[y][x] = randomValue(state);
		}
	}
	for (std::size_t i = 0; i < 2; ++i)
	{
		s_side[i] = randomValue(state);
		s_pendingWinner[i] = randomValue(state);
		for (std::size_t captures = 0; captures <= 10; ++captures)
			s_captures[i][captures] = randomValue(state);
	}
	s_pendingFlag = randomValue(state);
	s_initialized = true;
}

std::uint64_t Zobrist::randomValue(std::uint64_t &state)
{
	state += 0x9e3779b97f4a7c15ULL;
	std::uint64_t z = state;

	z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
	z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
	return z ^ (z >> 31);
}

std::size_t Zobrist::cellIndex(Board::Cell cell)
{
	return cell == Board::Black ? 0 : 1;
}
