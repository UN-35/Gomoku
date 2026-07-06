#include "AI.hpp"
#include "Board.hpp"
#include "Evaluator.hpp"
#include "Rules.hpp"
#include "Zobrist.hpp"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstring>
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

static bool testAISafeDefaults()
{
	if (AI::getTimeLimitMs() != 450
		|| AI::getMaxDepth() != 8
		|| AI::getRootCandidateLimit() != 20
		|| AI::getSearchCandidateLimit() != 10
		|| AI::isValidationEnabled()
		|| AI::isDebugEnabled())
	{
		std::cerr << "AI safe defaults failed: time=" << AI::getTimeLimitMs()
			<< " maxDepth=" << AI::getMaxDepth()
			<< " rootLimit=" << AI::getRootCandidateLimit()
			<< " searchLimit=" << AI::getSearchCandidateLimit()
			<< " validation=" << AI::isValidationEnabled()
			<< " debug=" << AI::isDebugEnabled() << "\n";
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

static bool testNoFalseWinWithFour()
{
	Board board;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 9, Board::Black);
	if (Rules::hasWon(board, 7, 9, Board::Black)
		|| !Rules::findWinningLine(board, 7, 9, Board::Black).empty())
	{
		std::cerr << "no false win with four failed\n";
		return false;
	}
	return true;
}

static bool testBlockedFiveStillCounts()
{
	Board board;
	std::vector<Rules::Position> line;

	board.setCell(2, 8, Board::White);
	for (std::size_t x = 3; x < 8; ++x)
		board.setCell(x, 8, Board::Black);
	board.setCell(8, 8, Board::White);
	line = Rules::findWinningLine(board, 7, 8, Board::Black);
	if (!Rules::hasWon(board, 7, 8, Board::Black) || line.size() != 5
		|| Rules::canOpponentCaptureLine(board, line, Board::Black))
	{
		std::cerr << "blocked five still counts failed\n";
		return false;
	}
	return true;
}

static bool isRuleLegalMove(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	if (!board.isEmpty(x, y) || !testBoard.setCell(x, y, cell))
		return false;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, cell);
	captures = Rules::findCaptures(testBoard, x, y, cell);
	return freeThrees < 2 || !captures.empty();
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

static bool testHorizontalCaptureBothDirections()
{
	Board leftPlaced;
	Board rightPlaced;

	leftPlaced.setCell(0, 3, Board::Black);
	leftPlaced.setCell(1, 3, Board::White);
	leftPlaced.setCell(2, 3, Board::White);
	leftPlaced.setCell(3, 3, Board::Black);
	rightPlaced.setCell(0, 4, Board::Black);
	rightPlaced.setCell(1, 4, Board::White);
	rightPlaced.setCell(2, 4, Board::White);
	rightPlaced.setCell(3, 4, Board::Black);
	return expectCaptureCount("horizontal capture right", leftPlaced, 0, 3, 2)
		&& expectCaptureCount("horizontal capture left", rightPlaced, 3, 4, 2);
}

static bool testVerticalCaptureBothDirections()
{
	Board topPlaced;
	Board bottomPlaced;

	topPlaced.setCell(5, 0, Board::Black);
	topPlaced.setCell(5, 1, Board::White);
	topPlaced.setCell(5, 2, Board::White);
	topPlaced.setCell(5, 3, Board::Black);
	bottomPlaced.setCell(6, 0, Board::Black);
	bottomPlaced.setCell(6, 1, Board::White);
	bottomPlaced.setCell(6, 2, Board::White);
	bottomPlaced.setCell(6, 3, Board::Black);
	return expectCaptureCount("vertical capture down", topPlaced, 5, 0, 2)
		&& expectCaptureCount("vertical capture up", bottomPlaced, 6, 3, 2);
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

static bool testAntiDiagonalCapture()
{
	Board board;

	board.setCell(2, 5, Board::Black);
	board.setCell(3, 4, Board::White);
	board.setCell(4, 3, Board::White);
	board.setCell(5, 2, Board::Black);
	return expectCaptureCount("anti-diagonal capture", board, 5, 2, 2);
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

static bool testMoveIntoCaptureDoesNotSelfCapture()
{
	Board board;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	return expectCaptureCount("move into capture does not self-capture", board, 4, 3, 0);
}

static bool testCaptureWinAtTenReference()
{
	Board board;
	std::vector<Rules::Position> captures;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	captures = Rules::findCaptures(board, 6, 3, Board::White);
	if (captures.size() != 2 || 8 + captures.size() < 10)
	{
		std::cerr << "capture win at ten reference failed\n";
		return false;
	}
	return true;
}

static bool testCaptureCountsResetReference()
{
	Board board;
	std::size_t blackCaptures = 8;
	std::size_t whiteCaptures = 2;

	board.setCell(9, 9, Board::Black);
	board.clear();
	blackCaptures = 0;
	whiteCaptures = 0;
	if (blackCaptures != 0 || whiteCaptures != 0 || !board.isEmpty(9, 9))
	{
		std::cerr << "capture counts reset reference failed\n";
		return false;
	}
	return true;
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

static bool testUnbreakableFiveWinsImmediatelyReference()
{
	Board board;
	std::vector<Rules::Position> line;

	for (std::size_t x = 5; x < 10; ++x)
		board.setCell(x, 6, Board::Black);
	line = Rules::findWinningLine(board, 9, 6, Board::Black);
	if (line.empty() || Rules::canOpponentCaptureLine(board, line, Board::Black))
	{
		std::cerr << "unbreakable five wins immediately reference failed\n";
		return false;
	}
	return true;
}

static bool testCapturableFiveCreatesPendingReference()
{
	Board board;
	std::vector<Rules::Position> line;

	for (std::size_t x = 4; x < 9; ++x)
		board.setCell(x, 5, Board::Black);
	board.setCell(6, 4, Board::White);
	board.setCell(6, 6, Board::Black);
	line = Rules::findWinningLine(board, 8, 5, Board::Black);
	if (line.empty() || !Rules::canOpponentCaptureLine(board, line, Board::Black))
	{
		std::cerr << "capturable five creates pending reference failed\n";
		return false;
	}
	return true;
}

static bool testPendingOpponentCaptureClearsReference()
{
	Board board;
	std::vector<Rules::Position> pendingLine;
	std::vector<Rules::Position> captures;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	captures = Rules::findCaptures(board, 6, 3, Board::White);
	if (captures.size() != 2 || !Rules::capturesLine(captures, pendingLine))
	{
		std::cerr << "pending opponent capture clears reference failed\n";
		return false;
	}
	return true;
}

static bool testPendingOpponentIgnoresOriginalWinsReference()
{
	Board board;
	std::vector<Rules::Position> pendingLine;
	std::vector<Rules::Position> captures;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(12, 12, Board::White);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	captures = Rules::findCaptures(board, 12, 12, Board::White);
	if (Rules::capturesLine(captures, pendingLine))
	{
		std::cerr << "pending opponent ignores original wins reference failed\n";
		return false;
	}
	return true;
}

static bool testUnrelatedCaptureDoesNotClearPendingReference()
{
	Board board;
	std::vector<Rules::Position> pendingLine;
	std::vector<Rules::Position> captures;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	board.setCell(10, 10, Board::White);
	board.setCell(11, 10, Board::Black);
	board.setCell(12, 10, Board::Black);
	board.setCell(13, 10, Board::White);
	captures = Rules::findCaptures(board, 13, 10, Board::White);
	if (captures.size() != 2 || Rules::capturesLine(captures, pendingLine))
	{
		std::cerr << "unrelated capture does not clear pending reference failed\n";
		return false;
	}
	return true;
}

static bool testCaptureWinDuringPendingDefenseReference()
{
	Board board;
	std::vector<Rules::Position> pendingLine;
	std::vector<Rules::Position> captures;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	captures = Rules::findCaptures(board, 6, 3, Board::White);
	if (captures.size() != 2 || !Rules::capturesLine(captures, pendingLine)
		|| 8 + captures.size() < 10)
	{
		std::cerr << "capture win during pending defense reference failed\n";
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

static bool testLegalNormalMoveDoubleThreeRule()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	if (!isRuleLegalMove(board, 8, 8, Board::Black))
	{
		std::cerr << "legal normal move double-three rule failed\n";
		return false;
	}
	return true;
}

static bool testBlockedThreeDoesNotCountFreeThree()
{
	Board board;

	board.setCell(3, 5, Board::White);
	board.setCell(4, 5, Board::Black);
	board.setCell(5, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	if (Rules::countFreeThrees(board, 5, 5, Board::Black) != 0)
	{
		std::cerr << "blocked three does not count free-three failed\n";
		return false;
	}
	return true;
}

static bool testBoardEdgeBlocksFreeThree()
{
	Board board;

	board.setCell(0, 4, Board::Black);
	board.setCell(1, 4, Board::Black);
	board.setCell(2, 4, Board::Black);
	if (Rules::countFreeThrees(board, 1, 4, Board::Black) != 0)
	{
		std::cerr << "board edge blocks free-three failed\n";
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

static bool testAICenterCandidateOnEmptyBoard()
{
	Board board;
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::Move> candidates = AI::generateCandidateMoves(state, Board::White);

	if (candidates.size() != 1 || candidates[0].x != Board::Size / 2 || candidates[0].y != Board::Size / 2)
	{
		std::cerr << "AI center candidate on empty board failed\n";
		return false;
	}
	return true;
}

static bool testAIBlocksImmediateWin()
{
	Board board;
	AI::Move move;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	if (!move.found || move.y != 5 || (move.x != 2 && move.x != 7))
	{
		std::cerr << "AI blocks immediate win failed\n";
		return false;
	}
	return true;
}

static bool testAIIterativeSearchReturnsMove()
{
	Board board;
	AI::Move move;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (!move.found || !board.isEmpty(move.x, move.y))
	{
		std::cerr << "AI iterative search returns move failed\n";
		return false;
	}
	return true;
}

static bool hasScoredMove(const std::vector<AI::ScoredMove> &moves, std::size_t x, std::size_t y)
{
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		if (moves[i].x == x && moves[i].y == y)
			return true;
	}
	return false;
}

static bool hasCandidateMove(const std::vector<AI::Move> &moves, std::size_t x, std::size_t y)
{
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		if (moves[i].x == x && moves[i].y == y)
			return true;
	}
	return false;
}

static bool testAIChoosesImmediateWin()
{
	Board board;
	AI::Move move;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	if (!move.found || move.y != 5 || (move.x != 2 && move.x != 7))
	{
		std::cerr << "AI chooses immediate win failed\n";
		return false;
	}
	return true;
}

static bool testAIBlocksOpponentOpenFour()
{
	Board board;

	board.setCell(4, 5, Board::Black);
	board.setCell(5, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(10, 10, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 5);

	if (moves.empty() || moves[0].y != 5 || (moves[0].x != 3 && moves[0].x != 7))
	{
		std::cerr << "AI blocks opponent open four failed\n";
		return false;
	}
	return true;
}

static bool testAIPrefersCaptureWin()
{
	Board board;
	AI::Move move;

	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		8,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	if (!move.found || move.x != 3 || move.y != 3)
	{
		std::cerr << "AI prefers capture win failed\n";
		return false;
	}
	return true;
}

static bool testAITacticalMapImmediateWinCandidate()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 2);

	if (moves.empty() || moves[0].y != 5 || (moves[0].x != 2 && moves[0].x != 7))
	{
		std::cerr << "AI tactical map immediate win candidate failed\n";
		return false;
	}
	return true;
}

static bool testAITacticalMapImmediateBlockCandidate()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::Black);
	board.setCell(10, 10, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 2);

	if (moves.empty() || moves[0].y != 5 || (moves[0].x != 2 && moves[0].x != 7))
	{
		std::cerr << "AI tactical map immediate block candidate failed\n";
		return false;
	}
	return true;
}

static bool testAITacticalMapCaptureWinCandidate()
{
	Board board;

	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		8,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 2);

	if (moves.empty() || moves[0].x != 3 || moves[0].y != 3)
	{
		std::cerr << "AI tactical map capture win candidate failed\n";
		return false;
	}
	return true;
}

static bool testAITacticalMapOpenFourBlockCandidate()
{
	Board board;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 6, Board::Black);
	board.setCell(10, 10, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 2);

	if (moves.empty() || moves[0].y != 6 || (moves[0].x != 3 && moves[0].x != 8))
	{
		std::cerr << "AI tactical map open-four block candidate failed\n";
		return false;
	}
	return true;
}

static bool testAIFiltersIllegalDoubleThree()
{
	Board board;

	board.setCell(4, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	const AI::GameState state = {
		board,
		Board::Black,
		Board::White,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::Move> moves = AI::generateCandidateMoves(state, Board::Black);

	if (hasCandidateMove(moves, 5, 5))
	{
		std::cerr << "AI filters illegal double-three failed\n";
		return false;
	}
	return true;
}

static bool testAIAllowsDoubleThreeByCapture()
{
	Board board;

	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	board.setCell(4, 4, Board::Black);
	board.setCell(6, 6, Board::Black);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(8, 5, Board::Black);
	const AI::GameState state = {
		board,
		Board::Black,
		Board::White,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::Move> moves = AI::generateCandidateMoves(state, Board::Black);

	if (!hasCandidateMove(moves, 5, 5))
	{
		std::cerr << "AI allows double-three by capture failed\n";
		return false;
	}
	return true;
}

static bool testAINeverSuggestsIllegalDoubleThree()
{
	Board board;
	AI::Move move;

	board.setCell(4, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	board.setCell(10, 10, Board::White);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::Black,
		Board::White,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (move.found
		&& ((move.x == 5 && move.y == 5)
			|| !isRuleLegalMove(board, move.x, move.y, Board::Black)))
	{
		std::cerr << "AI never suggests illegal double-three failed\n";
		return false;
	}
	return true;
}

static bool testAIReturnsLegalMoveRegression()
{
	Board board;
	AI::Move move;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	board.setCell(8, 10, Board::Black);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| !isRuleLegalMove(board, move.x, move.y, Board::White))
	{
		std::cerr << "AI returns legal move regression failed\n";
		return false;
	}
	return true;
}

static bool testAIHandlesFullBoardGracefully()
{
	Board board;
	AI::Move move;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
			board.setCell(x, y, (x + y) % 2 == 0 ? Board::Black : Board::White);
	}
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (move.found)
	{
		std::cerr << "AI handles full board gracefully failed\n";
		return false;
	}
	return true;
}

static bool testAIHandlesNearFullBoardGracefully()
{
	Board board;
	AI::Move move;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (x != 18 || y != 18)
				board.setCell(x, y, (x + y) % 2 == 0 ? Board::Black : Board::White);
		}
	}
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (move.found && (!board.isEmpty(move.x, move.y)
		|| !isRuleLegalMove(board, move.x, move.y, Board::White)))
	{
		std::cerr << "AI handles near-full board gracefully failed\n";
		return false;
	}
	if (!move.found && isRuleLegalMove(board, 18, 18, Board::White))
	{
		std::cerr << "AI missed legal near-full board move\n";
		return false;
	}
	return true;
}

static bool testAIRespectsPendingCaptureObligation()
{
	Board board;
	std::vector<Rules::Position> pendingLine;
	AI::Move move;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		true,
		pendingLine
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (!move.found || move.x != 6 || move.y != 3)
	{
		std::cerr << "AI respects pending capture obligation failed\n";
		return false;
	}
	return true;
}

static bool testAISuggestionUsesSameLegalityPath()
{
	Board board;
	AI::Move move;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(8, 9, Board::Black);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::Black,
		Board::White,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| !isRuleLegalMove(board, move.x, move.y, Board::Black))
	{
		std::cerr << "AI suggestion same legality path failed\n";
		return false;
	}
	return true;
}

