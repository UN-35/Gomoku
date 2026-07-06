#include "AI.hpp"
#include "Board.hpp"
#include "Rules.hpp"

#include <cstddef>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

struct BenchPosition
{
	std::string name;
	Board board;
	std::size_t aiCaptures;
	std::size_t humanCaptures;
};

static void place(Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	board.setCell(x, y, cell);
}

static BenchPosition makeEmpty()
{
	BenchPosition position = {"empty", Board(), 0, 0};

	return position;
}

static BenchPosition makeEarlyGame()
{
	BenchPosition position = {"early", Board(), 0, 0};

	place(position.board, 9, 9, Board::Black);
	place(position.board, 10, 9, Board::White);
	place(position.board, 8, 10, Board::Black);
	place(position.board, 10, 10, Board::White);
	place(position.board, 9, 11, Board::Black);
	return position;
}

static BenchPosition makeMidgame()
{
	BenchPosition position = {"midgame", Board(), 2, 2};

	place(position.board, 6, 6, Board::Black);
	place(position.board, 7, 6, Board::Black);
	place(position.board, 9, 6, Board::White);
	place(position.board, 8, 7, Board::White);
	place(position.board, 10, 7, Board::Black);
	place(position.board, 7, 8, Board::White);
	place(position.board, 8, 8, Board::Black);
	place(position.board, 9, 8, Board::White);
	place(position.board, 10, 8, Board::Black);
	place(position.board, 11, 8, Board::White);
	place(position.board, 8, 9, Board::Black);
	place(position.board, 9, 9, Board::Black);
	place(position.board, 10, 9, Board::White);
	place(position.board, 11, 9, Board::Black);
	place(position.board, 7, 10, Board::White);
	place(position.board, 8, 10, Board::White);
	place(position.board, 9, 10, Board::Black);
	return position;
}

static BenchPosition makeOpenFourThreat()
{
	BenchPosition position = {"open-four-threat", Board(), 0, 0};

	place(position.board, 5, 8, Board::Black);
	place(position.board, 6, 8, Board::Black);
	place(position.board, 7, 8, Board::Black);
	place(position.board, 8, 8, Board::Black);
	place(position.board, 9, 9, Board::White);
	place(position.board, 10, 10, Board::White);
	return position;
}

static BenchPosition makeCaptureHeavy()
{
	BenchPosition position = {"capture-heavy", Board(), 6, 8};

	place(position.board, 3, 3, Board::White);
	place(position.board, 4, 3, Board::Black);
	place(position.board, 5, 3, Board::Black);
	place(position.board, 7, 5, Board::Black);
	place(position.board, 8, 5, Board::White);
	place(position.board, 9, 5, Board::White);
	place(position.board, 10, 5, Board::Black);
	place(position.board, 6, 7, Board::White);
	place(position.board, 7, 8, Board::Black);
	place(position.board, 8, 9, Board::Black);
	place(position.board, 10, 10, Board::White);
	return position;
}

static BenchPosition makeCrowded()
{
	BenchPosition position = {"crowded", Board(), 4, 4};

	for (std::size_t y = 5; y < 14; ++y)
	{
		for (std::size_t x = 5; x < 14; ++x)
		{
			if ((x + y) % 3 == 0)
				place(position.board, x, y, Board::Black);
			else if ((x * 2 + y) % 4 == 0)
				place(position.board, x, y, Board::White);
		}
	}
	return position;
}

static std::vector<BenchPosition> makePositions()
{
	std::vector<BenchPosition> positions;

	positions.push_back(makeEmpty());
	positions.push_back(makeEarlyGame());
	positions.push_back(makeMidgame());
	positions.push_back(makeOpenFourThreat());
	positions.push_back(makeCaptureHeavy());
	positions.push_back(makeCrowded());
	return positions;
}

static std::string formatMove(const AI::Move &move)
{
	if (!move.found)
		return "none";
	return "(" + std::to_string(move.x) + "," + std::to_string(move.y) + ")";
}

