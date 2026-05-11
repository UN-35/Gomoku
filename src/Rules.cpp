#include "Rules.hpp"

bool Rules::hasWon(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	return !findWinningLine(board, x, y, cell).empty();
}

std::vector<Rules::Position> Rules::findWinningLine(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	const int startX = static_cast<int>(x);
	const int startY = static_cast<int>(y);
	const int directions[4][2] = {
		{1, 0},
		{0, 1},
		{1, 1},
		{1, -1}
	};
	std::vector<Position> line;

	if (cell == Board::Empty || board.getCell(x, y) != cell)
		return line;
	for (int i = 0; i < 4; ++i)
	{
		const int dx = directions[i][0];
		const int dy = directions[i][1];
		const int aligned = 1
			+ countDirection(board, startX, startY, dx, dy, cell)
			+ countDirection(board, startX, startY, -dx, -dy, cell);

		if (aligned >= 5)
		{
			int lineX = startX - dx;
			int lineY = startY - dy;

			while (isInBounds(lineX, lineY)
				&& board.getCell(static_cast<std::size_t>(lineX), static_cast<std::size_t>(lineY)) == cell)
			{
				lineX -= dx;
				lineY -= dy;
			}
			lineX += dx;
			lineY += dy;
			while (isInBounds(lineX, lineY)
				&& board.getCell(static_cast<std::size_t>(lineX), static_cast<std::size_t>(lineY)) == cell)
			{
				line.push_back(Position{static_cast<std::size_t>(lineX), static_cast<std::size_t>(lineY)});
				lineX += dx;
				lineY += dy;
			}
			return line;
		}
	}
	return line;
}

std::vector<Rules::Position> Rules::findCaptures(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	const int startX = static_cast<int>(x);
	const int startY = static_cast<int>(y);
	const Board::Cell opponent = opponentOf(cell);
	const int directions[8][2] = {
		{1, 0},
		{-1, 0},
		{0, 1},
		{0, -1},
		{1, 1},
		{-1, -1},
		{1, -1},
		{-1, 1}
	};
	std::vector<Position> captures;

	if (cell == Board::Empty || opponent == Board::Empty || board.getCell(x, y) != cell)
		return captures;
	for (int i = 0; i < 8; ++i)
	{
		const int dx = directions[i][0];
		const int dy = directions[i][1];
		const int firstX = startX + dx;
		const int firstY = startY + dy;
		const int secondX = startX + dx * 2;
		const int secondY = startY + dy * 2;
		const int thirdX = startX + dx * 3;
		const int thirdY = startY + dy * 3;

		if (!isInBounds(firstX, firstY)
			|| !isInBounds(secondX, secondY)
			|| !isInBounds(thirdX, thirdY))
			continue;
		if (board.getCell(static_cast<std::size_t>(firstX), static_cast<std::size_t>(firstY)) == opponent
			&& board.getCell(static_cast<std::size_t>(secondX), static_cast<std::size_t>(secondY)) == opponent
			&& board.getCell(static_cast<std::size_t>(thirdX), static_cast<std::size_t>(thirdY)) == cell)
		{
			captures.push_back(Position{static_cast<std::size_t>(firstX), static_cast<std::size_t>(firstY)});
			captures.push_back(Position{static_cast<std::size_t>(secondX), static_cast<std::size_t>(secondY)});
		}
	}
	return captures;
}

bool Rules::canOpponentCaptureLine(const Board &board, const std::vector<Position> &line, Board::Cell lineOwner)
{
	const Board::Cell opponent = opponentOf(lineOwner);

	if (line.empty() || opponent == Board::Empty)
		return false;
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (!board.isEmpty(x, y))
				continue;

			Board testBoard = board;
			testBoard.setCell(x, y, opponent);
			if (capturesLine(findCaptures(testBoard, x, y, opponent), line))
				return true;
		}
	}
	return false;
}

bool Rules::capturesLine(const std::vector<Position> &captures, const std::vector<Position> &line)
{
	for (std::size_t i = 0; i < captures.size(); ++i)
	{
		if (containsPosition(line, captures[i]))
			return true;
	}
	return false;
}

int Rules::countDirection(const Board &board, int x, int y, int dx, int dy, Board::Cell cell)
{
	int count = 0;

	x += dx;
	y += dy;
	while (isInBounds(x, y)
		&& board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)) == cell)
	{
		++count;
		x += dx;
		y += dy;
	}
	return count;
}

Board::Cell Rules::opponentOf(Board::Cell cell)
{
	if (cell == Board::Black)
		return Board::White;
	if (cell == Board::White)
		return Board::Black;
	return Board::Empty;
}

bool Rules::containsPosition(const std::vector<Position> &positions, const Position &position)
{
	for (std::size_t i = 0; i < positions.size(); ++i)
	{
		if (positions[i].x == position.x && positions[i].y == position.y)
			return true;
	}
	return false;
}

bool Rules::isInBounds(int x, int y)
{
	return x >= 0 && y >= 0
		&& x < static_cast<int>(Board::Size)
		&& y < static_cast<int>(Board::Size);
}