static bool testAILimitedCandidatesKeepCenter()
{
	Board board;
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 1);

	if (moves.size() != 1 || moves[0].x != Board::Size / 2 || moves[0].y != Board::Size / 2)
	{
		std::cerr << "AI limited candidates keep center failed\n";
		return false;
	}
	return true;
}

static bool testAILimitPreservesWinningMove()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 1);

	if (!hasScoredMove(moves, 2, 5) && !hasScoredMove(moves, 7, 5))
	{
		std::cerr << "AI limit preserves winning move failed\n";
		return false;
	}
	return true;
}

static bool testAILimitPreservesBlockingMove()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::Black);
	board.setCell(10, 10, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 1);

	if (!hasScoredMove(moves, 2, 5) && !hasScoredMove(moves, 7, 5))
	{
		std::cerr << "AI limit preserves blocking move failed\n";
		return false;
	}
	return true;
}

static bool testAILimitCapsNonUrgentCandidates()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(7, 8, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const std::vector<AI::ScoredMove> moves = AI::orderAndLimitCandidates(state, Board::White, 5);

	if (moves.size() > 5)
	{
		std::cerr << "AI limit caps non-urgent candidates failed\n";
		return false;
	}
	return true;
}

static bool testAIReturnsNearConfiguredBudget()
{
	Board board;
	AI::Move move;
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(7, 8, Board::Black);
	board.setCell(11, 8, Board::White);
	board.setCell(8, 11, Board::Black);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(80);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	const long long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	AI::setTimeLimitMs(450);
	std::cout << "AI 80ms budget test elapsed=" << elapsedMs << "ms\n";
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| elapsedMs > 160)
	{
		std::cerr << "AI returns near configured budget failed: elapsed="
			<< elapsedMs << "ms\n";
		return false;
	}
	return true;
}

