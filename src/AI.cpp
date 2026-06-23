#include "AI.hpp"

AI::Move AI::findBestMove(const GameState &state)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (moveCapturesPendingLine(state, x, y))
				return makeMove(x, y);
		}
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (moveWinsImmediately(state, x, y, state.aiCell, state.aiCaptures))
				return makeMove(x, y);
		}
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (moveWinsImmediately(state, x, y, state.humanCell, state.humanCaptures)
				&& isLegalMove(state.board, x, y, state.aiCell))
				return makeMove(x, y);
		}
	}
	for (std::size_t distance = 0; distance < Board::Size; ++distance)
	{
		for (std::size_t y = 0; y < Board::Size; ++y)
		{
			for (std::size_t x = 0; x < Board::Size; ++x)
			{
				const std::size_t center = Board::Size / 2;
				const std::size_t dx = (x > center) ? x - center : center - x;
				const std::size_t dy = (y > center) ? y - center : center - y;

				if (dx + dy == distance && hasNeighbor(state.board, x, y)
					&& isLegalMove(state.board, x, y, state.aiCell))
					return makeMove(x, y);
			}
		}
	}
	if (isLegalMove(state.board, Board::Size / 2, Board::Size / 2, state.aiCell))
		return makeMove(Board::Size / 2, Board::Size / 2);
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (isLegalMove(state.board, x, y, state.aiCell))
				return makeMove(x, y);
		}
	}
	return noMove();
}

bool AI::isLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	if (!board.isEmpty(x, y))
		return false;
	if (!testBoard.setCell(x, y, cell))
		return false;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, cell);
	captures = Rules::findCaptures(testBoard, x, y, cell);
	return freeThrees < 2 || !captures.empty();
}

bool AI::moveWinsImmediately(const GameState &state, std::size_t x, std::size_t y, Board::Cell cell, std::size_t captures)
{
	Board testBoard = state.board;
	std::vector<Rules::Position> moveCaptures;
	std::vector<Rules::Position> winningLine;

	if (!isLegalMove(state.board, x, y, cell))
		return false;
	testBoard.setCell(x, y, cell);
	moveCaptures = Rules::findCaptures(testBoard, x, y, cell);
	for (std::size_t i = 0; i < moveCaptures.size(); ++i)
		testBoard.setCell(moveCaptures[i].x, moveCaptures[i].y, Board::Empty);
	if (captures + moveCaptures.size() >= 10)
		return true;
	winningLine = Rules::findWinningLine(testBoard, x, y, cell);
	return !winningLine.empty() && !Rules::canOpponentCaptureLine(testBoard, winningLine, cell);
}

bool AI::moveCapturesPendingLine(const GameState &state, std::size_t x, std::size_t y)
{
	Board testBoard = state.board;
	std::vector<Rules::Position> captures;

	if (!state.hasPendingLine || !isLegalMove(state.board, x, y, state.aiCell))
		return false;
	testBoard.setCell(x, y, state.aiCell);
	captures = Rules::findCaptures(testBoard, x, y, state.aiCell);
	return Rules::capturesLine(captures, state.pendingLine);
}

bool AI::hasNeighbor(const Board &board, std::size_t x, std::size_t y)
{
	for (int dy = -1; dy <= 1; ++dy)
	{
		for (int dx = -1; dx <= 1; ++dx)
		{
			const int nx = static_cast<int>(x) + dx;
			const int ny = static_cast<int>(y) + dy;

			if ((dx != 0 || dy != 0) && nx >= 0 && ny >= 0
				&& nx < static_cast<int>(Board::Size)
				&& ny < static_cast<int>(Board::Size)
				&& !board.isEmpty(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny)))
				return true;
		}
	}
	return false;
}

AI::Move AI::makeMove(std::size_t x, std::size_t y)
{
	Move move;

	move.x = x;
	move.y = y;
	move.found = true;
	return move;
}

AI::Move AI::noMove()
{
	Move move;

	move.x = 0;
	move.y = 0;
	move.found = false;
	return move;
}