int main()
{
	const int depths[] = {3, 4, 5, 6, 7, 8, 10};
	const long long limits[] = {100, 250, 450};
	const std::vector<BenchPosition> positions = makePositions();

	AI::setDebugEnabled(false);
	std::cout << std::left
		<< std::setw(18) << "position"
		<< std::setw(8) << "maxD"
		<< std::setw(8) << "limit"
		<< std::setw(8) << "doneD"
		<< std::setw(8) << "effD"
		<< std::setw(22) << "stop"
		<< std::setw(28) << "fast"
		<< std::setw(9) << "elapsed"
		<< std::setw(10) << "class"
		<< std::setw(10) << "profile"
		<< std::setw(9) << "rootLim"
		<< std::setw(9) << "innerLim"
		<< std::setw(10) << "nodes"
		<< std::setw(10) << "cutoffs"
		<< std::setw(9) << "ttHits"
		<< std::setw(10) << "ttStores"
		<< std::setw(9) << "rawGen"
		<< std::setw(9) << "rawKeep"
		<< std::setw(10) << "legalChk"
		<< std::setw(9) << "dtChk"
		<< std::setw(11) << "finalCand"
		<< std::setw(9) << "rootCand"
		<< std::setw(9) << "avgInner"
		<< std::setw(9) << "leaf"
		<< std::setw(10) << "evalHit"
		<< std::setw(10) << "lineHit"
		<< std::setw(8) << "ext"
		<< std::setw(9) << "qNodes"
		<< std::setw(9) << "maSize"
		<< std::setw(9) << "maHit"
		<< std::setw(9) << "maMiss"
		<< std::setw(9) << "dtAvoid"
		<< std::setw(9) << "capAvoid"
		<< std::setw(9) << "fullH"
		<< std::setw(9) << "incH"
		<< std::setw(9) << "tmBuild"
		<< std::setw(8) << "tmHit"
		<< std::setw(7) << "tmWin"
		<< std::setw(9) << "tmBlock"
		<< std::setw(7) << "tmCap"
		<< std::setw(7) << "tmOF"
		<< std::setw(9) << "tAvoid"
		<< "move" << std::endl;
	for (std::size_t p = 0; p < positions.size(); ++p)
	{
		for (std::size_t l = 0; l < sizeof(limits) / sizeof(limits[0]); ++l)
		{
			for (std::size_t d = 0; d < sizeof(depths) / sizeof(depths[0]); ++d)
			{
				const AI::GameState state = {
					positions[p].board,
					Board::White,
					Board::Black,
					positions[p].aiCaptures,
					positions[p].humanCaptures,
					false,
					std::vector<Rules::Position>()
				};
				AI::setMaxDepth(depths[d]);
				AI::setTimeLimitMs(limits[l]);
				const AI::Move move = AI::findBestMove(state);

				std::cout << std::left
					<< std::setw(18) << positions[p].name
					<< std::setw(8) << depths[d]
					<< std::setw(8) << limits[l]
					<< std::setw(8) << AI::getLastCompletedDepth()
					<< std::setw(8) << AI::getLastMaxEffectiveDepth()
					<< std::setw(22) << AI::getLastStopReason()
					<< std::setw(28) << AI::getLastFastPathReason()
					<< std::setw(9) << AI::getLastElapsedMs()
					<< std::setw(10) << AI::getLastPositionClass()
					<< std::setw(10) << AI::getLastProfileName()
					<< std::setw(9) << AI::getLastRootLimit()
					<< std::setw(9) << AI::getLastInnerLimit()
					<< std::setw(10) << AI::getLastNodes()
					<< std::setw(10) << AI::getLastCutoffs()
					<< std::setw(9) << AI::getLastTTHits()
					<< std::setw(10) << AI::getLastTTStores()
					<< std::setw(9) << AI::getLastRawCandidatesGenerated()
					<< std::setw(9) << AI::getLastRawCandidatesKept()
					<< std::setw(10) << AI::getLastExpensiveLegalityChecks()
					<< std::setw(9) << AI::getLastDoubleThreeChecks()
					<< std::setw(11) << AI::getLastCandidatesAfterLimit()
					<< std::setw(9) << AI::getLastRootCandidates()
					<< std::setw(9) << static_cast<int>(AI::getLastAverageInnerCandidates() + 0.5)
					<< std::setw(9) << AI::getLastLeafEvaluations()
					<< std::setw(10) << AI::getLastEvaluatorCacheHits()
					<< std::setw(10) << AI::getLastLineEvalCacheHits()
					<< std::setw(8) << AI::getLastExtensionsUsed()
					<< std::setw(9) << AI::getLastQuiescenceNodes()
					<< std::setw(9) << AI::getLastMoveAnalysisCacheSize()
					<< std::setw(9) << AI::getLastMoveAnalysisCacheHits()
					<< std::setw(9) << AI::getLastMoveAnalysisCacheMisses()
					<< std::setw(9) << AI::getLastDoubleThreeChecksAvoided()
					<< std::setw(9) << AI::getLastCaptureChecksAvoided()
					<< std::setw(9) << AI::getLastFullHashRecomputations()
					<< std::setw(9) << AI::getLastIncrementalHashUpdates()
					<< std::setw(9) << AI::getLastTacticalMapBuilds()
					<< std::setw(8) << AI::getLastTacticalMapHits()
					<< std::setw(7) << AI::getLastTacticalMapWinCells()
					<< std::setw(9) << AI::getLastTacticalMapBlockCells()
					<< std::setw(7) << AI::getLastTacticalMapCaptureCells()
					<< std::setw(7) << AI::getLastTacticalMapOpenFourCells()
					<< std::setw(9) << AI::getLastTacticalClassificationsAvoided()
					<< formatMove(move) << std::endl;
			}
		}
	}
	AI::setTimeLimitMs(450);
	AI::setMaxDepth(8);
	AI::setDebugEnabled(false);
	return 0;
}