static bool testAISmallBudgetReturnsLegalFallback()
{
	Board board;
	AI::Move move;
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(8, 8, Board::Black);
	board.setCell(11, 11, Board::White);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(20);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	const long long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	AI::setTimeLimitMs(450);
	std::cout << "AI 20ms fallback test elapsed=" << elapsedMs << "ms\n";
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| elapsedMs > 120)
	{
		std::cerr << "AI small budget fallback failed: elapsed="
			<< elapsedMs << "ms\n";
		return false;
	}
	return true;
}

static bool testAIImmediateWinFastPath()
{
	Board board;
	AI::Move move;
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	AI::setTimeLimitMs(20);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	const long long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	AI::setTimeLimitMs(450);
	std::cout << "AI immediate win fast path elapsed=" << elapsedMs << "ms\n";
	if (!move.found || move.y != 5 || (move.x != 2 && move.x != 7))
	{
		std::cerr << "AI immediate win fast path failed\n";
		return false;
	}
	return true;
}

static bool testAIImmediateBlockFastPath()
{
	Board board;
	AI::Move move;
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::Black);
	board.setCell(10, 10, Board::White);
	AI::setTimeLimitMs(20);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	const long long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	AI::setTimeLimitMs(450);
	std::cout << "AI immediate block fast path elapsed=" << elapsedMs << "ms\n";
	if (!move.found || move.y != 5 || (move.x != 2 && move.x != 7))
	{
		std::cerr << "AI immediate block fast path failed\n";
		return false;
	}
	return true;
}

