#include "Evaluator.hpp"

#include "Rules.hpp"

#include <vector>

int Evaluator::evaluatePosition(const Board &board, Board::Cell player, Board::Cell opponent,
	std::size_t playerCaptures, std::size_t opponentCaptures)
{
	const int playerScore = evaluatePlayer(board, player)
		+ static_cast<int>(playerCaptures) * 1000
		+ countImmediateCaptureOpportunities(board, player) * 900;
	const int opponentScore = evaluatePlayer(board, opponent)
		+ static_cast<int>(opponentCaptures) * 1000
		+ countImmediateCaptureOpportunities(board, opponent) * 900;

	return playerScore - opponentScore;
}

int Evaluator::evaluatePlayer(const Board &board, Board::Cell player)
{
	int score = 0;
	const int directions[4][2] = {
		{1, 0},
		{0, 1},
		{1, 1},
		{1, -1}
	};

	for (int direction = 0; direction < 4; ++direction)
	{
		for (std::size_t y = 0; y < Board::Size; ++y)
		{
			for (std::size_t x = 0; x < Board::Size; ++x)
				score += evaluateLine(board, player, static_cast<int>(x), static_cast<int>(y),
					directions[direction][0], directions[direction][1]);
		}
	}
	return score;
}

int Evaluator::evaluateLine(const Board &board, Board::Cell player, int startX, int startY, int dx, int dy)
{
	int stones = 0;
	int empty = 0;

	for (int i = 0; i < 5; ++i)
	{
		const int x = startX + dx * i;
		const int y = startY + dy * i;
		Board::Cell cell;

		if (!isInBounds(x, y))
			return 0;
		cell = board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y));
		if (cell == player)
			++stones;
		else if (cell == Board::Empty)
			++empty;
		else
			return 0;
	}
	return scoreWindow(stones, empty,
		isInBounds(startX - dx, startY - dy)
			&& board.getCell(static_cast<std::size_t>(startX - dx), static_cast<std::size_t>(startY - dy)) == Board::Empty,
		isInBounds(startX + dx * 5, startY + dy * 5)
			&& board.getCell(static_cast<std::size_t>(startX + dx * 5), static_cast<std::size_t>(startY + dy * 5)) == Board::Empty);
}

int Evaluator::scoreWindow(int stones, int empty, bool openBefore, bool openAfter)
{
	const int openEnds = static_cast<int>(openBefore) + static_cast<int>(openAfter);

	if (stones >= 5)
		return 1000000;
	if (stones == 4 && empty == 1 && openEnds == 2)
		return 300000;
	if (stones == 4 && empty == 1 && openEnds == 1)
		return 70000;
	if (stones == 3 && empty == 2 && openEnds == 2)
		return 12000;
	if (stones == 3 && empty == 2 && openEnds == 1)
		return 2500;
	if (stones == 2 && empty == 3 && openEnds == 2)
		return 600;
	if (stones == 2 && empty == 3 && openEnds == 1)
		return 120;
	return 0;
}

int Evaluator::countImmediateCaptureOpportunities(const Board &board, Board::Cell player)
{
	int opportunities = 0;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			Board testBoard = board;
			std::vector<Rules::Position> captures;

			if (!isLegalMove(board, x, y, player))
				continue;
			testBoard.setCell(x, y, player);
			captures = Rules::findCaptures(testBoard, x, y, player);
			if (!captures.empty())
				opportunities += static_cast<int>(captures.size());
		}
	}
	return opportunities;
}

bool Evaluator::isLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell player)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	if (!board.isEmpty(x, y))
		return false;
	if (!testBoard.setCell(x, y, player))
		return false;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, player);
	captures = Rules::findCaptures(testBoard, x, y, player);
	return freeThrees < 2 || !captures.empty();
}

bool Evaluator::isInBounds(int x, int y)
{
	return x >= 0 && y >= 0
		&& x < static_cast<int>(Board::Size)
		&& y < static_cast<int>(Board::Size);
}
