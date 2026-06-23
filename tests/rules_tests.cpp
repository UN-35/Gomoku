#include "Board.hpp"
#include "Rules.hpp"

#include <cstddef>
#include <iostream>
#include <vector>

static bool expectWin(const char *name, const Board &board, std::size_t x, std::size_t y)
{
	if (!Rules::hasWon(board, x, y, Board::Black))
	{
		std::cerr << name << " failed\n";
		return false;
	}
	return true;
}

static bool testHorizontal()
{
	Board board;

	for (std::size_t x = 3; x < 8; ++x)
		board.setCell(x, 5, Board::Black);
	return expectWin("horizontal", board, 7, 5);
}

static bool testVertical()
{
	Board board;

	for (std::size_t y = 2; y < 7; ++y)
		board.setCell(8, y, Board::Black);
	return expectWin("vertical", board, 8, 6);
}

static bool testDiagonalDownRight()
{
	Board board;

	for (std::size_t i = 0; i < 5; ++i)
		board.setCell(4 + i, 6 + i, Board::Black);
	return expectWin("diagonal down-right", board, 8, 10);
}

static bool testDiagonalUpRight()
{
	Board board;

	for (std::size_t i = 0; i < 5; ++i)
		board.setCell(4 + i, 10 - i, Board::Black);
	return expectWin("diagonal up-right", board, 8, 6);
}

static bool testSixStones()
{
	Board board;

	for (std::size_t x = 1; x < 7; ++x)
		board.setCell(x, 12, Board::Black);
	return expectWin("six stones", board, 6, 12);
}

static bool expectCaptureCount(const char *name, const Board &board, std::size_t x, std::size_t y, std::size_t expected)
{
	const std::vector<Rules::Position> captures = Rules::findCaptures(board, x, y, Board::Black);

	if (captures.size() != expected)
	{
		std::cerr << name << " failed: expected " << expected
			<< " captures, got " << captures.size() << "\n";
		return false;
	}
	return true;
}

static bool testExactTwoCapture()
{
	Board board;

	board.setCell(0, 3, Board::Black);
	board.setCell(1, 3, Board::White);
	board.setCell(2, 3, Board::White);
	board.setCell(3, 3, Board::Black);
	return expectCaptureCount("exact two capture", board, 3, 3, 2);
}

static bool testNoSingleCapture()
{
	Board board;

	board.setCell(0, 3, Board::Black);
	board.setCell(1, 3, Board::White);
	board.setCell(2, 3, Board::Black);
	return expectCaptureCount("no single capture", board, 2, 3, 0);
}

static bool testNoThreeCapture()
{
	Board board;

	board.setCell(0, 3, Board::Black);
	board.setCell(1, 3, Board::White);
	board.setCell(2, 3, Board::White);
	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	return expectCaptureCount("no three capture", board, 4, 3, 0);
}

static bool testDiagonalCapture()
{
	Board board;

	board.setCell(2, 2, Board::Black);
	board.setCell(3, 3, Board::White);
	board.setCell(4, 4, Board::White);
	board.setCell(5, 5, Board::Black);
	return expectCaptureCount("diagonal capture", board, 5, 5, 2);
}

static bool testTwoDirectionCapture()
{
	Board board;

	board.setCell(5, 5, Board::Black);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(8, 5, Board::Black);
	board.setCell(5, 6, Board::White);
	board.setCell(5, 7, Board::White);
	board.setCell(5, 8, Board::Black);
	return expectCaptureCount("two direction capture", board, 5, 5, 4);
}

static bool testWinningLineReturned()
{
	Board board;
	std::vector<Rules::Position> line;

	for (std::size_t x = 3; x < 9; ++x)
		board.setCell(x, 5, Board::Black);
	line = Rules::findWinningLine(board, 8, 5, Board::Black);
	if (line.size() != 6 || line[0].x != 3 || line[5].x != 8)
	{
		std::cerr << "winning line returned failed\n";
		return false;
	}
	return true;
}

static bool testOpponentCanCaptureLine()
{
	Board board;
	std::vector<Rules::Position> line;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	line.push_back(Rules::Position{4, 3});
	line.push_back(Rules::Position{5, 3});
	if (!Rules::canOpponentCaptureLine(board, line, Board::Black))
	{
		std::cerr << "opponent can capture line failed\n";
		return false;
	}
	return true;
}

static bool testOpponentCannotCaptureSolidFive()
{
	Board board;
	std::vector<Rules::Position> line;

	for (std::size_t x = 3; x < 8; ++x)
		board.setCell(x, 5, Board::Black);
	line = Rules::findWinningLine(board, 7, 5, Board::Black);
	if (Rules::canOpponentCaptureLine(board, line, Board::Black))
	{
		std::cerr << "opponent cannot capture solid five failed\n";
		return false;
	}
	return true;
}

static bool testDoubleThreeDetected()
{
	Board board;

	board.setCell(4, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	board.setCell(5, 5, Board::Black);
	if (Rules::countFreeThrees(board, 5, 5, Board::Black) != 2
		|| !Rules::isDoubleThree(board, 5, 5, Board::Black))
	{
		std::cerr << "double-three detected failed\n";
		return false;
	}
	return true;
}

static bool testSingleFreeThreeAllowed()
{
	Board board;

	board.setCell(4, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(5, 5, Board::Black);
	if (Rules::countFreeThrees(board, 5, 5, Board::Black) != 1
		|| Rules::isDoubleThree(board, 5, 5, Board::Black))
	{
		std::cerr << "single free-three allowed failed\n";
		return false;
	}
	return true;
}

static bool testDoubleThreeWithCaptureException()
{
	Board board;
	std::vector<Rules::Position> captures;

	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	board.setCell(4, 4, Board::Black);
	board.setCell(6, 6, Board::Black);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(8, 5, Board::Black);
	board.setCell(5, 5, Board::Black);
	captures = Rules::findCaptures(board, 5, 5, Board::Black);
	if (!Rules::isDoubleThree(board, 5, 5, Board::Black) || captures.size() != 2)
	{
		std::cerr << "double-three capture exception failed\n";
		return false;
	}
	return true;
}

int main()
{
	if (!testHorizontal()
		|| !testVertical()
		|| !testDiagonalDownRight()
		|| !testDiagonalUpRight()
		|| !testSixStones()
		|| !testExactTwoCapture()
		|| !testNoSingleCapture()
		|| !testNoThreeCapture()
		|| !testDiagonalCapture()
		|| !testTwoDirectionCapture()
		|| !testWinningLineReturned()
		|| !testOpponentCanCaptureLine()
		|| !testOpponentCannotCaptureSolidFive()
		|| !testDoubleThreeDetected()
		|| !testSingleFreeThreeAllowed()
		|| !testDoubleThreeWithCaptureException())
		return 1;
	std::cout << "Rules tests passed\n";
	return 0;
}