static bool testAIUrgentBlockSurvivesRawPrefilter()
{
	Board board;
	AI::Move move;

	for (std::size_t x = 1; x < 5; ++x)
		board.setCell(x, 2, Board::Black);
	board.setCell(8, 8, Board::Black);
	board.setCell(10, 8, Board::White);
	board.setCell(12, 8, Board::Black);
	board.setCell(9, 10, Board::White);
	board.setCell(11, 10, Board::Black);
	board.setCell(13, 10, Board::White);
	board.setCell(8, 12, Board::White);
	board.setCell(10, 12, Board::Black);
	board.setCell(12, 12, Board::White);
	board.setCell(14, 12, Board::Black);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!move.found || move.y != 2 || (move.x != 0 && move.x != 5))
	{
		std::cerr << "AI urgent block survives raw prefilter failed\n";
		return false;
	}
	return true;
}

static bool testAIUrgentWinSurvivesCrowdedProfile()
{
	Board board;
	AI::Move move;

	for (std::size_t x = 1; x < 5; ++x)
		board.setCell(x, 2, Board::White);
	for (std::size_t y = 6; y < 15; ++y)
	{
		for (std::size_t x = 6; x < 15; ++x)
		{
			if ((x + y) % 4 == 0)
				board.setCell(x, y, Board::Black);
			else if ((x * 2 + y) % 5 == 0)
				board.setCell(x, y, Board::White);
		}
	}
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	if (!move.found || move.y != 2 || (move.x != 0 && move.x != 5))
	{
		std::cerr << "AI urgent win survives crowded profile failed\n";
		return false;
	}
	return true;
}

static bool testAIPrefilterReducesExpensiveChecks()
{
	Board board;
	AI::Move move;

	board.setCell(3, 3, Board::Black);
	board.setCell(15, 3, Board::White);
	board.setCell(3, 15, Board::Black);
	board.setCell(15, 15, Board::White);
	board.setCell(9, 3, Board::Black);
	board.setCell(3, 9, Board::White);
	board.setCell(9, 15, Board::Black);
	board.setCell(15, 9, Board::White);
	board.setCell(6, 6, Board::Black);
	board.setCell(12, 6, Board::White);
	board.setCell(6, 12, Board::Black);
	board.setCell(12, 12, Board::White);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| AI::getLastRawCandidatesGenerated() <= AI::getLastRawCandidatesKept()
		|| AI::getLastExpensiveLegalityChecks() >= AI::getLastRawCandidatesGenerated()
		|| AI::getLastDoubleThreeChecks() != AI::getLastExpensiveLegalityChecks())
	{
		std::cerr << "AI prefilter reduces expensive checks failed: raw="
			<< AI::getLastRawCandidatesGenerated()
			<< " kept=" << AI::getLastRawCandidatesKept()
			<< " legal=" << AI::getLastExpensiveLegalityChecks()
			<< " double-three=" << AI::getLastDoubleThreeChecks()
			<< " move=(" << move.x << "," << move.y << ")\n";
		return false;
	}
	return true;
}

static bool testAIApplyUndoNormalMoveRestores()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugApplyUndoRestores(state, AI::Move{8, 8, true}))
	{
		std::cerr << "AI apply/undo normal move restores failed\n";
		return false;
	}
	return true;
}

static bool testAIApplyUndoCaptureRestores()
{
	Board board;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI apply/undo capture restores failed\n";
		return false;
	}
	return true;
}

static bool testAIApplyUndoCaptureWinRestores()
{
	Board board;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		8,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI apply/undo capture win restores failed\n";
		return false;
	}
	return true;
}

static bool testAIApplyUndoAlignmentWinRestores()
{
	Board board;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 4, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugApplyUndoRestores(state, AI::Move{8, 4, true}))
	{
		std::cerr << "AI apply/undo alignment win restores failed\n";
		return false;
	}
	return true;
}

static bool testAIApplyUndoPendingLineRestores()
{
	Board board;
	std::vector<Rules::Position> pendingLine;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		true,
		pendingLine
	};
	if (!AI::debugApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI apply/undo pending line restores failed\n";
		return false;
	}
	return true;
}

static bool testAIHashNormalMoveRestores()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugHashApplyUndoRestores(state, AI::Move{8, 8, true}))
	{
		std::cerr << "AI hash normal move restores failed\n";
		return false;
	}
	return true;
}

static bool testAIHashCaptureRestores()
{
	Board board;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugHashApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI hash capture restores failed\n";
		return false;
	}
	return true;
}

