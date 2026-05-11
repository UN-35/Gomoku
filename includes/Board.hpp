#ifndef BOARD_HPP
# define BOARD_HPP

# include <cstddef>

class Board
{
public:
	static constexpr std::size_t Size = 19;

	enum Cell
	{
		Empty,
		Black,
		White
	};

	Board();

	std::size_t size() const;
	void clear();
	bool isEmpty(std::size_t x, std::size_t y) const;
	Cell getCell(std::size_t x, std::size_t y) const;
	bool setCell(std::size_t x, std::size_t y, Cell cell);

private:
	bool isInBounds(std::size_t x, std::size_t y) const;

	Cell m_cells[Size][Size];
};

#endif
