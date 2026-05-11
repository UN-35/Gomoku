#include "Board.hpp"

Board::Board()
{
	clear();
}

std::size_t Board::size() const
{
	return Size;
}

void Board::clear()
{
	for (std::size_t y = 0; y < Size; ++y)
	{
		for (std::size_t x = 0; x < Size; ++x)
			m_cells[y][x] = Empty;
	}
}

bool Board::isEmpty(std::size_t x, std::size_t y) const
{
	return getCell(x, y) == Empty;
}

Board::Cell Board::getCell(std::size_t x, std::size_t y) const
{
	if (!isInBounds(x, y))
		return Empty;
	return m_cells[y][x];
}

bool Board::setCell(std::size_t x, std::size_t y, Cell cell)
{
	if (!isInBounds(x, y))
		return false;
	m_cells[y][x] = cell;
	return true;
}

bool Board::isInBounds(std::size_t x, std::size_t y) const
{
	return x < Size && y < Size;
}