static bool testAIHashPendingLineRestores()
{
	Board board;
	std::vector<Rules::Position> pendingLine;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	pendingLine.push_back(Rules::Position{4, 3});
	pendingLine.push_back(Rules::Position{5, 3});
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		true,
		pendingLine
	};
	if (!AI::debugHashApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI hash pending line restores failed\n";
		return false;
	}
	return true;
}

static bool testAICachedLegalMatchesUncached()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugCachedLegalMatches(state, AI::Move{8, 8, true}))
	{
		std::cerr << "AI cached legal matches uncached failed\n";
		return false;
	}
	return true;
}

static bool testAICachedIllegalDoubleThreeRemainsIllegal()
{
	Board board;

	board.setCell(4, 5, Board::Black);
	board.setCell(6, 5, Board::Black);
	board.setCell(5, 4, Board::Black);
	board.setCell(5, 6, Board::Black);
	const AI::GameState state = {
		board,
		Board::Black,
		Board::White,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugCachedLegalMatches(state, AI::Move{5, 5, true}))
	{
		std::cerr << "AI cached illegal double-three mismatch failed\n";
		return false;
	}
	const std::vector<AI::Move> moves = AI::generateCandidateMoves(state, Board::Black);
	if (hasCandidateMove(moves, 5, 5))
	{
		std::cerr << "AI cached illegal double-three remains illegal failed\n";
		return false;
	}
	return true;
}

static bool testAICachedCaptureMoveStillApplies()
{
	Board board;

	board.setCell(3, 3, Board::White);
	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (!AI::debugCachedLegalMatches(state, AI::Move{6, 3, true})
		|| !AI::debugApplyUndoRestores(state, AI::Move{6, 3, true}))
	{
		std::cerr << "AI cached capture move still applies failed\n";
		return false;
	}
	return true;
}

static bool testAIFastEvaluatorOwnOpenFourPositive()
{
	Board board;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 6, Board::White);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (AI::debugEvaluatePosition(state) <= 0)
	{
		std::cerr << "AI fast evaluator own open four positive failed\n";
		return false;
	}
	return true;
}

static bool testAIFastEvaluatorOpponentOpenFourNegative()
{
	Board board;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 6, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (AI::debugEvaluatePosition(state) >= 0)
	{
		std::cerr << "AI fast evaluator opponent open four negative failed\n";
		return false;
	}
	return true;
}

static bool testAIFastEvaluatorFiveBeatsOpenFour()
{
	Board openFourBoard;
	Board fiveBoard;

	for (std::size_t x = 4; x < 8; ++x)
		openFourBoard.setCell(x, 6, Board::White);
	for (std::size_t x = 4; x < 9; ++x)
		fiveBoard.setCell(x, 6, Board::White);
	const AI::GameState openFourState = {
		openFourBoard,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const AI::GameState fiveState = {
		fiveBoard,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (AI::debugEvaluatePosition(fiveState) <= AI::debugEvaluatePosition(openFourState) + 500000)
	{
		std::cerr << "AI fast evaluator five beats open four failed\n";
		return false;
	}
	return true;
}

static bool testAIFastEvaluatorCaptureAdvantage()
{
	Board board;
	const AI::GameState evenState = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const AI::GameState captureState = {
		board,
		Board::White,
		Board::Black,
		4,
		0,
		false,
		std::vector<Rules::Position>()
	};
	if (AI::debugEvaluatePosition(captureState) <= AI::debugEvaluatePosition(evenState))
	{
		std::cerr << "AI fast evaluator capture advantage failed\n";
		return false;
	}
	return true;
}

static bool testAIFastEvaluatorCachedConsistent()
{
	Board board;

	board.setCell(4, 4, Board::White);
	board.setCell(5, 4, Board::White);
	board.setCell(7, 4, Board::White);
	board.setCell(10, 10, Board::Black);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		2,
		0,
		false,
		std::vector<Rules::Position>()
	};
	const int first = AI::debugEvaluatePosition(state);
	const int second = AI::debugEvaluatePosition(state);

	if (first != second)
	{
		std::cerr << "AI fast evaluator cached consistent failed\n";
		return false;
	}
	return true;
}

static bool testAIForcingExtensionCreatesOpenFour()
{
	Board board;
	AI::Move move;

	board.setCell(5, 5, Board::White);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!move.found || move.y != 5 || (move.x != 4 && move.x != 8)
		|| std::strcmp(AI::getLastPositionClass(), "tactical") != 0
		|| AI::getLastExtensionsUsed() == 0
		|| AI::getLastMaxEffectiveDepth() < 2)
	{
		std::cerr << "AI forcing extension creates open four failed: move=("
			<< move.x << "," << move.y << ") extensions="
			<< AI::getLastExtensionsUsed() << " effective-depth="
			<< AI::getLastMaxEffectiveDepth() << "\n";
		return false;
	}
	return true;
}

static bool testAIQuietEarlyPositionKeepsDepth()
{
	Board board;
	AI::Move move;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	board.setCell(8, 10, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(9, 11, Board::Black);
	AI::setMaxDepth(3);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!move.found || !board.isEmpty(move.x, move.y)
		|| std::strcmp(AI::getLastPositionClass(), "quiet") != 0
		|| AI::getLastCompletedDepth() < 3
		|| AI::getLastQuiescenceNodes() != 0)
	{
		std::cerr << "AI quiet early position keeps depth failed: class="
			<< AI::getLastPositionClass() << " depth="
			<< AI::getLastCompletedDepth() << " qnodes="
			<< AI::getLastQuiescenceNodes() << "\n";
		return false;
	}
	return true;
}

static bool testAICaptureWinStillForcing()
{
	Board board;
	AI::Move move;

	board.setCell(4, 3, Board::Black);
	board.setCell(5, 3, Board::Black);
	board.setCell(6, 3, Board::White);
	board.setCell(10, 10, Board::Black);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		8,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!move.found || move.x != 3 || move.y != 3
		|| std::strcmp(AI::getLastPositionClass(), "tactical") != 0)
	{
		std::cerr << "AI capture win still forcing failed\n";
		return false;
	}
	return true;
}

static bool testAIBlocksOpenFourAtLowDepth()
{
	Board board;
	AI::Move move;

	for (std::size_t x = 4; x < 8; ++x)
		board.setCell(x, 6, Board::Black);
	board.setCell(10, 10, Board::White);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!move.found || move.y != 6 || (move.x != 3 && move.x != 8))
	{
		std::cerr << "AI blocks open four at low depth failed\n";
		return false;
	}
	return true;
}

static bool testAIExtensionsRespectTimeout()
{
	Board board;
	AI::Move move;
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();

	board.setCell(5, 5, Board::White);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(9, 9, Board::Black);
	board.setCell(10, 10, Board::White);
	board.setCell(8, 8, Board::Black);
	board.setCell(11, 11, Board::White);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(20);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	move = AI::findBestMove(state);
	const long long elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	AI::setTimeLimitMs(450);
	if (!move.found || !board.isEmpty(move.x, move.y) || elapsedMs > 120)
	{
		std::cerr << "AI extensions respect timeout failed: elapsed="
			<< elapsedMs << "ms\n";
		return false;
	}
	return true;
}

static bool testAIImmediateWinFastPathReason()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	AI::findBestMove(state);
	if (!AI::wasLastFastPathUsed()
		|| std::strcmp(AI::getLastFastPathReason(), "immediate-win") != 0
		|| std::strcmp(AI::getLastStopReason(), "tactical-fast-path") != 0
		|| AI::getLastCompletedDepth() != 0)
	{
		std::cerr << "AI immediate win fast path reason failed\n";
		return false;
	}
	return true;
}

static bool testAIBlockFastPathReason()
{
	Board board;

	for (std::size_t x = 3; x < 7; ++x)
		board.setCell(x, 5, Board::Black);
	board.setCell(10, 10, Board::White);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	AI::findBestMove(state);
	if (!AI::wasLastFastPathUsed()
		|| std::strcmp(AI::getLastFastPathReason(), "block-immediate-win") != 0
		|| std::strcmp(AI::getLastStopReason(), "tactical-fast-path") != 0
		|| AI::getLastCompletedDepth() != 0)
	{
		std::cerr << "AI block fast path reason failed\n";
		return false;
	}
	return true;
}

static bool testAINormalSearchStopReason()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	board.setCell(8, 10, Board::Black);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (AI::wasLastFastPathUsed()
		|| AI::getLastCompletedDepth() <= 0
		|| std::strcmp(AI::getLastStopReason(), "maxDepth") != 0)
	{
		std::cerr << "AI normal search stop reason failed: stop="
			<< AI::getLastStopReason() << " depth=" << AI::getLastCompletedDepth() << "\n";
		return false;
	}
	return true;
}

static bool testAITimeoutStopReason()
{
	Board board;

	board.setCell(9, 9, Board::Black);
	board.setCell(10, 9, Board::White);
	board.setCell(8, 10, Board::Black);
	AI::setMaxDepth(8);
	AI::setTimeLimitMs(1);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	AI::findBestMove(state);
	AI::setTimeLimitMs(450);
	if (std::strcmp(AI::getLastStopReason(), "timeout") != 0)
	{
		std::cerr << "AI timeout stop reason failed: stop="
			<< AI::getLastStopReason() << "\n";
		return false;
	}
	return true;
}

static bool testAITacticalEffectiveDepthReporting()
{
	Board board;

	board.setCell(5, 5, Board::White);
	board.setCell(6, 5, Board::White);
	board.setCell(7, 5, Board::White);
	board.setCell(10, 10, Board::Black);
	AI::setMaxDepth(1);
	AI::setTimeLimitMs(450);
	const AI::GameState state = {
		board,
		Board::White,
		Board::Black,
		0,
		0,
		false,
		std::vector<Rules::Position>()
	};
	AI::findBestMove(state);
	AI::setMaxDepth(8);
	if (!AI::wasLastExtensionUsed()
		|| AI::getLastMaxEffectiveDepth() <= static_cast<std::size_t>(AI::getLastCompletedDepth()))
	{
		std::cerr << "AI tactical effective depth reporting failed: completed="
			<< AI::getLastCompletedDepth() << " effective="
			<< AI::getLastMaxEffectiveDepth() << " extensions="
			<< AI::getLastExtensionsUsed() << "\n";
		return false;
	}
	return true;
}

struct RandomState
{
	Board board;
	Board::Cell current;
	std::size_t blackCaptures;
	std::size_t whiteCaptures;
	bool pending;
	Board::Cell pendingWinner;
	std::vector<Rules::Position> pendingLine;
	Board::Cell winner;
};

static std::uint32_t nextRandom(std::uint32_t &seed)
{
	seed = seed * 1664525u + 1013904223u;
	return seed;
}

static bool testOfficialLegalMove(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	if (!board.isEmpty(x, y) || !testBoard.setCell(x, y, cell))
		return false;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, cell);
	captures = Rules::findCaptures(testBoard, x, y, cell);
	return freeThrees < 2 || !captures.empty();
}

static bool testMoveCapturesLine(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell, const std::vector<Rules::Position> &line)
{
	Board testBoard = board;

	if (!testOfficialLegalMove(board, x, y, cell))
		return false;
	testBoard.setCell(x, y, cell);
	return Rules::capturesLine(Rules::findCaptures(testBoard, x, y, cell), line);
}

static bool testHasAnyLegalMove(const Board &board, Board::Cell cell)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (testOfficialLegalMove(board, x, y, cell))
				return true;
		}
	}
	return false;
}

static bool testHasPendingAnswer(const RandomState &state)
{
	if (!state.pending)
		return false;
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (testMoveCapturesLine(state.board, x, y, state.current, state.pendingLine))
				return true;
		}
	}
	return false;
}

static std::vector<AI::Move> testLegalMoves(const Board &board, Board::Cell cell)
{
	std::vector<AI::Move> moves;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (testOfficialLegalMove(board, x, y, cell))
				moves.push_back(AI::Move{x, y, true});
		}
	}
	return moves;
}

static void applyRandomStateMove(RandomState &state, const AI::Move &move)
{
	std::vector<Rules::Position> captures;
	std::vector<Rules::Position> winningLine;

	state.board.setCell(move.x, move.y, state.current);
	captures = Rules::findCaptures(state.board, move.x, move.y, state.current);
	for (std::size_t i = 0; i < captures.size(); ++i)
		state.board.setCell(captures[i].x, captures[i].y, Board::Empty);
	if (state.current == Board::Black)
		state.blackCaptures += captures.size();
	else
		state.whiteCaptures += captures.size();
	if ((state.current == Board::Black ? state.blackCaptures : state.whiteCaptures) >= 10)
	{
		state.winner = state.current;
		return;
	}
	if (state.pending)
	{
		if (Rules::capturesLine(captures, state.pendingLine))
		{
			state.pending = false;
			state.pendingWinner = Board::Empty;
			state.pendingLine.clear();
		}
		else
		{
			state.winner = state.pendingWinner;
			return;
		}
	}
	winningLine = Rules::findWinningLine(state.board, move.x, move.y, state.current);
	if (!winningLine.empty())
	{
		if (Rules::canOpponentCaptureLine(state.board, winningLine, state.current))
		{
			state.pending = true;
			state.pendingWinner = state.current;
			state.pendingLine = winningLine;
		}
		else
		{
			state.winner = state.current;
			return;
		}
	}
	state.current = state.current == Board::Black ? Board::White : Board::Black;
}

static RandomState makeRandomState(std::uint32_t seed, int maxMoves)
{
	RandomState state = {
		Board(),
		Board::Black,
		0,
		0,
		false,
		Board::Empty,
		std::vector<Rules::Position>(),
		Board::Empty
	};

	for (int turn = 0; turn < maxMoves && state.winner == Board::Empty; ++turn)
	{
		const std::vector<AI::Move> moves = testLegalMoves(state.board, state.current);

		if (moves.empty())
			break;
		applyRandomStateMove(state, moves[nextRandom(seed) % moves.size()]);
	}
	return state;
}

static AI::GameState makeAIState(const RandomState &state)
{
	const Board::Cell opponent = state.current == Board::Black ? Board::White : Board::Black;
	const AI::GameState aiState = {
		state.board,
		state.current,
		opponent,
		state.current == Board::Black ? state.blackCaptures : state.whiteCaptures,
		opponent == Board::Black ? state.blackCaptures : state.whiteCaptures,
		state.pending,
		state.pendingLine
	};

	return aiState;
}

static bool testAIRandomApplyUndoStress()
{
	for (int i = 0; i < 32; ++i)
	{
		const RandomState state = makeRandomState(0xC0FFEEu + static_cast<std::uint32_t>(i), 18);
		const std::vector<AI::Move> moves = testLegalMoves(state.board, state.current);

		if (state.winner != Board::Empty || moves.empty())
			continue;
		const AI::GameState aiState = makeAIState(state);
		const AI::Move move = moves[(i * 7) % moves.size()];

		if (!AI::debugApplyUndoRestores(aiState, move)
			|| !AI::debugHashApplyUndoRestores(aiState, move))
		{
			std::cerr << "AI random apply/undo stress failed at iteration " << i << "\n";
			return false;
		}
	}
	return true;
}

static bool testAIRandomSelfCheckValidation()
{
	const int previousDepth = AI::getMaxDepth();
	const long long previousLimit = AI::getTimeLimitMs();

	AI::setValidationEnabled(true);
	AI::setMaxDepth(2);
	AI::setTimeLimitMs(80);
	for (int i = 0; i < 12; ++i)
	{
		const RandomState state = makeRandomState(0xFACE00u + static_cast<std::uint32_t>(i), 8 + (i % 10));
		AI::Move move;

		if (state.winner != Board::Empty)
			continue;
		move = AI::findBestMove(makeAIState(state));
		if (move.found)
		{
			if (!testOfficialLegalMove(state.board, move.x, move.y, state.current))
			{
				std::cerr << "AI random self-check returned illegal move\n";
				AI::setValidationEnabled(false);
				AI::setMaxDepth(previousDepth);
				AI::setTimeLimitMs(previousLimit);
				return false;
			}
			if (testHasPendingAnswer(state)
				&& !testMoveCapturesLine(state.board, move.x, move.y, state.current, state.pendingLine))
			{
				std::cerr << "AI random self-check ignored pending answer\n";
				AI::setValidationEnabled(false);
				AI::setMaxDepth(previousDepth);
				AI::setTimeLimitMs(previousLimit);
				return false;
			}
		}
		else if (testHasAnyLegalMove(state.board, state.current))
		{
			std::cerr << "AI random self-check returned no move on playable board\n";
			AI::setValidationEnabled(false);
			AI::setMaxDepth(previousDepth);
			AI::setTimeLimitMs(previousLimit);
			return false;
		}
	}
	AI::setValidationEnabled(false);
	AI::setMaxDepth(previousDepth);
	AI::setTimeLimitMs(previousLimit);
	return true;
}

static bool testZobristSamePositionSameHash()
{
	Board first;
	Board second;

	first.setCell(4, 4, Board::Black);
	first.setCell(5, 5, Board::White);
	second.setCell(4, 4, Board::Black);
	second.setCell(5, 5, Board::White);
	if (Zobrist::hash(first, Board::Black, 2, 4, false, Board::Empty, std::vector<Rules::Position>())
		!= Zobrist::hash(second, Board::Black, 2, 4, false, Board::Empty, std::vector<Rules::Position>()))
	{
		std::cerr << "Zobrist same position same hash failed\n";
		return false;
	}
	return true;
}

static bool testZobristMoveChangesHash()
{
	Board first;
	Board second;

	first.setCell(4, 4, Board::Black);
	second.setCell(4, 4, Board::Black);
	second.setCell(5, 5, Board::White);
	if (Zobrist::hash(first, Board::Black, 0, 0, false, Board::Empty, std::vector<Rules::Position>())
		== Zobrist::hash(second, Board::Black, 0, 0, false, Board::Empty, std::vector<Rules::Position>()))
	{
		std::cerr << "Zobrist move changes hash failed\n";
		return false;
	}
	return true;
}

static bool testZobristSideToMoveChangesHash()
{
	Board board;

	board.setCell(4, 4, Board::Black);
	if (Zobrist::hash(board, Board::Black, 0, 0, false, Board::Empty, std::vector<Rules::Position>())
		== Zobrist::hash(board, Board::White, 0, 0, false, Board::Empty, std::vector<Rules::Position>()))
	{
		std::cerr << "Zobrist side-to-move changes hash failed\n";
		return false;
	}
	return true;
}

int main()
{
	if (!testAISafeDefaults())
		return 1;
	AI::setDebugEnabled(false);
	if (!testHorizontal()
		|| !testVertical()
		|| !testDiagonalDownRight()
		|| !testDiagonalUpRight()
		|| !testSixStones()
		|| !testNoFalseWinWithFour()
		|| !testBlockedFiveStillCounts()
		|| !testExactTwoCapture()
		|| !testHorizontalCaptureBothDirections()
		|| !testVerticalCaptureBothDirections()
		|| !testNoSingleCapture()
		|| !testNoThreeCapture()
		|| !testDiagonalCapture()
		|| !testAntiDiagonalCapture()
		|| !testTwoDirectionCapture()
		|| !testMoveIntoCaptureDoesNotSelfCapture()
		|| !testCaptureWinAtTenReference()
		|| !testCaptureCountsResetReference()
		|| !testWinningLineReturned()
		|| !testOpponentCanCaptureLine()
		|| !testOpponentCannotCaptureSolidFive()
		|| !testUnbreakableFiveWinsImmediatelyReference()
		|| !testCapturableFiveCreatesPendingReference()
		|| !testPendingOpponentCaptureClearsReference()
		|| !testPendingOpponentIgnoresOriginalWinsReference()
		|| !testUnrelatedCaptureDoesNotClearPendingReference()
		|| !testCaptureWinDuringPendingDefenseReference()
		|| !testDoubleThreeDetected()
		|| !testLegalNormalMoveDoubleThreeRule()
		|| !testBlockedThreeDoesNotCountFreeThree()
		|| !testBoardEdgeBlocksFreeThree()
		|| !testSingleFreeThreeAllowed()
		|| !testDoubleThreeWithCaptureException()
		|| !testAICenterCandidateOnEmptyBoard()
		|| !testAIBlocksImmediateWin()
		|| !testAIIterativeSearchReturnsMove()
		|| !testAIChoosesImmediateWin()
		|| !testAIBlocksOpponentOpenFour()
		|| !testAIPrefersCaptureWin()
		|| !testAITacticalMapImmediateWinCandidate()
		|| !testAITacticalMapImmediateBlockCandidate()
		|| !testAITacticalMapCaptureWinCandidate()
		|| !testAITacticalMapOpenFourBlockCandidate()
		|| !testAIFiltersIllegalDoubleThree()
		|| !testAIAllowsDoubleThreeByCapture()
		|| !testAINeverSuggestsIllegalDoubleThree()
		|| !testAIReturnsLegalMoveRegression()
		|| !testAIHandlesFullBoardGracefully()
		|| !testAIHandlesNearFullBoardGracefully()
		|| !testAIRespectsPendingCaptureObligation()
		|| !testAISuggestionUsesSameLegalityPath()
		|| !testAILimitedCandidatesKeepCenter()
		|| !testAILimitPreservesWinningMove()
		|| !testAILimitPreservesBlockingMove()
		|| !testAILimitCapsNonUrgentCandidates()
		|| !testAIReturnsNearConfiguredBudget()
		|| !testAISmallBudgetReturnsLegalFallback()
		|| !testAIImmediateWinFastPath()
		|| !testAIImmediateBlockFastPath()
		|| !testAIUrgentBlockSurvivesRawPrefilter()
		|| !testAIUrgentWinSurvivesCrowdedProfile()
		|| !testAIPrefilterReducesExpensiveChecks()
		|| !testAIApplyUndoNormalMoveRestores()
		|| !testAIApplyUndoCaptureRestores()
		|| !testAIApplyUndoCaptureWinRestores()
		|| !testAIApplyUndoAlignmentWinRestores()
		|| !testAIApplyUndoPendingLineRestores()
		|| !testAIHashNormalMoveRestores()
		|| !testAIHashCaptureRestores()
		|| !testAIHashPendingLineRestores()
		|| !testAICachedLegalMatchesUncached()
		|| !testAICachedIllegalDoubleThreeRemainsIllegal()
		|| !testAICachedCaptureMoveStillApplies()
		|| !testAIFastEvaluatorOwnOpenFourPositive()
		|| !testAIFastEvaluatorOpponentOpenFourNegative()
		|| !testAIFastEvaluatorFiveBeatsOpenFour()
		|| !testAIFastEvaluatorCaptureAdvantage()
		|| !testAIFastEvaluatorCachedConsistent()
		|| !testAIForcingExtensionCreatesOpenFour()
		|| !testAIQuietEarlyPositionKeepsDepth()
		|| !testAICaptureWinStillForcing()
		|| !testAIBlocksOpenFourAtLowDepth()
		|| !testAIExtensionsRespectTimeout()
		|| !testAIImmediateWinFastPathReason()
		|| !testAIBlockFastPathReason()
		|| !testAINormalSearchStopReason()
		|| !testAITimeoutStopReason()
		|| !testAITacticalEffectiveDepthReporting()
		|| !testAIRandomApplyUndoStress()
		|| !testAIRandomSelfCheckValidation()
		|| !testZobristSamePositionSameHash()
		|| !testZobristMoveChangesHash()
		|| !testZobristSideToMoveChangesHash())
		return 1;
	std::cout << "Rules tests passed\n";
	return 0;
}
