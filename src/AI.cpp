#include "AI.hpp"

#include "Evaluator.hpp"
#include "Zobrist.hpp"

#include <algorithm>
#include <chrono>
#include <cstring>
#include <cstdlib>
#include <iostream>
#include <utility>

int AI::s_maxDepth = 8;
long long AI::s_timeLimitMs = 450;
std::size_t AI::s_rootCandidateLimit = 20;
std::size_t AI::s_searchCandidateLimit = 10;
bool AI::s_debugEnabled = false;
int AI::s_lastCompletedDepth = 0;
int AI::s_lastRequestedMaxDepth = 0;
long long AI::s_lastElapsedMs = 0;
long long AI::s_lastNodes = 0;
long long AI::s_lastCutoffs = 0;
long long AI::s_lastTTHits = 0;
long long AI::s_lastTTStores = 0;
std::size_t AI::s_lastCandidatesBeforeLimit = 0;
std::size_t AI::s_lastCandidatesAfterLimit = 0;
std::size_t AI::s_lastRawCandidatesGenerated = 0;
std::size_t AI::s_lastRawCandidatesKept = 0;
std::size_t AI::s_lastExpensiveLegalityChecks = 0;
std::size_t AI::s_lastDoubleThreeChecks = 0;
std::size_t AI::s_lastRootCandidates = 0;
std::size_t AI::s_lastInnerCandidateTotal = 0;
std::size_t AI::s_lastInnerCandidateBatches = 0;
std::size_t AI::s_lastLeafEvaluations = 0;
std::size_t AI::s_lastEvaluatorCacheHits = 0;
std::size_t AI::s_lastExtensionsUsed = 0;
std::size_t AI::s_lastQuiescenceNodes = 0;
std::size_t AI::s_lastMaxEffectiveDepth = 0;
bool AI::s_lastFastPathUsed = false;
const char *AI::s_lastStopReason = "not-started";
const char *AI::s_lastFastPathReason = "none";
bool AI::s_lastQuietPosition = true;
AI::SearchProfile AI::s_currentProfile = AI::EarlyProfile;
AI::AdaptiveLimits AI::s_currentLimits = {24, 16, 12, 8};
AI::SearchProfile AI::s_lastProfile = AI::EarlyProfile;
std::size_t AI::s_lastRootLimit = 16;
std::size_t AI::s_lastInnerLimit = 8;
std::size_t AI::s_currentRawCandidatesGenerated = 0;
std::size_t AI::s_currentRawCandidatesKept = 0;
std::size_t AI::s_currentExpensiveLegalityChecks = 0;
std::size_t AI::s_currentDoubleThreeChecks = 0;
std::size_t AI::s_currentRootCandidates = 0;
std::size_t AI::s_currentInnerCandidateTotal = 0;
std::size_t AI::s_currentInnerCandidateBatches = 0;
std::size_t AI::s_currentLeafEvaluations = 0;
std::size_t AI::s_currentEvaluatorCacheHits = 0;
std::size_t AI::s_currentExtensionsUsed = 0;
std::size_t AI::s_currentQuiescenceNodes = 0;
std::size_t AI::s_currentMaxEffectiveDepth = 0;
bool AI::s_currentFastPathUsed = false;
const char *AI::s_currentStopReason = "not-started";
const char *AI::s_currentFastPathReason = "none";
bool AI::s_currentQuietPosition = true;
std::unordered_map<std::uint64_t, AI::TTEntry> AI::s_transpositionTable;
std::unordered_map<std::uint64_t, int> AI::s_evaluationCache;
std::unordered_map<std::uint64_t, AI::MoveAnalysis> AI::s_moveAnalysisCache;
std::size_t AI::s_lastMoveAnalysisCacheSize = 0;
std::size_t AI::s_lastMoveAnalysisCacheHits = 0;
std::size_t AI::s_lastMoveAnalysisCacheMisses = 0;
std::size_t AI::s_lastDoubleThreeChecksAvoided = 0;
std::size_t AI::s_lastCaptureChecksAvoided = 0;
std::size_t AI::s_lastFullHashRecomputations = 0;
std::size_t AI::s_lastIncrementalHashUpdates = 0;
std::size_t AI::s_currentMoveAnalysisCacheHits = 0;
std::size_t AI::s_currentMoveAnalysisCacheMisses = 0;
std::size_t AI::s_currentDoubleThreeChecksAvoided = 0;
std::size_t AI::s_currentCaptureChecksAvoided = 0;
std::size_t AI::s_currentFullHashRecomputations = 0;
std::size_t AI::s_currentIncrementalHashUpdates = 0;
std::unordered_map<std::uint64_t, int> AI::s_lineEvalCache;
std::size_t AI::s_lastLineEvalCacheHits = 0;
std::size_t AI::s_currentLineEvalCacheHits = 0;
std::unordered_map<std::uint64_t, AI::TacticalMap> AI::s_tacticalMapCache;
std::size_t AI::s_lastTacticalMapBuilds = 0;
std::size_t AI::s_lastTacticalMapHits = 0;
std::size_t AI::s_lastTacticalMapWinCells = 0;
std::size_t AI::s_lastTacticalMapBlockCells = 0;
std::size_t AI::s_lastTacticalMapCaptureCells = 0;
std::size_t AI::s_lastTacticalMapOpenFourCells = 0;
std::size_t AI::s_lastTacticalClassificationsAvoided = 0;
std::size_t AI::s_currentTacticalMapBuilds = 0;
std::size_t AI::s_currentTacticalMapHits = 0;
std::size_t AI::s_currentTacticalMapWinCells = 0;
std::size_t AI::s_currentTacticalMapBlockCells = 0;
std::size_t AI::s_currentTacticalMapCaptureCells = 0;
std::size_t AI::s_currentTacticalMapOpenFourCells = 0;
std::size_t AI::s_currentTacticalClassificationsAvoided = 0;
bool AI::s_validationEnabled = false;

AI::Move AI::findBestMove(const GameState &state)
{
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	SearchStats stats = {0, 0, 0, 0, 0, 0};
	SearchContext context = {
		start + std::chrono::milliseconds(s_timeLimitMs),
		false
	};
	Move fallback = firstLegalMove(state.board, state.aiCell);
	Move tacticalFallback = immediateTacticalFallback(state);
	std::vector<Move> candidates;
	std::size_t totalCandidates;
	std::vector<ScoredMove> orderedMoves;
	std::vector<ScoredMove> bestCompletedMoves;
	SearchState searchState;
	Move chosen = fallback;
	int completedDepth = 0;
	long long elapsedMs;

	s_transpositionTable.clear();
	s_evaluationCache.clear();
	s_moveAnalysisCache.clear();
	s_lineEvalCache.clear();
	s_tacticalMapCache.clear();
	resetCandidateMetrics();
	configureSearchProfile(state);
	s_currentQuietPosition = isQuietPosition(state, state.aiCell);
	searchState = toSearchState(state);
	const GameState rootState = {
		state.board,
		state.aiCell,
		state.humanCell,
		state.aiCaptures,
		state.humanCaptures,
		state.hasPendingLine,
		state.pendingLine,
		searchState.currentHash,
		true
	};
	if (tacticalFallback.found)
	{
		s_currentProfile = TacticalProfile;
		s_currentLimits = limitsForProfile(s_currentProfile);
		s_lastProfile = s_currentProfile;
		s_lastRootLimit = s_currentLimits.rootFinalLimit;
		s_lastInnerLimit = s_currentLimits.searchFinalLimit;
		fallback = tacticalFallback;
		markFastPath(fastPathReasonForMove(state, fallback), 1);
		s_currentStopReason = "tactical-fast-path";
		elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - start).count();
		storeLastSearchStats(completedDepth, elapsedMs, stats, 0, 0);
		printDebug(s_maxDepth, completedDepth, s_timeLimitMs, std::vector<ScoredMove>(),
			fallback, stats.nodes, stats.cutoffs, stats, false, elapsedMs);
		validateReturnedMove(state, fallback, "tactical fallback");
		return fallback;
	}
	candidates = generateCandidateMoves(rootState, rootState.aiCell, context,
		s_currentLimits.rootRawLimit, RootMode);
	totalCandidates = candidates.size();
	orderedMoves = orderAndLimitCandidates(rootState, candidates,
		s_currentLimits.rootFinalLimit, context, RootMode);
	recordRootCandidates(orderedMoves.size());
	if (!orderedMoves.empty())
		chosen = makeMove(orderedMoves[0].x, orderedMoves[0].y);
	if (s_debugEnabled)
		std::cout << "AI legal candidates before limiting: " << totalCandidates << std::endl;
	if (context.timedOut || orderedMoves.empty())
	{
		s_currentStopReason = context.timedOut ? "timeout" : "no-candidates";
		elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
			std::chrono::steady_clock::now() - start).count();
		storeLastSearchStats(completedDepth, elapsedMs, stats, totalCandidates,
			orderedMoves.size());
		printDebug(s_maxDepth, completedDepth, s_timeLimitMs, orderedMoves, chosen,
			stats.nodes, stats.cutoffs, stats, true, elapsedMs);
		validateReturnedMove(state, chosen, "timeout or no ordered moves");
		return chosen;
	}
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		if (moveCapturesPendingLine(state, orderedMoves[i].x, orderedMoves[i].y))
		{
			chosen = makeMove(orderedMoves[i].x, orderedMoves[i].y);
			markFastPath("pending-endgame-capture-answer", 1);
			s_currentStopReason = "tactical-fast-path";
			elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - start).count();
			storeLastSearchStats(completedDepth, elapsedMs, stats, totalCandidates,
				orderedMoves.size());
			printDebug(s_maxDepth, completedDepth, s_timeLimitMs, orderedMoves, chosen,
				stats.nodes, stats.cutoffs, stats, false, elapsedMs);
			validateReturnedMove(state, chosen, "pending capture answer");
			return chosen;
		}
	}
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		if (moveWinsImmediately(state, orderedMoves[i].x, orderedMoves[i].y, state.aiCell, state.aiCaptures))
		{
			chosen = makeMove(orderedMoves[i].x, orderedMoves[i].y);
			markFastPath(fastPathReasonForMove(state, chosen), 1);
			s_currentStopReason = "tactical-fast-path";
			elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - start).count();
			storeLastSearchStats(completedDepth, elapsedMs, stats, totalCandidates,
				orderedMoves.size());
			printDebug(s_maxDepth, completedDepth, s_timeLimitMs, orderedMoves, chosen,
				stats.nodes, stats.cutoffs, stats, false, elapsedMs);
			validateReturnedMove(state, chosen, "iterative deepening timeout");
			return chosen;
		}
	}
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		if (moveWinsImmediately(state, orderedMoves[i].x, orderedMoves[i].y, state.humanCell, state.humanCaptures))
		{
			chosen = makeMove(orderedMoves[i].x, orderedMoves[i].y);
			markFastPath("block-immediate-win", 1);
			s_currentStopReason = "tactical-fast-path";
			elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
				std::chrono::steady_clock::now() - start).count();
		storeLastSearchStats(completedDepth, elapsedMs, stats, totalCandidates,
			orderedMoves.size());
		printDebug(s_maxDepth, completedDepth, s_timeLimitMs, orderedMoves, chosen,
			stats.nodes, stats.cutoffs, stats, false, elapsedMs);
		validateReturnedMove(state, chosen, "almost timeout");
		return chosen;
	}
	}
	for (int depth = 1; depth <= s_maxDepth; ++depth)
	{
		std::vector<ScoredMove> depthMoves;

		if (isAlmostTimedOut(context))
			break;
		depthMoves = searchRootMoves(searchState, orderedMoves, stats, context, depth);
		if (context.timedOut)
		{
			if (s_debugEnabled)
				std::cout << "Depth " << depth << " timeout" << std::endl;
			s_currentStopReason = "timeout";
			break;
		}
		if (!depthMoves.empty())
		{
			bestCompletedMoves = depthMoves;
			orderedMoves = depthMoves;
			completedDepth = depth;
			chosen = makeMove(bestCompletedMoves[0].x, bestCompletedMoves[0].y);
			printDepthComplete(depth, bestCompletedMoves, stats.nodes, stats.cutoffs);
		}
	}
	elapsedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
		std::chrono::steady_clock::now() - start).count();
	if (std::strcmp(s_currentStopReason, "not-started") == 0)
		s_currentStopReason = (completedDepth >= s_maxDepth) ? "maxDepth" : "timeout";
	if (s_currentMaxEffectiveDepth < static_cast<std::size_t>(completedDepth))
		s_currentMaxEffectiveDepth = static_cast<std::size_t>(completedDepth);
	storeLastSearchStats(completedDepth, elapsedMs, stats, totalCandidates, orderedMoves.size());
	printDebug(s_maxDepth, completedDepth, s_timeLimitMs,
		bestCompletedMoves.empty() ? orderedMoves : bestCompletedMoves, chosen,
		stats.nodes, stats.cutoffs, stats, context.timedOut, elapsedMs);
	validateReturnedMove(state, chosen, "final");
	return chosen;
}

void AI::setMaxDepth(int depth)
{
	if (depth > 0)
		s_maxDepth = depth;
}

int AI::getMaxDepth()
{
	return s_maxDepth;
}

void AI::setSearchDepth(int depth)
{
	setMaxDepth(depth);
}

int AI::getSearchDepth()
{
	return getMaxDepth();
}

void AI::setTimeLimitMs(long long milliseconds)
{
	if (milliseconds > 0)
		s_timeLimitMs = milliseconds;
}

long long AI::getTimeLimitMs()
{
	return s_timeLimitMs;
}

void AI::setRootCandidateLimit(std::size_t limit)
{
	if (limit > 0)
		s_rootCandidateLimit = limit;
}

std::size_t AI::getRootCandidateLimit()
{
	return s_rootCandidateLimit;
}

void AI::setSearchCandidateLimit(std::size_t limit)
{
	if (limit > 0)
		s_searchCandidateLimit = limit;
}

std::size_t AI::getSearchCandidateLimit()
{
	return s_searchCandidateLimit;
}

void AI::setDebugEnabled(bool enabled)
{
	s_debugEnabled = enabled;
}

bool AI::isDebugEnabled()
{
	return s_debugEnabled;
}

void AI::setValidationEnabled(bool enabled)
{
	s_validationEnabled = enabled;
}

bool AI::isValidationEnabled()
{
	return s_validationEnabled;
}

int AI::getLastCompletedDepth()
{
	return s_lastCompletedDepth;
}

int AI::getLastRequestedMaxDepth()
{
	return s_lastRequestedMaxDepth;
}

long long AI::getLastElapsedMs()
{
	return s_lastElapsedMs;
}

long long AI::getLastNodes()
{
	return s_lastNodes;
}

long long AI::getLastCutoffs()
{
	return s_lastCutoffs;
}

long long AI::getLastTTHits()
{
	return s_lastTTHits;
}

long long AI::getLastTTStores()
{
	return s_lastTTStores;
}

std::size_t AI::getLastCandidatesBeforeLimit()
{
	return s_lastCandidatesBeforeLimit;
}

std::size_t AI::getLastCandidatesAfterLimit()
{
	return s_lastCandidatesAfterLimit;
}

std::size_t AI::getLastRawCandidatesGenerated()
{
	return s_lastRawCandidatesGenerated;
}

std::size_t AI::getLastRawCandidatesKept()
{
	return s_lastRawCandidatesKept;
}

std::size_t AI::getLastExpensiveLegalityChecks()
{
	return s_lastExpensiveLegalityChecks;
}

std::size_t AI::getLastDoubleThreeChecks()
{
	return s_lastDoubleThreeChecks;
}

std::size_t AI::getLastRootCandidates()
{
	return s_lastRootCandidates;
}

double AI::getLastAverageInnerCandidates()
{
	if (s_lastInnerCandidateBatches == 0)
		return 0.0;
	return static_cast<double>(s_lastInnerCandidateTotal)
		/ static_cast<double>(s_lastInnerCandidateBatches);
}

std::size_t AI::getLastLeafEvaluations()
{
	return s_lastLeafEvaluations;
}

std::size_t AI::getLastEvaluatorCacheHits()
{
	return s_lastEvaluatorCacheHits;
}

const char *AI::getLastProfileName()
{
	return profileName(s_lastProfile);
}

std::size_t AI::getLastRootLimit()
{
	return s_lastRootLimit;
}

std::size_t AI::getLastInnerLimit()
{
	return s_lastInnerLimit;
}

std::size_t AI::getLastExtensionsUsed()
{
	return s_lastExtensionsUsed;
}

std::size_t AI::getLastQuiescenceNodes()
{
	return s_lastQuiescenceNodes;
}

std::size_t AI::getLastMaxEffectiveDepth()
{
	return s_lastMaxEffectiveDepth;
}

bool AI::wasLastExtensionUsed()
{
	return s_lastExtensionsUsed > 0;
}

bool AI::wasLastQuiescenceUsed()
{
	return s_lastQuiescenceNodes > 0;
}

bool AI::wasLastFastPathUsed()
{
	return s_lastFastPathUsed;
}

const char *AI::getLastStopReason()
{
	return s_lastStopReason;
}

const char *AI::getLastFastPathReason()
{
	return s_lastFastPathReason;
}

const char *AI::getLastPositionClass()
{
	return s_lastQuietPosition ? "quiet" : "tactical";
}

bool AI::debugApplyUndoRestores(const GameState &state, const Move &move)
{
	SearchState searchState = toSearchState(state);
	const SearchState before = searchState;
	const SearchState expectedAfter = applyMoveToState(searchState, move);
	UndoInfo undo;

	applySearchMove(searchState, move, undo);
	if (!searchStatesEqual(searchState, expectedAfter))
		return false;
	if (searchState.evaluationScore != fastEvaluatePosition(searchState))
		return false;
	undoSearchMove(searchState, move, undo);
	return searchStatesEqual(searchState, before);
}

std::size_t AI::getLastMoveAnalysisCacheSize()
{
	return s_lastMoveAnalysisCacheSize;
}

std::size_t AI::getLastMoveAnalysisCacheHits()
{
	return s_lastMoveAnalysisCacheHits;
}

std::size_t AI::getLastMoveAnalysisCacheMisses()
{
	return s_lastMoveAnalysisCacheMisses;
}

std::size_t AI::getLastDoubleThreeChecksAvoided()
{
	return s_lastDoubleThreeChecksAvoided;
}

std::size_t AI::getLastCaptureChecksAvoided()
{
	return s_lastCaptureChecksAvoided;
}

std::size_t AI::getLastFullHashRecomputations()
{
	return s_lastFullHashRecomputations;
}

std::size_t AI::getLastIncrementalHashUpdates()
{
	return s_lastIncrementalHashUpdates;
}

std::size_t AI::getLastLineEvalCacheHits()
{
	return s_lastLineEvalCacheHits;
}

std::size_t AI::getLastTacticalMapBuilds()
{
	return s_lastTacticalMapBuilds;
}

std::size_t AI::getLastTacticalMapHits()
{
	return s_lastTacticalMapHits;
}

std::size_t AI::getLastTacticalMapWinCells()
{
	return s_lastTacticalMapWinCells;
}

std::size_t AI::getLastTacticalMapBlockCells()
{
	return s_lastTacticalMapBlockCells;
}

std::size_t AI::getLastTacticalMapCaptureCells()
{
	return s_lastTacticalMapCaptureCells;
}

std::size_t AI::getLastTacticalMapOpenFourCells()
{
	return s_lastTacticalMapOpenFourCells;
}

std::size_t AI::getLastTacticalClassificationsAvoided()
{
	return s_lastTacticalClassificationsAvoided;
}

bool AI::debugCachedLegalMatches(const GameState &state, const Move &move)
{
	s_moveAnalysisCache.clear();
	const bool uncached = isLegalMove(state.board, move.x, move.y, state.aiCell);
	const bool cached = analyzeMove(state, move, RootMode).legal;

	return uncached == cached;
}

bool AI::debugHashApplyUndoRestores(const GameState &state, const Move &move)
{
	SearchState searchState = toSearchState(state);
	const std::uint64_t beforeHash = searchState.currentHash;
	UndoInfo undo;

	applySearchMove(searchState, move, undo);
	if (searchState.currentHash != computeSearchHash(searchState))
		return false;
	undoSearchMove(searchState, move, undo);
	return searchState.currentHash == beforeHash
		&& searchState.currentHash == computeSearchHash(searchState);
}

int AI::debugEvaluatePosition(const GameState &state)
{
	const SearchState searchState = toSearchState(state);

	return fastEvaluatePosition(searchState);
}

std::vector<AI::Move> AI::generateCandidateMoves(const GameState &state, Board::Cell player)
{
	SearchContext context = {
		std::chrono::steady_clock::now() + std::chrono::hours(24),
		false
	};

	return generateCandidateMoves(state, player, context, 24, RootMode);
}

std::vector<AI::Move> AI::generateCandidateMoves(const GameState &state, Board::Cell player,
	SearchContext &context, std::size_t rawLimit, CandidateMode mode)
{
	const std::vector<RawCandidate> rawCandidates = generateRawCandidates(state, player,
		context, rawLimit, mode);

	return validateRawCandidates(state, player, rawCandidates, context);
}

std::vector<AI::RawCandidate> AI::generateRawCandidates(const GameState &state,
	Board::Cell player, SearchContext &context, std::size_t rawLimit, CandidateMode mode)
{
	std::vector<RawCandidate> rawCandidates;
	const Board::Cell opponent = opponentOf(player);

	(void)mode;
	if (isBoardEmpty(state.board))
	{
		addRawCandidate(rawCandidates, Board::Size / 2, Board::Size / 2,
			rawCandidateScore(state.board, Board::Size / 2, Board::Size / 2, player, opponent), false);
		s_currentRawCandidatesGenerated += rawCandidates.size();
		s_currentRawCandidatesKept += rawCandidates.size();
		return rawCandidates;
	}
	const TacticalMap &map = getTacticalMap(state, player);
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			const TacticalMapCell &cell = map.cells[y * Board::Size + x];

			if (isAlmostTimedOut(context))
				return rawCandidates;
			if (!state.board.isEmpty(x, y))
				continue;
			if (cell.category != NORMAL)
				addRawCandidate(rawCandidates, x, y,
					cell.category * 1000000 + rawCandidateScore(state.board, x, y, player, opponent),
					isUrgentCategory(cell.category));
		}
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			const TacticalMapCell &cell = map.cells[y * Board::Size + x];

			if (isAlmostTimedOut(context))
				return rawCandidates;
			if (state.board.isEmpty(x, y) && cell.neighbor)
				addRawCandidate(rawCandidates, x, y,
					rawCandidateScore(state.board, x, y, player, opponent), false);
		}
	}
	s_currentRawCandidatesGenerated += rawCandidates.size();
	std::sort(rawCandidates.begin(), rawCandidates.end(),
		[](const RawCandidate &left, const RawCandidate &right) {
			if (left.urgent != right.urgent)
				return left.urgent;
			if (left.score != right.score)
				return left.score > right.score;
			if (left.y != right.y)
				return left.y < right.y;
			return left.x < right.x;
		});
	if (rawCandidates.size() > rawLimit)
	{
		std::size_t urgentCount = 0;

		while (urgentCount < rawCandidates.size() && rawCandidates[urgentCount].urgent)
			++urgentCount;
		if (urgentCount < rawLimit)
			rawCandidates.resize(rawLimit);
		else
			rawCandidates.resize(urgentCount);
	}
	s_currentRawCandidatesKept += rawCandidates.size();
	return rawCandidates;
}

std::vector<AI::Move> AI::validateRawCandidates(const GameState &state, Board::Cell player,
	const std::vector<RawCandidate> &rawCandidates, SearchContext &context)
{
	std::vector<Move> moves;

	(void)player;
	for (std::size_t i = 0; i < rawCandidates.size(); ++i)
	{
		if (isAlmostTimedOut(context))
			break;
		const Move move = makeMove(rawCandidates[i].x, rawCandidates[i].y);
		const MoveAnalysis &analysis = analyzeMove(state, move, SearchMode);
		validateAcceptedCandidate(state, move, analysis);
		if (analysis.legal)
		{
			bool exists = false;

			for (std::size_t j = 0; j < moves.size(); ++j)
			{
				if (moves[j].x == rawCandidates[i].x && moves[j].y == rawCandidates[i].y)
					exists = true;
			}
			if (!exists)
				moves.push_back(move);
		}
	}
	return moves;
}

std::uint64_t AI::moveAnalysisKey(const GameState &state, std::size_t x, std::size_t y)
{
	std::uint64_t hash = state.hasHash
		? state.currentHash
		: computeGameStateHash(state, state.aiCell);

	hash ^= (static_cast<std::uint64_t>(x) + 0x9e3779b97f4a7c15ULL
		+ (hash << 6) + (hash >> 2));
	hash ^= (static_cast<std::uint64_t>(y) + 0xbf58476d1ce4e5b9ULL
		+ (hash << 6) + (hash >> 2));
	return hash;
}

const AI::MoveAnalysis &AI::analyzeMove(const GameState &state, const Move &move, CandidateMode mode)
{
	const std::uint64_t key = moveAnalysisKey(state, move.x, move.y);
	const std::unordered_map<std::uint64_t, MoveAnalysis>::const_iterator found =
		s_moveAnalysisCache.find(key);

	if (found != s_moveAnalysisCache.end())
	{
		++s_currentMoveAnalysisCacheHits;
		++s_currentDoubleThreeChecksAvoided;
		++s_currentCaptureChecksAvoided;
		validateCachedAnalysis(state, move, found->second);
		return found->second;
	}
	++s_currentMoveAnalysisCacheMisses;
	const MoveAnalysis analysis = computeMoveAnalysis(state, move, mode);
	const std::pair<std::unordered_map<std::uint64_t, MoveAnalysis>::iterator, bool> inserted =
		s_moveAnalysisCache.insert(std::make_pair(key, analysis));

	return inserted.first->second;
}

std::uint64_t AI::tacticalMapKey(const GameState &state, Board::Cell player)
{
	const std::uint64_t hash = state.hasHash
		? state.currentHash
		: computeGameStateHash(state, player);

	return hash ^ (static_cast<std::uint64_t>(player) * 0x9e3779b97f4a7c15ULL);
}

const AI::TacticalMap &AI::getTacticalMap(const GameState &state, Board::Cell player)
{
	const std::uint64_t key = tacticalMapKey(state, player);
	const std::unordered_map<std::uint64_t, TacticalMap>::const_iterator cached =
		s_tacticalMapCache.find(key);

	if (cached != s_tacticalMapCache.end())
	{
		++s_currentTacticalMapHits;
		return cached->second;
	}
	++s_currentTacticalMapBuilds;
	const TacticalMap map = buildTacticalMap(state, player);
	const std::pair<std::unordered_map<std::uint64_t, TacticalMap>::iterator, bool> inserted =
		s_tacticalMapCache.insert(std::make_pair(key, map));

	s_currentTacticalMapWinCells += inserted.first->second.winCells;
	s_currentTacticalMapBlockCells += inserted.first->second.blockCells;
	s_currentTacticalMapCaptureCells += inserted.first->second.captureCells;
	s_currentTacticalMapOpenFourCells += inserted.first->second.openFourCells;
	return inserted.first->second;
}

AI::TacticalMap AI::buildTacticalMap(const GameState &state, Board::Cell player)
{
	TacticalMap map;
	const Board::Cell opponent = opponentOf(player);
	const std::size_t playerCaptures = (player == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;
	const std::size_t opponentCaptures = (opponent == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;
	map.winCells = 0;
	map.blockCells = 0;
	map.captureCells = 0;
	map.openFourCells = 0;
	for (std::size_t i = 0; i < map.cells.size(); ++i)
		map.cells[i] = TacticalMapCell{false, false, false, false, false, false,
			false, false, false, NORMAL, 0, std::vector<Rules::Position>()};
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			TacticalMapCell &cell = map.cells[y * Board::Size + x];
			Board boardAfterPlacement;
			std::vector<Rules::Position> winningLine;
			int playerLineCategory;
			int opponentLineCategory;
			bool opponentCaptureWinCell = false;

			if (!state.board.isEmpty(x, y))
				continue;
			cell.neighbor = hasNeighborInRadius(state.board, x, y, 2);
			if (!cell.neighbor && !state.hasPendingLine)
				continue;
			boardAfterPlacement = state.board;
			boardAfterPlacement.setCell(x, y, player);
			cell.captures = Rules::findCaptures(boardAfterPlacement, x, y, player);
			cell.capturedCount = cell.captures.size();
			cell.capture = !cell.captures.empty();
			cell.captureWin = playerCaptures + cell.capturedCount >= 10;
			playerLineCategory = lineCategoryAfterMove(state.board, x, y, player);
			opponentLineCategory = lineCategoryAfterMove(state.board, x, y, opponent);
			if (opponentCaptures >= 8)
				opponentCaptureWinCell = isImmediateCaptureWin(state.board,
					x, y, opponent, opponentCaptures);
			cell.createOpenFour = playerLineCategory >= CREATE_OPEN_FOUR;
			cell.blockOpenFour = opponentLineCategory >= CREATE_OPEN_FOUR;
			if (state.hasPendingLine)
				cell.pendingAnswer = Rules::capturesLine(cell.captures, state.pendingLine);
			if (cell.captureWin)
				++map.winCells;
			cell.winNow = isImmediateFiveWin(state.board, x, y, player);
			if (cell.winNow)
				++map.winCells;
			cell.blockWinNow = moveWinsImmediately(state, x, y, opponent, opponentCaptures);
			if (cell.blockWinNow)
				++map.blockCells;
			cell.blockCaptureWin = opponentCaptureWinCell;
			if (cell.blockCaptureWin)
				++map.blockCells;
			if (cell.capture)
				++map.captureCells;
			if (cell.createOpenFour || cell.blockOpenFour)
				++map.openFourCells;
			if (cell.pendingAnswer)
				cell.category = ANSWER_PENDING_CAPTURE;
			else if (cell.captureWin)
				cell.category = CAPTURE_WIN_NOW;
			else if (cell.winNow)
				cell.category = WIN_NOW;
			else if (cell.blockWinNow)
				cell.category = BLOCK_WIN_NOW;
			else if (cell.blockCaptureWin)
				cell.category = BLOCK_CAPTURE_WIN;
			else if (cell.blockOpenFour)
				cell.category = BLOCK_OPEN_FOUR;
			else if (cell.createOpenFour)
				cell.category = CREATE_OPEN_FOUR;
			else if (cell.capture)
				cell.category = CAPTURE;
		}
	}
	validateTacticalMap(state, player, map);
	return map;
}

void AI::validateTacticalMap(const GameState &state, Board::Cell player,
	const TacticalMap &map)
{
	const Board::Cell opponent = opponentOf(player);
	const std::size_t playerCaptures = (player == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;
	const std::size_t opponentCaptures = (opponent == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;

	if (!s_validationEnabled)
		return;
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			const TacticalMapCell &cell = map.cells[y * Board::Size + x];
			Board boardAfterPlacement = state.board;
			std::vector<Rules::Position> captures;
			const bool officialNeighbor = hasNeighborInRadius(state.board, x, y, 2);
			bool officialCaptureWin = false;
			bool officialOpponentCaptureWin = false;
			bool officialPendingAnswer = false;
			int playerLineCategory = 0;
			int opponentLineCategory = 0;

			if (!state.board.isEmpty(x, y))
				continue;
			boardAfterPlacement.setCell(x, y, player);
			captures = Rules::findCaptures(boardAfterPlacement, x, y, player);
			if (cell.neighbor != officialNeighbor)
				validationFailure(state, "tactical map neighborhood mismatch", x, y);
			if (cell.capture != !captures.empty() || cell.capturedCount != captures.size())
				validationFailure(state, "tactical map capture mismatch", x, y);
			officialCaptureWin = playerCaptures + captures.size() >= 10;
			if (cell.captureWin != officialCaptureWin)
				validationFailure(state, "tactical map capture-win mismatch", x, y);
			if (cell.winNow != isImmediateFiveWin(state.board, x, y, player))
				validationFailure(state, "tactical map immediate win mismatch", x, y);
			if (cell.blockWinNow != moveWinsImmediately(state, x, y, opponent, opponentCaptures))
				validationFailure(state, "tactical map immediate block mismatch", x, y);
			if (opponentCaptures >= 8)
				officialOpponentCaptureWin = isImmediateCaptureWin(state.board,
					x, y, opponent, opponentCaptures);
			if (cell.blockCaptureWin != officialOpponentCaptureWin)
				validationFailure(state, "tactical map capture-win block mismatch", x, y);
			playerLineCategory = lineCategoryAfterMove(state.board, x, y, player);
			opponentLineCategory = lineCategoryAfterMove(state.board, x, y, opponent);
			if (cell.createOpenFour != (playerLineCategory >= CREATE_OPEN_FOUR))
				validationFailure(state, "tactical map open-four creation mismatch", x, y);
			if (cell.blockOpenFour != (opponentLineCategory >= CREATE_OPEN_FOUR))
				validationFailure(state, "tactical map open-four block mismatch", x, y);
			if (state.hasPendingLine)
				officialPendingAnswer = Rules::capturesLine(captures, state.pendingLine);
			if (cell.pendingAnswer != officialPendingAnswer)
				validationFailure(state, "tactical map pending answer mismatch", x, y);
		}
	}
}

const AI::TacticalMapCell &AI::tacticalMapCell(const GameState &state,
	Board::Cell player, std::size_t x, std::size_t y)
{
	const TacticalMap &map = getTacticalMap(state, player);

	return map.cells[y * Board::Size + x];
}

AI::MoveAnalysis AI::computeMoveAnalysis(const GameState &state, const Move &move, CandidateMode mode)
{
	MoveAnalysis analysis;
	Board boardAfterPlacement = state.board;
	Board boardAfterCaptures;
	std::vector<Rules::Position> winningLine;
	const TacticalMapCell &mapCell = tacticalMapCell(state, state.aiCell, move.x, move.y);
	int freeThrees = 0;
	int lineCategory = 0;

	++s_currentExpensiveLegalityChecks;
	analysis.legal = false;
	analysis.doubleThreeIllegal = false;
	analysis.wouldCapture = false;
	analysis.capturedCount = 0;
	analysis.category = NORMAL;
	analysis.quickScore = centerScore(move.x, move.y);
	analysis.orderingScore = analysis.quickScore;
	if (!state.board.isEmpty(move.x, move.y))
		return analysis;
	if (!boardAfterPlacement.setCell(move.x, move.y, state.aiCell))
		return analysis;
	++s_currentDoubleThreeChecks;
	freeThrees = Rules::countFreeThrees(boardAfterPlacement, move.x, move.y, state.aiCell);
	analysis.captures = mapCell.captures;
	analysis.capturedCount = analysis.captures.size();
	analysis.wouldCapture = mapCell.capture;
	analysis.doubleThreeIllegal = freeThrees >= 2 && analysis.captures.empty();
	analysis.legal = !analysis.doubleThreeIllegal;
	if (!analysis.legal)
		return analysis;
	boardAfterCaptures = boardAfterPlacement;
	for (std::size_t i = 0; i < analysis.captures.size(); ++i)
		boardAfterCaptures.setCell(analysis.captures[i].x, analysis.captures[i].y, Board::Empty);
	if (mapCell.category != NORMAL)
	{
		analysis.category = mapCell.category;
		++s_currentTacticalClassificationsAvoided;
	}
	else
	{
		lineCategory = lineCategoryAfterMove(state.board, move.x, move.y, state.aiCell);
		winningLine = Rules::findWinningLine(boardAfterCaptures, move.x, move.y, state.aiCell);
		if (!winningLine.empty() && !Rules::canOpponentCaptureLine(boardAfterCaptures,
			winningLine, state.aiCell))
			analysis.category = WIN_NOW;
		else if (lineCategory >= CREATE_OPEN_FOUR)
			analysis.category = CREATE_OPEN_FOUR;
		else if (mode == RootMode && createsDoubleThreat(state, move))
			analysis.category = CREATE_DOUBLE_THREAT;
		else if (analysis.wouldCapture)
			analysis.category = CAPTURE;
		else if (mode == RootMode && lineCategory >= CREATE_OPEN_THREE)
			analysis.category = lineCategory;
		else if (lineCategory >= CREATE_CLOSED_FOUR)
			analysis.category = CREATE_CLOSED_FOUR;
	}
	analysis.quickScore = quickMoveScore(state, move, analysis.category);
	analysis.orderingScore = analysis.category * 1000000
		+ analysis.quickScore + centerScore(move.x, move.y);
	return analysis;
}

void AI::addRawCandidate(std::vector<RawCandidate> &candidates, std::size_t x,
	std::size_t y, int score, bool urgent)
{
	for (std::size_t i = 0; i < candidates.size(); ++i)
	{
		if (candidates[i].x == x && candidates[i].y == y)
		{
			if (urgent)
				candidates[i].urgent = true;
			if (score > candidates[i].score)
				candidates[i].score = score;
			return;
		}
	}
	candidates.push_back(RawCandidate{x, y, score, urgent});
}

int AI::rawCandidateScore(const Board &board, std::size_t x, std::size_t y,
	Board::Cell player, Board::Cell opponent)
{
	const int directions[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
	int ownNeighbors = 0;
	int opponentNeighbors = 0;
	int bestLine = 0;
	int score = centerScore(x, y);

	for (int dy = -2; dy <= 2; ++dy)
	{
		for (int dx = -2; dx <= 2; ++dx)
		{
			const int nx = static_cast<int>(x) + dx;
			const int ny = static_cast<int>(y) + dy;

			if ((dx == 0 && dy == 0) || !isInBounds(nx, ny))
				continue;
			if (board.getCell(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny)) == player)
				ownNeighbors += (std::abs(dx) <= 1 && std::abs(dy) <= 1) ? 4 : 2;
			else if (board.getCell(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny)) == opponent)
				opponentNeighbors += (std::abs(dx) <= 1 && std::abs(dy) <= 1) ? 3 : 1;
		}
	}
	for (int i = 0; i < 4; ++i)
	{
		const int ownLine = countDirection(board, static_cast<int>(x), static_cast<int>(y),
			directions[i][0], directions[i][1], player)
			+ countDirection(board, static_cast<int>(x), static_cast<int>(y),
				-directions[i][0], -directions[i][1], player);
		const int opponentLine = countDirection(board, static_cast<int>(x), static_cast<int>(y),
			directions[i][0], directions[i][1], opponent)
			+ countDirection(board, static_cast<int>(x), static_cast<int>(y),
				-directions[i][0], -directions[i][1], opponent);

		bestLine = std::max(bestLine, ownLine * 18 + opponentLine * 14);
	}
	score += ownNeighbors * 18;
	score += opponentNeighbors * 14;
	score += bestLine * 12;
	score += adjacentCapturePatternScore(board, x, y, player);
	score += adjacentCapturePatternScore(board, x, y, opponent) / 2;
	return score;
}

int AI::adjacentCapturePatternScore(const Board &board, std::size_t x,
	std::size_t y, Board::Cell player)
{
	const Board::Cell opponent = opponentOf(player);
	const int directions[8][2] = {
		{1, 0}, {-1, 0}, {0, 1}, {0, -1},
		{1, 1}, {-1, -1}, {1, -1}, {-1, 1}
	};
	int score = 0;

	for (int i = 0; i < 8; ++i)
	{
		const int x1 = static_cast<int>(x) + directions[i][0];
		const int y1 = static_cast<int>(y) + directions[i][1];
		const int x2 = static_cast<int>(x) + directions[i][0] * 2;
		const int y2 = static_cast<int>(y) + directions[i][1] * 2;
		const int x3 = static_cast<int>(x) + directions[i][0] * 3;
		const int y3 = static_cast<int>(y) + directions[i][1] * 3;

		if (isInBounds(x1, y1) && isInBounds(x2, y2) && isInBounds(x3, y3)
			&& board.getCell(static_cast<std::size_t>(x1), static_cast<std::size_t>(y1)) == opponent
			&& board.getCell(static_cast<std::size_t>(x2), static_cast<std::size_t>(y2)) == opponent
			&& board.getCell(static_cast<std::size_t>(x3), static_cast<std::size_t>(y3)) == player)
			score += 90;
	}
	return score;
}

void AI::addUrgentRawCandidates(const GameState &state, Board::Cell player,
	std::vector<RawCandidate> &rawCandidates, SearchContext &context, CandidateMode mode)
{
	const Board::Cell opponent = opponentOf(player);
	const std::size_t playerCaptures = (player == state.aiCell) ? state.aiCaptures : state.humanCaptures;
	const std::size_t opponentCaptures = (opponent == state.aiCell) ? state.aiCaptures : state.humanCaptures;
	const bool checkPendingLine = (mode == RootMode || mode == ForcingMode)
		&& state.hasPendingLine;
	const bool checkPlayerCaptureWin = playerCaptures >= 8;
	const bool checkOpponentCaptureWin = opponentCaptures >= 8
		&& hasImmediateCaptureWinThreat(state, opponent, opponentCaptures);

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (isAlmostTimedOut(context))
				return;
			if (!state.board.isEmpty(x, y))
				continue;
			if ((checkPendingLine && moveCapturesPendingLine(state, x, y))
				|| (checkPlayerCaptureWin && isImmediateCaptureWin(state.board, x, y, player, playerCaptures))
				|| isImmediateFiveWin(state.board, x, y, player)
				|| moveWinsImmediately(state, x, y, opponent, opponentCaptures)
				|| (checkOpponentCaptureWin && moveBlocksOpponentCaptureWin(state, x, y, player)))
				addRawCandidate(rawCandidates, x, y, 1000000 + centerScore(x, y), true);
		}
	}
}

bool AI::moveBlocksOpponentCaptureWin(const GameState &state, std::size_t x,
	std::size_t y, Board::Cell player)
{
	const Board::Cell opponent = opponentOf(player);
	const std::size_t opponentCaptures = (opponent == state.aiCell) ? state.aiCaptures : state.humanCaptures;
	Board boardAfterMove;
	const GameState nextState = {
		boardAfterMove,
		opponent,
		player,
		opponentCaptures,
		(player == state.aiCell) ? state.aiCaptures : state.humanCaptures,
		state.hasPendingLine,
		state.pendingLine
	};

	if (!isLegalMove(state.board, x, y, player)
		|| !hasImmediateCaptureWinThreat(state, opponent, opponentCaptures))
		return false;
	boardAfterMove = applyMove(state.board, x, y, player);
	return !hasImmediateCaptureWinThreat(nextState, opponent, opponentCaptures);
}

std::vector<AI::ScoredMove> AI::orderAndLimitCandidates(const GameState &state, Board::Cell player,
	std::size_t limit)
{
	SearchContext context = {
		std::chrono::steady_clock::now() + std::chrono::hours(24),
		false
	};

	return orderAndLimitCandidates(state, generateCandidateMoves(state, player, context, 24, RootMode),
		limit, context, RootMode);
}

std::vector<AI::ScoredMove> AI::orderAndLimitCandidates(const GameState &state,
	const std::vector<Move> &candidates, std::size_t limit, SearchContext &context,
	CandidateMode mode)
{
	std::vector<ScoredMove> orderedMoves = scoreCandidates(state, candidates, context, mode);
	std::vector<ScoredMove> urgentMoves;
	std::vector<ScoredMove> limitedMoves;

	if (mode == ForcingMode)
	{
		std::vector<ScoredMove> forcingMoves;

		for (std::size_t i = 0; i < orderedMoves.size(); ++i)
		{
			if (isForcingCategory(orderedMoves[i].category))
				forcingMoves.push_back(orderedMoves[i]);
		}
		orderedMoves = forcingMoves;
	}
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		if (orderedMoves[i].urgent)
			urgentMoves.push_back(orderedMoves[i]);
	}
	if (urgentMoves.size() >= limit)
		return urgentMoves;
	limitedMoves = urgentMoves;
	for (std::size_t i = 0; i < orderedMoves.size() && limitedMoves.size() < limit; ++i)
	{
		if (!orderedMoves[i].urgent)
			limitedMoves.push_back(orderedMoves[i]);
	}
	return limitedMoves;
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

bool AI::isLegalMoveCounted(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	++s_currentExpensiveLegalityChecks;
	if (!board.isEmpty(x, y))
		return false;
	if (!testBoard.setCell(x, y, cell))
		return false;
	++s_currentDoubleThreeChecks;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, cell);
	captures = Rules::findCaptures(testBoard, x, y, cell);
	return freeThrees < 2 || !captures.empty();
}

bool AI::isOfficialLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board testBoard = board;
	std::vector<Rules::Position> captures;
	int freeThrees;

	if (x >= Board::Size || y >= Board::Size || !board.isEmpty(x, y))
		return false;
	if (!testBoard.setCell(x, y, cell))
		return false;
	freeThrees = Rules::countFreeThrees(testBoard, x, y, cell);
	captures = Rules::findCaptures(testBoard, x, y, cell);
	return freeThrees < 2 || !captures.empty();
}

bool AI::hasPendingCaptureAnswer(const GameState &state)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (moveCapturesPendingLine(state, x, y))
				return true;
		}
	}
	return false;
}

void AI::printBoard(const Board &board)
{
	std::cerr << "Board:" << std::endl;
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			const Board::Cell cell = board.getCell(x, y);
			char symbol = '.';

			if (cell == Board::Black)
				symbol = 'B';
			else if (cell == Board::White)
				symbol = 'W';
			std::cerr << symbol;
		}
		std::cerr << std::endl;
	}
}

void AI::validationFailure(const GameState &state, const char *message,
	std::size_t x, std::size_t y)
{
	std::cerr << "AI validation failed: " << message
		<< " at (" << x << ", " << y << ")" << std::endl;
	std::cerr << "side=" << (state.aiCell == Board::Black ? "Black" : "White")
		<< " opponent=" << (state.humanCell == Board::Black ? "Black" : "White")
		<< " captures=" << state.aiCaptures << "/" << state.humanCaptures
		<< " pending=" << (state.hasPendingLine ? "yes" : "no")
		<< std::endl;
	printBoard(state.board);
	std::abort();
}

void AI::validateReturnedMove(const GameState &state, const Move &move, const char *context)
{
	if (!s_validationEnabled || !move.found)
		return;
	if (!isOfficialLegalMove(state.board, move.x, move.y, state.aiCell))
		validationFailure(state, context, move.x, move.y);
	if (state.hasPendingLine && hasPendingCaptureAnswer(state)
		&& !moveCapturesPendingLine(state, move.x, move.y))
		validationFailure(state, "returned move ignores pending capture answer", move.x, move.y);
}

void AI::validateAcceptedCandidate(const GameState &state, const Move &move,
	const MoveAnalysis &analysis)
{
	if (!s_validationEnabled)
		return;
	if (analysis.legal != isOfficialLegalMove(state.board, move.x, move.y, state.aiCell))
		validationFailure(state, "candidate legality disagrees with official rules",
			move.x, move.y);
}

void AI::validateCachedAnalysis(const GameState &state, const Move &move,
	const MoveAnalysis &analysis)
{
	if (!s_validationEnabled)
		return;
	if (analysis.legal != isOfficialLegalMove(state.board, move.x, move.y, state.aiCell))
		validationFailure(state, "cached legality disagrees with official rules",
			move.x, move.y);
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
	Board testBoard;
	std::vector<Rules::Position> captures;

	if (!state.hasPendingLine || !isLegalMove(state.board, x, y, state.aiCell))
		return false;
	testBoard = state.board;
	testBoard.setCell(x, y, state.aiCell);
	captures = Rules::findCaptures(testBoard, x, y, state.aiCell);
	return Rules::capturesLine(captures, state.pendingLine);
}

bool AI::hasNeighborInRadius(const Board &board, std::size_t x, std::size_t y, int radius)
{
	for (int dy = -radius; dy <= radius; ++dy)
	{
		for (int dx = -radius; dx <= radius; ++dx)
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

bool AI::isBoardEmpty(const Board &board)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (!board.isEmpty(x, y))
				return false;
		}
	}
	return true;
}

void AI::addCandidate(std::vector<Move> &moves, const Board &board, std::size_t x, std::size_t y, Board::Cell player)
{
	if (!isLegalMove(board, x, y, player))
		return;
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		if (moves[i].x == x && moves[i].y == y)
			return;
	}
	moves.push_back(makeMove(x, y));
}

std::vector<AI::ScoredMove> AI::scoreCandidates(const GameState &state, const std::vector<Move> &candidates)
{
	SearchContext context = {
		std::chrono::steady_clock::now() + std::chrono::hours(24),
		false
	};

	return scoreCandidates(state, candidates, context, RootMode);
}

std::vector<AI::ScoredMove> AI::scoreCandidates(const GameState &state,
	const std::vector<Move> &candidates, SearchContext &context, CandidateMode mode)
{
	std::vector<ScoredMove> scoredMoves;

	for (std::size_t i = 0; i < candidates.size(); ++i)
	{
		ScoredMove scored;
		const MoveAnalysis *analysis;

		if (isAlmostTimedOut(context))
			break;
		analysis = &analyzeMove(state, candidates[i], mode);
		if (!analysis->legal)
			continue;
		scored.x = candidates[i].x;
		scored.y = candidates[i].y;
		scored.category = analysis->category;
		scored.evaluatorScore = analysis->quickScore;
		scored.score = scored.evaluatorScore;
		scored.orderingScore = analysis->orderingScore;
		scored.urgent = isUrgentCategory(scored.category);
		scoredMoves.push_back(scored);
	}
	std::sort(scoredMoves.begin(), scoredMoves.end(), [](const ScoredMove &left, const ScoredMove &right) {
		if (left.orderingScore != right.orderingScore)
			return left.orderingScore > right.orderingScore;
		if (centerScore(left.x, left.y) != centerScore(right.x, right.y))
			return centerScore(left.x, left.y) > centerScore(right.x, right.y);
		if (left.y != right.y)
			return left.y < right.y;
		return left.x < right.x;
	});
	return scoredMoves;
}

std::vector<AI::ScoredMove> AI::searchRootMoves(const SearchState &state,
	const std::vector<ScoredMove> &orderedMoves, SearchStats &stats, SearchContext &context, int depth)
{
	std::vector<ScoredMove> searchedMoves;
	int alpha = -1000000000;
	const int beta = 1000000000;

	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		const Move move = makeMove(orderedMoves[i].x, orderedMoves[i].y);
		SearchState child = state;
		UndoInfo undo;
		ScoredMove searched;
		int childDepth = depth - 1;
		int childExtensionCount = 0;

		if (isAlmostTimedOut(context))
			return std::vector<ScoredMove>();
		applySearchMove(child, move, undo);
		searched.x = orderedMoves[i].x;
		searched.y = orderedMoves[i].y;
		searched.category = orderedMoves[i].category;
		searched.evaluatorScore = orderedMoves[i].evaluatorScore;
		searched.orderingScore = orderedMoves[i].orderingScore;
		searched.urgent = orderedMoves[i].urgent;
		if (!s_currentQuietPosition
			&& isExtensionCategory(orderedMoves[i].category)
			&& depth == 1
			&& depth < 10)
		{
			childDepth = depth;
			childExtensionCount = 1;
			++s_currentExtensionsUsed;
		}
		searched.score = -negamax(child, childDepth, -beta, -alpha, stats,
			context, childExtensionCount, 1);
		if (context.timedOut)
			return std::vector<ScoredMove>();
		if (searched.score > alpha)
			alpha = searched.score;
		searchedMoves.push_back(searched);
	}
	std::sort(searchedMoves.begin(), searchedMoves.end(), [](const ScoredMove &left, const ScoredMove &right) {
		if (left.score != right.score)
			return left.score > right.score;
		if (left.y != right.y)
			return left.y < right.y;
		return left.x < right.x;
	});
	return searchedMoves;
}

int AI::negamax(SearchState &state, int depth, int alpha, int beta, SearchStats &stats,
	SearchContext &context, int extensionCount, int ply)
{
	const int terminal = evaluateTerminal(state);
	const int color = (state.currentCell == state.aiCell) ? 1 : -1;
	const int originalAlpha = alpha;
	Move ttBestMove = noMove();
	Move bestMove = noMove();
	int ttScore = 0;
	int best = -1000000000;

	if (isAlmostTimedOut(context))
		return 0;
	++stats.nodes;
	recordEffectiveDepth(ply);
	if (terminal != 0)
		return color * terminal;
	if (isAlmostTimedOut(context))
		return 0;
	if (depth == 0)
		return quiescence(state, alpha, beta, stats, context, extensionCount, ply);
	if (probeTransposition(state, depth, alpha, beta, ttScore, ttBestMove, stats))
		return ttScore;
	if (isAlmostTimedOut(context))
		return 0;
	const GameState gameState = toGameState(state, state.currentCell);
	const std::size_t innerLimit = innerLimitForDepth(depth);
	const std::vector<Move> candidates = generateCandidateMoves(gameState, state.currentCell,
		context, s_currentLimits.searchRawLimit, SearchMode);
	std::vector<ScoredMove> orderedMoves = orderAndLimitCandidates(gameState,
		candidates, innerLimit, context, SearchMode);
	recordInnerCandidates(orderedMoves.size());
	promoteBestMove(orderedMoves, ttBestMove);
	if (orderedMoves.empty())
		return evaluateLeaf(state, color);
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		const Move move = makeMove(orderedMoves[i].x, orderedMoves[i].y);
		UndoInfo undo;
		int childDepth = depth - 1;
		int childExtensionCount = extensionCount;

		if (!s_currentQuietPosition
			&& isExtensionCategory(orderedMoves[i].category)
			&& depth == 1
			&& extensionCount < 2
			&& ply < 10)
		{
			childDepth = depth;
			childExtensionCount = extensionCount + 1;
			++s_currentExtensionsUsed;
		}
		applySearchMove(state, move, undo);
		const int score = -negamax(state, childDepth, -beta, -alpha, stats,
			context, childExtensionCount, ply + 1);
		undoSearchMove(state, move, undo);

		if (context.timedOut)
			return 0;
		if (score > best)
		{
			best = score;
			bestMove = makeMove(orderedMoves[i].x, orderedMoves[i].y);
		}
		if (score > alpha)
			alpha = score;
		if (alpha >= beta)
		{
			++stats.cutoffs;
			break;
		}
	}
	storeTransposition(state, depth, best, originalAlpha, beta, bestMove, stats);
	return best;
}

int AI::quiescence(SearchState &state, int alpha, int beta,
	SearchStats &stats, SearchContext &context, int extensionCount, int ply)
{
	const int color = (state.currentCell == state.aiCell) ? 1 : -1;
	const int standPat = evaluateLeaf(state, color);
	Move ttBestMove = noMove();

	if (isAlmostTimedOut(context) || s_currentQuietPosition
		|| extensionCount >= 2 || ply >= 10)
		return standPat;
	if (extensionCount == 0 && s_currentProfile != TacticalProfile)
		return standPat;
	++s_currentQuiescenceNodes;
	if (standPat >= beta)
		return standPat;
	if (standPat > alpha)
		alpha = standPat;
	const GameState gameState = toGameState(state, state.currentCell);
	const std::vector<Move> candidates = generateCandidateMoves(gameState, state.currentCell,
		context, s_currentLimits.searchRawLimit, ForcingMode);
	std::vector<ScoredMove> orderedMoves = orderAndLimitCandidates(gameState,
		candidates, 6, context, ForcingMode);
	std::vector<ScoredMove> tacticalMoves;

	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		if (orderedMoves[i].category != CAPTURE)
			tacticalMoves.push_back(orderedMoves[i]);
	}
	orderedMoves = tacticalMoves;
	recordInnerCandidates(orderedMoves.size());
	promoteBestMove(orderedMoves, ttBestMove);
	if (orderedMoves.empty())
		return standPat;
	for (std::size_t i = 0; i < orderedMoves.size(); ++i)
	{
		const Move move = makeMove(orderedMoves[i].x, orderedMoves[i].y);
		UndoInfo undo;

		applySearchMove(state, move, undo);
		const int score = -negamax(state, 0, -beta, -alpha, stats, context,
			extensionCount + 1, ply + 1);
		undoSearchMove(state, move, undo);

		if (context.timedOut)
			return 0;
		if (score >= beta)
		{
			++stats.cutoffs;
			return score;
		}
		if (score > alpha)
			alpha = score;
	}
	return alpha;
}

bool AI::probeTransposition(const SearchState &state, int depth, int &alpha, int &beta,
	int &score, Move &bestMove, SearchStats &stats)
{
	const std::uint64_t hash = state.currentHash;
	const std::unordered_map<std::uint64_t, TTEntry>::const_iterator it = s_transpositionTable.find(hash);

	if (it == s_transpositionTable.end() || it->second.hash != hash)
		return false;
	bestMove = it->second.bestMove;
	if (it->second.depth < depth)
		return false;
	++stats.ttHits;
	if (it->second.bound == Exact)
	{
		++stats.ttExactHits;
		score = it->second.score;
		return true;
	}
	if (it->second.bound == Lower)
		alpha = std::max(alpha, it->second.score);
	else if (it->second.bound == Upper)
		beta = std::min(beta, it->second.score);
	if (alpha >= beta)
	{
		++stats.ttCutoffs;
		score = it->second.score;
		return true;
	}
	return false;
}

void AI::storeTransposition(const SearchState &state, int depth, int score,
	int originalAlpha, int beta, const Move &bestMove, SearchStats &stats)
{
	TTEntry entry;

	entry.hash = state.currentHash;
	entry.depth = depth;
	entry.score = score;
	entry.bestMove = bestMove;
	if (score <= originalAlpha)
		entry.bound = Upper;
	else if (score >= beta)
		entry.bound = Lower;
	else
		entry.bound = Exact;
	s_transpositionTable[entry.hash] = entry;
	++stats.ttStores;
}

void AI::promoteBestMove(std::vector<ScoredMove> &moves, const Move &bestMove)
{
	if (!bestMove.found)
		return;
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		if (moves[i].x == bestMove.x && moves[i].y == bestMove.y)
		{
			const ScoredMove move = moves[i];

			moves.erase(moves.begin() + static_cast<std::vector<ScoredMove>::difference_type>(i));
			moves.insert(moves.begin(), move);
			return;
		}
	}
}

AI::SearchState AI::applyMoveToState(const SearchState &state, const Move &move)
{
	SearchState next = state;
	UndoInfo undo;

	applySearchMove(next, move, undo);
	return next;
}

void AI::applySearchMove(SearchState &state, const Move &move, UndoInfo &undo)
{
	std::vector<Rules::Position> winningLine;
	std::size_t &currentCaptures = (state.currentCell == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;
	const bool aiCaptureMove = state.currentCell == state.aiCell;
	std::uint64_t hash = state.currentHash;
	std::vector<Rules::Position> affectedPositions;
	int oldAffectedScore;
	int newAffectedScore;

	undo.placedCell = state.currentCell;
	undo.previousCurrentCell = state.currentCell;
	undo.previousWinner = state.winner;
	undo.previousAiCaptures = state.aiCaptures;
	undo.previousHumanCaptures = state.humanCaptures;
	undo.previousHasPendingLine = state.hasPendingLine;
	undo.previousPendingWinner = state.pendingWinner;
	undo.previousPendingLine = state.pendingLine;
	undo.previousHash = state.currentHash;
	undo.previousEvaluationScore = state.evaluationScore;
	undo.capturedStones.clear();
	hash ^= Zobrist::pendingValue(state.hasPendingLine, state.pendingWinner, state.pendingLine);
	hash ^= Zobrist::sideValue(state.currentCell);
	hash ^= Zobrist::capturesValue(aiCaptureMove ? Board::Black : Board::White,
		aiCaptureMove ? state.aiCaptures : state.humanCaptures);
	hash ^= Zobrist::stoneValue(move.x, move.y, state.currentCell);
	state.board.setCell(move.x, move.y, state.currentCell);
	undo.capturedStones = Rules::findCaptures(state.board, move.x, move.y, state.currentCell);
	affectedPositions.push_back(Rules::Position{move.x, move.y});
	for (std::size_t i = 0; i < undo.capturedStones.size(); ++i)
		affectedPositions.push_back(undo.capturedStones[i]);
	state.board.setCell(move.x, move.y, Board::Empty);
	oldAffectedScore = scoreAffectedLines(state.board, state.aiCell,
		state.humanCell, affectedPositions);
	state.board.setCell(move.x, move.y, state.currentCell);
	for (std::size_t i = 0; i < undo.capturedStones.size(); ++i)
	{
		hash ^= Zobrist::stoneValue(undo.capturedStones[i].x,
			undo.capturedStones[i].y, opponentOf(state.currentCell));
		state.board.setCell(undo.capturedStones[i].x, undo.capturedStones[i].y, Board::Empty);
	}
	currentCaptures += undo.capturedStones.size();
	newAffectedScore = scoreAffectedLines(state.board, state.aiCell,
		state.humanCell, affectedPositions);
	state.evaluationScore += newAffectedScore - oldAffectedScore;
	if (undo.capturedStones.size() > 0)
	{
		const int captureDelta = static_cast<int>(undo.capturedStones.size()) * 1000;
		state.evaluationScore += (undo.placedCell == state.aiCell) ? captureDelta : -captureDelta;
	}
	hash ^= Zobrist::capturesValue(aiCaptureMove ? Board::Black : Board::White,
		aiCaptureMove ? state.aiCaptures : state.humanCaptures);
	state.currentCell = opponentOf(state.currentCell);
	hash ^= Zobrist::sideValue(state.currentCell);
	if (currentCaptures >= 10)
	{
		state.winner = undo.placedCell;
		state.currentHash = hash ^ Zobrist::pendingValue(state.hasPendingLine,
			state.pendingWinner, state.pendingLine);
		++s_currentIncrementalHashUpdates;
		return;
	}
	if (state.hasPendingLine)
	{
		if (Rules::capturesLine(undo.capturedStones, state.pendingLine))
		{
			state.hasPendingLine = false;
			state.pendingWinner = Board::Empty;
			state.pendingLine.clear();
		}
		else
		{
			state.winner = state.pendingWinner;
			state.currentHash = hash ^ Zobrist::pendingValue(state.hasPendingLine,
				state.pendingWinner, state.pendingLine);
			++s_currentIncrementalHashUpdates;
			return;
		}
	}
	winningLine = Rules::findWinningLine(state.board, move.x, move.y, undo.placedCell);
	if (!winningLine.empty())
	{
		if (Rules::canOpponentCaptureLine(state.board, winningLine, undo.placedCell))
		{
			state.hasPendingLine = true;
			state.pendingWinner = undo.placedCell;
			state.pendingLine = winningLine;
		}
		else
		{
			state.winner = undo.placedCell;
			state.currentHash = hash ^ Zobrist::pendingValue(state.hasPendingLine,
				state.pendingWinner, state.pendingLine);
			++s_currentIncrementalHashUpdates;
			return;
		}
	}
	state.currentHash = hash ^ Zobrist::pendingValue(state.hasPendingLine,
		state.pendingWinner, state.pendingLine);
	++s_currentIncrementalHashUpdates;
}

void AI::undoSearchMove(SearchState &state, const Move &move, const UndoInfo &undo)
{
	const Board::Cell capturedCell = opponentOf(undo.placedCell);

	state.board.setCell(move.x, move.y, Board::Empty);
	for (std::size_t i = 0; i < undo.capturedStones.size(); ++i)
		state.board.setCell(undo.capturedStones[i].x, undo.capturedStones[i].y, capturedCell);
	state.currentCell = undo.previousCurrentCell;
	state.winner = undo.previousWinner;
	state.aiCaptures = undo.previousAiCaptures;
	state.humanCaptures = undo.previousHumanCaptures;
	state.hasPendingLine = undo.previousHasPendingLine;
	state.pendingWinner = undo.previousPendingWinner;
	state.pendingLine = undo.previousPendingLine;
	state.currentHash = undo.previousHash;
	state.evaluationScore = undo.previousEvaluationScore;
}

bool AI::searchStatesEqual(const SearchState &left, const SearchState &right)
{
	if (left.aiCell != right.aiCell
		|| left.humanCell != right.humanCell
		|| left.currentCell != right.currentCell
		|| left.winner != right.winner
		|| left.aiCaptures != right.aiCaptures
		|| left.humanCaptures != right.humanCaptures
		|| left.hasPendingLine != right.hasPendingLine
		|| left.pendingWinner != right.pendingWinner
		|| left.currentHash != right.currentHash
		|| left.evaluationScore != right.evaluationScore
		|| left.pendingLine.size() != right.pendingLine.size())
		return false;
	for (std::size_t i = 0; i < left.pendingLine.size(); ++i)
	{
		if (left.pendingLine[i].x != right.pendingLine[i].x
			|| left.pendingLine[i].y != right.pendingLine[i].y)
			return false;
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (left.board.getCell(x, y) != right.board.getCell(x, y))
				return false;
		}
	}
	return true;
}

int AI::scoreMove(const GameState &state, const Move &move)
{
	const bool aiWin = moveWinsImmediately(state, move.x, move.y, state.aiCell, state.aiCaptures);
	const bool humanWin = moveWinsImmediately(state, move.x, move.y, state.humanCell, state.humanCaptures);
	int score = evaluatorScoreForMove(state, move);

	if (aiWin)
		score += 100000000;
	if (humanWin)
		score += 50000000;
	if (state.hasPendingLine && moveCapturesPendingLine(state, move.x, move.y))
		score += 70000000;
	return score;
}

int AI::evaluatorScoreForMove(const GameState &state, const Move &move)
{
	Board boardAfterMove = state.board;
	std::vector<Rules::Position> captures;

	boardAfterMove.setCell(move.x, move.y, state.aiCell);
	captures = Rules::findCaptures(boardAfterMove, move.x, move.y, state.aiCell);
	for (std::size_t i = 0; i < captures.size(); ++i)
		boardAfterMove.setCell(captures[i].x, captures[i].y, Board::Empty);
	return Evaluator::evaluatePosition(boardAfterMove, state.aiCell, state.humanCell,
		state.aiCaptures + captures.size(), state.humanCaptures);
}

int AI::quickMoveScore(const GameState &state, const Move &move, int category)
{
	Board boardAfterPlacement = state.board;
	std::vector<Rules::Position> captures;
	const int lineCategory = lineCategoryAfterMove(state.board, move.x, move.y, state.aiCell);
	int score = centerScore(move.x, move.y);

	boardAfterPlacement.setCell(move.x, move.y, state.aiCell);
	captures = Rules::findCaptures(boardAfterPlacement, move.x, move.y, state.aiCell);
	score += static_cast<int>(captures.size()) * 12000;
	score += (lineCategory >= CREATE_OPEN_FOUR) ? 300000 : 0;
	score += (lineCategory == CREATE_CLOSED_FOUR) ? 70000 : 0;
	score += (lineCategory == CREATE_OPEN_THREE) ? 12000 : 0;
	score += static_cast<int>(state.aiCaptures) * 1000;
	score -= static_cast<int>(state.humanCaptures) * 1000;
	if (category == BLOCK_OPEN_FOUR)
		score += 250000;
	if (category == BLOCK_CAPTURE_WIN)
		score += 200000;
	if (category == CREATE_DOUBLE_THREAT)
		score += 90000;
	if (category == CAPTURE)
		score += 25000;
	return score;
}

int AI::categoryForMove(const GameState &state, const Move &move)
{
	Board boardAfterPlacement = state.board;
	std::vector<Rules::Position> captures;
	const int lineCategory = lineCategoryAfterMove(state.board, move.x, move.y, state.aiCell);

	boardAfterPlacement.setCell(move.x, move.y, state.aiCell);
	captures = Rules::findCaptures(boardAfterPlacement, move.x, move.y, state.aiCell);
	if (state.hasPendingLine && moveCapturesPendingLine(state, move.x, move.y))
		return ANSWER_PENDING_CAPTURE;
	if (isImmediateCaptureWin(state.board, move.x, move.y, state.aiCell, state.aiCaptures))
		return CAPTURE_WIN_NOW;
	if (isImmediateFiveWin(state.board, move.x, move.y, state.aiCell))
		return WIN_NOW;
	if (moveWinsImmediately(state, move.x, move.y, state.humanCell, state.humanCaptures))
		return BLOCK_WIN_NOW;
	if (blocksOpponentCaptureWin(state, move))
		return BLOCK_CAPTURE_WIN;
	if (blocksOpponentOpenFour(state, move))
		return BLOCK_OPEN_FOUR;
	if (lineCategory >= CREATE_OPEN_FOUR)
		return CREATE_OPEN_FOUR;
	if (createsDoubleThreat(state, move))
		return CREATE_DOUBLE_THREAT;
	if (!captures.empty())
		return CAPTURE;
	if (lineCategory >= CREATE_OPEN_THREE)
		return lineCategory;
	return NORMAL;
}

int AI::searchCategoryForMove(const GameState &state, const Move &move)
{
	Board boardAfterPlacement = state.board;
	std::vector<Rules::Position> captures;
	const int lineCategory = lineCategoryAfterMove(state.board, move.x, move.y, state.aiCell);

	boardAfterPlacement.setCell(move.x, move.y, state.aiCell);
	captures = Rules::findCaptures(boardAfterPlacement, move.x, move.y, state.aiCell);
	if (state.hasPendingLine && moveCapturesPendingLine(state, move.x, move.y))
		return ANSWER_PENDING_CAPTURE;
	if (isImmediateCaptureWin(state.board, move.x, move.y, state.aiCell, state.aiCaptures))
		return CAPTURE_WIN_NOW;
	if (isImmediateFiveWin(state.board, move.x, move.y, state.aiCell))
		return WIN_NOW;
	if (moveWinsImmediately(state, move.x, move.y, state.humanCell, state.humanCaptures))
		return BLOCK_WIN_NOW;
	if (state.humanCaptures >= 8 && blocksOpponentCaptureWin(state, move))
		return BLOCK_CAPTURE_WIN;
	if (blocksOpponentOpenFour(state, move))
		return BLOCK_OPEN_FOUR;
	if (!captures.empty())
		return CAPTURE;
	if (lineCategory >= CREATE_OPEN_FOUR)
		return CREATE_OPEN_FOUR;
	if (lineCategory >= CREATE_CLOSED_FOUR)
		return CREATE_CLOSED_FOUR;
	return NORMAL;
}

bool AI::isUrgentCategory(int category)
{
	return category >= BLOCK_CAPTURE_WIN;
}

bool AI::isForcingCategory(int category)
{
	return category == ANSWER_PENDING_CAPTURE
		|| category == WIN_NOW
		|| category == CAPTURE_WIN_NOW
		|| category == BLOCK_WIN_NOW
		|| category == BLOCK_CAPTURE_WIN
		|| category == CREATE_OPEN_FOUR
		|| category == BLOCK_OPEN_FOUR
		|| category == CAPTURE;
}

bool AI::isExtensionCategory(int category)
{
	return category == ANSWER_PENDING_CAPTURE
		|| category == WIN_NOW
		|| category == CAPTURE_WIN_NOW
		|| category == BLOCK_WIN_NOW
		|| category == BLOCK_CAPTURE_WIN
		|| category == CREATE_OPEN_FOUR
		|| category == BLOCK_OPEN_FOUR;
}

bool AI::isQuietPosition(const GameState &state, Board::Cell sideToMove)
{
	const Board::Cell opponent = opponentOf(sideToMove);
	const std::size_t sideCaptures = (sideToMove == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;
	const std::size_t opponentCaptures = (opponent == state.aiCell)
		? state.aiCaptures
		: state.humanCaptures;

	if (state.hasPendingLine)
		return false;
	if (hasOpenFourThreat(state, sideToMove) || hasOpenFourThreat(state, opponent))
		return false;
	if (hasImmediateFiveThreat(state, sideToMove) || hasImmediateFiveThreat(state, opponent))
		return false;
	if (sideCaptures >= 8 && hasImmediateCaptureWinThreat(state, sideToMove, sideCaptures))
		return false;
	if (opponentCaptures >= 8 && hasImmediateCaptureWinThreat(state, opponent, opponentCaptures))
		return false;
	return true;
}

bool AI::hasOpenFourThreat(const GameState &state, Board::Cell player)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (state.board.isEmpty(x, y)
				&& hasNeighborInRadius(state.board, x, y, 2)
				&& lineCategoryAfterMove(state.board, x, y, player) >= CREATE_OPEN_FOUR)
				return true;
		}
	}
	return false;
}

bool AI::isImmediateFiveWin(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board testBoard = applyMove(board, x, y, cell);
	const std::vector<Rules::Position> line = Rules::findWinningLine(testBoard, x, y, cell);

	return !line.empty() && !Rules::canOpponentCaptureLine(testBoard, line, cell);
}

bool AI::isImmediateCaptureWin(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell, std::size_t captures)
{
	Board testBoard = board;
	std::vector<Rules::Position> moveCaptures;

	if (!isLegalMove(board, x, y, cell))
		return false;
	testBoard.setCell(x, y, cell);
	moveCaptures = Rules::findCaptures(testBoard, x, y, cell);
	return captures + moveCaptures.size() >= 10;
}

bool AI::hasImmediateFiveThreat(const GameState &state, Board::Cell player)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (isLegalMove(state.board, x, y, player)
				&& isImmediateFiveWin(state.board, x, y, player))
				return true;
		}
	}
	return false;
}

bool AI::hasImmediateCaptureWinThreat(const GameState &state, Board::Cell player,
	std::size_t captures)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (isImmediateCaptureWin(state.board, x, y, player, captures))
				return true;
		}
	}
	return false;
}

bool AI::blocksOpponentOpenFour(const GameState &state, const Move &move)
{
	if (lineCategoryAfterMove(state.board, move.x, move.y, state.humanCell) >= CREATE_OPEN_FOUR)
		return true;
	return false;
}

bool AI::blocksOpponentCaptureWin(const GameState &state, const Move &move)
{
	Board boardAfterMove;
	const GameState nextState = {
		boardAfterMove,
		state.humanCell,
		state.aiCell,
		state.humanCaptures,
		state.aiCaptures,
		state.hasPendingLine,
		state.pendingLine
	};

	if (!hasImmediateCaptureWinThreat(state, state.humanCell, state.humanCaptures))
		return false;
	boardAfterMove = applyMove(state.board, move.x, move.y, state.aiCell);
	return !hasImmediateCaptureWinThreat(nextState, state.humanCell, state.humanCaptures);
}

bool AI::createsDoubleThreat(const GameState &state, const Move &move)
{
	Board boardAfterMove = applyMove(state.board, move.x, move.y, state.aiCell);
	const int openThreeThreats = countOpenThreeThreats(boardAfterMove, move.x, move.y, state.aiCell);
	const bool captureThreat = createsCaptureOpportunity(boardAfterMove, move.x, move.y, state.aiCell)
		|| hasVulnerablePair(boardAfterMove, state.humanCell);
	const bool openFourThreat = lineCategoryAfterMove(state.board, move.x, move.y, state.aiCell) >= CREATE_OPEN_FOUR;

	if (openThreeThreats >= 2)
		return true;
	if (openThreeThreats >= 1 && captureThreat)
		return true;
	if (openFourThreat && captureThreat)
		return true;
	return false;
}

bool AI::createsCaptureOpportunity(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell)
{
	Board testBoard = board;

	if (!testBoard.setCell(x, y, cell))
		return false;
	return !Rules::findCaptures(testBoard, x, y, cell).empty();
}

bool AI::hasVulnerablePair(const Board &board, Board::Cell player)
{
	const Board::Cell opponent = opponentOf(player);

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (board.isEmpty(x, y) && createsCaptureOpportunity(board, x, y, opponent))
				return true;
		}
	}
	return false;
}

int AI::countOpenThreeThreats(const Board &board, std::size_t x, std::size_t y,
	Board::Cell cell)
{
	return Rules::countFreeThrees(board, x, y, cell);
}

int AI::lineCategoryAfterMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board testBoard = applyMove(board, x, y, cell);
	const int directions[4][2] = {
		{1, 0},
		{0, 1},
		{1, 1},
		{1, -1}
	};
	int best = 0;

	for (int i = 0; i < 4; ++i)
	{
		const int dx = directions[i][0];
		const int dy = directions[i][1];
		const int startX = static_cast<int>(x);
		const int startY = static_cast<int>(y);
		const int stones = 1
			+ countDirection(testBoard, startX, startY, dx, dy, cell)
			+ countDirection(testBoard, startX, startY, -dx, -dy, cell);
		const int beforeX = startX - dx * (countDirection(testBoard, startX, startY, -dx, -dy, cell) + 1);
		const int beforeY = startY - dy * (countDirection(testBoard, startX, startY, -dx, -dy, cell) + 1);
		const int afterX = startX + dx * (countDirection(testBoard, startX, startY, dx, dy, cell) + 1);
		const int afterY = startY + dy * (countDirection(testBoard, startX, startY, dx, dy, cell) + 1);
		const int openEnds = (isInBounds(beforeX, beforeY)
				&& testBoard.getCell(static_cast<std::size_t>(beforeX), static_cast<std::size_t>(beforeY)) == Board::Empty)
			+ (isInBounds(afterX, afterY)
				&& testBoard.getCell(static_cast<std::size_t>(afterX), static_cast<std::size_t>(afterY)) == Board::Empty);

		if (stones >= 4 && openEnds == 2)
			best = std::max(best, static_cast<int>(CREATE_OPEN_FOUR));
		else if (stones >= 4 && openEnds == 1)
			best = std::max(best, static_cast<int>(CREATE_CLOSED_FOUR));
		else if (stones == 3 && openEnds == 2)
			best = std::max(best, static_cast<int>(CREATE_OPEN_THREE));
	}
	return best;
}

int AI::countDirection(const Board &board, int x, int y, int dx, int dy, Board::Cell cell)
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

bool AI::isInBounds(int x, int y)
{
	return x >= 0 && y >= 0
		&& x < static_cast<int>(Board::Size)
		&& y < static_cast<int>(Board::Size);
}

int AI::centerScore(std::size_t x, std::size_t y)
{
	const int center = static_cast<int>(Board::Size / 2);
	const int dx = static_cast<int>(x) - center;
	const int dy = static_cast<int>(y) - center;

	return 100 - (dx * dx + dy * dy);
}

Board AI::applyMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell)
{
	Board result = board;
	std::vector<Rules::Position> captures;

	result.setCell(x, y, cell);
	captures = Rules::findCaptures(result, x, y, cell);
	for (std::size_t i = 0; i < captures.size(); ++i)
		result.setCell(captures[i].x, captures[i].y, Board::Empty);
	return result;
}

AI::GameState AI::toGameState(const SearchState &state, Board::Cell player)
{
	const Board::Cell opponent = opponentOf(player);
	const GameState gameState = {
		state.board,
		player,
		opponent,
		(player == state.aiCell) ? state.aiCaptures : state.humanCaptures,
		(opponent == state.aiCell) ? state.aiCaptures : state.humanCaptures,
		state.hasPendingLine,
		state.pendingLine,
		state.currentHash,
		true
	};

	return gameState;
}

AI::SearchState AI::toSearchState(const GameState &state)
{
	SearchState searchState;

	searchState.board = state.board;
	searchState.aiCell = state.aiCell;
	searchState.humanCell = state.humanCell;
	searchState.currentCell = state.aiCell;
	searchState.winner = Board::Empty;
	searchState.aiCaptures = state.aiCaptures;
	searchState.humanCaptures = state.humanCaptures;
	searchState.hasPendingLine = state.hasPendingLine;
	searchState.pendingWinner = state.hasPendingLine ? state.humanCell : Board::Empty;
	searchState.pendingLine = state.pendingLine;
	searchState.currentHash = state.hasHash
		? state.currentHash
		: computeSearchHash(searchState);
	searchState.evaluationScore = fastEvaluatePosition(searchState);
	return searchState;
}

int AI::evaluateTerminal(const SearchState &state)
{
	if (state.winner == state.aiCell)
		return 900000000;
	if (state.winner == state.humanCell)
		return -900000000;
	return 0;
}

int AI::evaluateLeaf(const SearchState &state, int color)
{
	const std::uint64_t hash = state.currentHash;
	const std::unordered_map<std::uint64_t, int>::const_iterator cached = s_evaluationCache.find(hash);
	int score;

	if (cached != s_evaluationCache.end())
	{
		++s_currentEvaluatorCacheHits;
		return color * cached->second;
	}
	++s_currentLeafEvaluations;
	score = state.evaluationScore;
	s_evaluationCache[hash] = score;
	return color * score;
}

int AI::fastEvaluatePosition(const SearchState &state)
{
	const int aiScore = fastEvaluatePlayer(state.board, state.aiCell)
		+ static_cast<int>(state.aiCaptures) * 1000;
	const int humanScore = fastEvaluatePlayer(state.board, state.humanCell)
		+ static_cast<int>(state.humanCaptures) * 1000;

	return aiScore - humanScore;
}

int AI::fastEvaluatePlayer(const Board &board, Board::Cell player)
{
	int score = 0;
	std::vector<Board::Cell> line;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		line.clear();
		for (std::size_t x = 0; x < Board::Size; ++x)
			line.push_back(board.getCell(x, y));
		score += fastEvaluateLine(line, player);
	}
	for (std::size_t x = 0; x < Board::Size; ++x)
	{
		line.clear();
		for (std::size_t y = 0; y < Board::Size; ++y)
			line.push_back(board.getCell(x, y));
		score += fastEvaluateLine(line, player);
	}
	for (int startX = 0; startX < static_cast<int>(Board::Size); ++startX)
	{
		line.clear();
		for (int x = startX, y = 0; isInBounds(x, y); ++x, ++y)
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
		if (line.size() >= 5)
			score += fastEvaluateLine(line, player);
	}
	for (int startY = 1; startY < static_cast<int>(Board::Size); ++startY)
	{
		line.clear();
		for (int x = 0, y = startY; isInBounds(x, y); ++x, ++y)
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
		if (line.size() >= 5)
			score += fastEvaluateLine(line, player);
	}
	for (int startX = 0; startX < static_cast<int>(Board::Size); ++startX)
	{
		line.clear();
		for (int x = startX, y = 0; isInBounds(x, y); --x, ++y)
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
		if (line.size() >= 5)
			score += fastEvaluateLine(line, player);
	}
	for (int startY = 1; startY < static_cast<int>(Board::Size); ++startY)
	{
		line.clear();
		for (int x = static_cast<int>(Board::Size) - 1, y = startY; isInBounds(x, y); --x, ++y)
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
		if (line.size() >= 5)
			score += fastEvaluateLine(line, player);
	}
	return score;
}

int AI::scoreAffectedLines(const Board &board, Board::Cell aiCell,
	Board::Cell humanCell, const std::vector<Rules::Position> &positions)
{
	std::vector<std::pair<int, int> > lines;
	int score = 0;

	for (std::size_t i = 0; i < positions.size(); ++i)
	{
		const int x = static_cast<int>(positions[i].x);
		const int y = static_cast<int>(positions[i].y);
		const std::pair<int, int> candidates[4] = {
			std::make_pair(0, y),
			std::make_pair(1, x),
			std::make_pair(2, x - y + static_cast<int>(Board::Size) - 1),
			std::make_pair(3, x + y)
		};

		for (int j = 0; j < 4; ++j)
		{
			if (std::find(lines.begin(), lines.end(), candidates[j]) == lines.end())
				lines.push_back(candidates[j]);
		}
	}
	for (std::size_t i = 0; i < lines.size(); ++i)
	{
		score += scoreBoardLine(board, lines[i].first, lines[i].second, aiCell);
		score -= scoreBoardLine(board, lines[i].first, lines[i].second, humanCell);
	}
	return score;
}

int AI::scoreBoardLine(const Board &board, int lineType, int lineIndex, Board::Cell player)
{
	std::vector<Board::Cell> line;

	line.reserve(Board::Size);
	if (lineType == 0)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
			line.push_back(board.getCell(x, static_cast<std::size_t>(lineIndex)));
	}
	else if (lineType == 1)
	{
		for (std::size_t y = 0; y < Board::Size; ++y)
			line.push_back(board.getCell(static_cast<std::size_t>(lineIndex), y));
	}
	else if (lineType == 2)
	{
		const int diff = lineIndex - static_cast<int>(Board::Size) + 1;
		int x = diff > 0 ? diff : 0;
		int y = diff > 0 ? 0 : -diff;

		while (isInBounds(x, y))
		{
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
			++x;
			++y;
		}
	}
	else if (lineType == 3)
	{
		int x = lineIndex < static_cast<int>(Board::Size)
			? lineIndex
			: static_cast<int>(Board::Size) - 1;
		int y = lineIndex < static_cast<int>(Board::Size)
			? 0
			: lineIndex - static_cast<int>(Board::Size) + 1;

		while (isInBounds(x, y))
		{
			line.push_back(board.getCell(static_cast<std::size_t>(x), static_cast<std::size_t>(y)));
			--x;
			++y;
		}
	}
	if (line.size() < 5)
		return 0;
	return fastEvaluateLine(line, player);
}

int AI::fastEvaluateLine(const std::vector<Board::Cell> &line, Board::Cell player)
{
	const std::uint64_t key = lineCacheKey(line, player);
	const std::unordered_map<std::uint64_t, int>::const_iterator cached = s_lineEvalCache.find(key);
	int score = 0;

	if (cached != s_lineEvalCache.end())
	{
		++s_currentLineEvalCacheHits;
		return cached->second;
	}
	for (std::size_t i = 0; i + 5 <= line.size(); ++i)
		score += scoreLineWindow(line, i, player);
	s_lineEvalCache[key] = score;
	return score;
}

int AI::scoreLineWindow(const std::vector<Board::Cell> &line, std::size_t start, Board::Cell player)
{
	const Board::Cell opponent = opponentOf(player);
	int stones = 0;
	int empty = 0;
	int gaps = 0;

	for (std::size_t i = 0; i < 5; ++i)
	{
		if (line[start + i] == opponent)
			return 0;
		if (line[start + i] == player)
			++stones;
		else
		{
			++empty;
			if (i > 0 && i < 4)
				++gaps;
		}
	}
	const bool openBefore = start > 0 && line[start - 1] == Board::Empty;
	const bool openAfter = start + 5 < line.size() && line[start + 5] == Board::Empty;
	const int openEnds = static_cast<int>(openBefore) + static_cast<int>(openAfter);

	if (stones >= 5)
		return 1000000;
	if (stones == 4 && empty == 1 && openEnds == 2)
		return 300000;
	if (stones == 4 && empty == 1 && openEnds == 1)
		return 80000;
	if (stones == 3 && empty == 2 && openEnds == 2 && gaps <= 1)
		return 14000;
	if (stones == 3 && empty == 2 && openEnds >= 1)
		return gaps > 0 ? 5000 : 3000;
	if (stones == 2 && empty == 3 && openEnds == 2)
		return 700;
	if (stones == 2 && empty == 3 && openEnds == 1)
		return 150;
	if (stones == 1)
		return 8;
	return 0;
}

std::uint64_t AI::lineCacheKey(const std::vector<Board::Cell> &line, Board::Cell player)
{
	std::uint64_t key = 1469598103934665603ULL;

	key ^= static_cast<std::uint64_t>(player);
	key *= 1099511628211ULL;
	key ^= static_cast<std::uint64_t>(line.size());
	key *= 1099511628211ULL;
	for (std::size_t i = 0; i < line.size(); ++i)
	{
		key ^= static_cast<std::uint64_t>(line[i] + 3);
		key *= 1099511628211ULL;
	}
	return key;
}

AI::SearchProfile AI::selectSearchProfile(const GameState &state)
{
	const std::size_t stones = countStones(state.board);

	if (hasTacticalPressure(state))
		return TacticalProfile;
	if (stones >= 45)
		return CrowdedProfile;
	if (stones >= 14)
		return MidgameProfile;
	return EarlyProfile;
}

AI::AdaptiveLimits AI::limitsForProfile(SearchProfile profile)
{
	if (profile == TacticalProfile)
		return AdaptiveLimits{20, 12, 10, 6};
	if (profile == CrowdedProfile)
		return AdaptiveLimits{20, 12, 10, 6};
	if (profile == MidgameProfile)
		return AdaptiveLimits{22, 14, 10, 7};
	return AdaptiveLimits{24, 16, 12, 8};
}

const char *AI::profileName(SearchProfile profile)
{
	if (profile == TacticalProfile)
		return "tactical";
	if (profile == CrowdedProfile)
		return "crowded";
	if (profile == MidgameProfile)
		return "mid";
	return "early";
}

const char *AI::fastPathReasonForMove(const GameState &state, const Move &move)
{
	if (!move.found)
		return "none";
	if (moveCapturesPendingLine(state, move.x, move.y))
		return "pending-endgame-capture-answer";
	if (isImmediateCaptureWin(state.board, move.x, move.y, state.aiCell, state.aiCaptures))
		return "capture-win";
	if (moveWinsImmediately(state, move.x, move.y, state.aiCell, state.aiCaptures))
		return "immediate-win";
	if (state.humanCaptures >= 8 && moveBlocksOpponentCaptureWin(state,
		move.x, move.y, state.aiCell))
		return "block-capture-win";
	if (moveWinsImmediately(state, move.x, move.y, state.humanCell, state.humanCaptures))
		return "block-immediate-win";
	return "tactical";
}

void AI::markFastPath(const char *reason, std::size_t effectiveDepth)
{
	s_currentFastPathUsed = true;
	s_currentFastPathReason = reason;
	if (s_currentMaxEffectiveDepth < effectiveDepth)
		s_currentMaxEffectiveDepth = effectiveDepth;
}

std::size_t AI::countStones(const Board &board)
{
	std::size_t stones = 0;

	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (!board.isEmpty(x, y))
				++stones;
		}
	}
	return stones;
}

bool AI::hasTacticalPressure(const GameState &state)
{
	return state.hasPendingLine
		|| state.aiCaptures >= 8
		|| state.humanCaptures >= 8;
}

std::size_t AI::innerLimitForDepth(int depth)
{
	std::size_t depthLimit;

	if (depth >= 5)
		depthLimit = 6;
	else if (depth >= 3)
		depthLimit = 8;
	else
		depthLimit = 10;
	return std::min(s_currentLimits.searchFinalLimit, depthLimit);
}

void AI::configureSearchProfile(const GameState &state)
{
	s_currentProfile = selectSearchProfile(state);
	s_currentLimits = limitsForProfile(s_currentProfile);
	s_lastProfile = s_currentProfile;
	s_lastRootLimit = s_currentLimits.rootFinalLimit;
	s_lastInnerLimit = s_currentLimits.searchFinalLimit;
}

Board::Cell AI::opponentOf(Board::Cell cell)
{
	if (cell == Board::Black)
		return Board::White;
	if (cell == Board::White)
		return Board::Black;
	return Board::Empty;
}

std::uint64_t AI::computeSearchHash(const SearchState &state)
{
	++s_currentFullHashRecomputations;
	return Zobrist::hash(state.board, state.currentCell,
		state.aiCaptures, state.humanCaptures, state.hasPendingLine,
		state.pendingWinner, state.pendingLine);
}

std::uint64_t AI::computeGameStateHash(const GameState &state, Board::Cell sideToMove)
{
	++s_currentFullHashRecomputations;
	return Zobrist::hash(state.board, sideToMove, state.aiCaptures,
		state.humanCaptures, state.hasPendingLine,
		state.hasPendingLine ? state.humanCell : Board::Empty, state.pendingLine);
}

bool AI::isTimedOut(SearchContext &context)
{
	if (std::chrono::steady_clock::now() >= context.deadline)
	{
		context.timedOut = true;
		return true;
	}
	return false;
}

bool AI::isAlmostTimedOut(SearchContext &context)
{
	if (std::chrono::steady_clock::now() + std::chrono::milliseconds(20) >= context.deadline)
	{
		context.timedOut = true;
		return true;
	}
	return false;
}

AI::Move AI::firstLegalMove(const Board &board, Board::Cell player)
{
	if (isLegalMove(board, Board::Size / 2, Board::Size / 2, player))
		return makeMove(Board::Size / 2, Board::Size / 2);
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (isLegalMove(board, x, y, player))
				return makeMove(x, y);
		}
	}
	return noMove();
}

AI::Move AI::immediateTacticalFallback(const GameState &state)
{
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if ((hasNeighborInRadius(state.board, x, y, 2) || state.hasPendingLine)
				&& moveCapturesPendingLine(state, x, y))
				return makeMove(x, y);
		}
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (hasNeighborInRadius(state.board, x, y, 2)
				&& moveWinsImmediately(state, x, y, state.aiCell, state.aiCaptures))
				return makeMove(x, y);
		}
	}
	for (std::size_t y = 0; y < Board::Size; ++y)
	{
		for (std::size_t x = 0; x < Board::Size; ++x)
		{
			if (hasNeighborInRadius(state.board, x, y, 2)
				&& moveWinsImmediately(state, x, y, state.humanCell, state.humanCaptures)
				&& isLegalMove(state.board, x, y, state.aiCell))
				return makeMove(x, y);
		}
	}
	return noMove();
}

void AI::storeLastSearchStats(int completedDepth, long long elapsedMs,
	const SearchStats &stats, std::size_t candidatesBeforeLimit,
	std::size_t candidatesAfterLimit)
{
	s_lastCompletedDepth = completedDepth;
	s_lastRequestedMaxDepth = s_maxDepth;
	s_lastElapsedMs = elapsedMs;
	s_lastNodes = stats.nodes;
	s_lastCutoffs = stats.cutoffs;
	s_lastTTHits = stats.ttHits;
	s_lastTTStores = stats.ttStores;
	s_lastCandidatesBeforeLimit = candidatesBeforeLimit;
	s_lastCandidatesAfterLimit = candidatesAfterLimit;
	s_lastRawCandidatesGenerated = s_currentRawCandidatesGenerated;
	s_lastRawCandidatesKept = s_currentRawCandidatesKept;
	s_lastExpensiveLegalityChecks = s_currentExpensiveLegalityChecks;
	s_lastDoubleThreeChecks = s_currentDoubleThreeChecks;
	s_lastRootCandidates = s_currentRootCandidates;
	s_lastInnerCandidateTotal = s_currentInnerCandidateTotal;
	s_lastInnerCandidateBatches = s_currentInnerCandidateBatches;
	s_lastLeafEvaluations = s_currentLeafEvaluations;
	s_lastEvaluatorCacheHits = s_currentEvaluatorCacheHits;
	s_lastExtensionsUsed = s_currentExtensionsUsed;
	s_lastQuiescenceNodes = s_currentQuiescenceNodes;
	s_lastMaxEffectiveDepth = s_currentMaxEffectiveDepth;
	s_lastFastPathUsed = s_currentFastPathUsed;
	s_lastStopReason = s_currentStopReason;
	s_lastFastPathReason = s_currentFastPathReason;
	s_lastQuietPosition = s_currentQuietPosition;
	s_lastMoveAnalysisCacheSize = s_moveAnalysisCache.size();
	s_lastMoveAnalysisCacheHits = s_currentMoveAnalysisCacheHits;
	s_lastMoveAnalysisCacheMisses = s_currentMoveAnalysisCacheMisses;
	s_lastDoubleThreeChecksAvoided = s_currentDoubleThreeChecksAvoided;
	s_lastCaptureChecksAvoided = s_currentCaptureChecksAvoided;
	s_lastFullHashRecomputations = s_currentFullHashRecomputations;
	s_lastIncrementalHashUpdates = s_currentIncrementalHashUpdates;
	s_lastLineEvalCacheHits = s_currentLineEvalCacheHits;
	s_lastTacticalMapBuilds = s_currentTacticalMapBuilds;
	s_lastTacticalMapHits = s_currentTacticalMapHits;
	s_lastTacticalMapWinCells = s_currentTacticalMapWinCells;
	s_lastTacticalMapBlockCells = s_currentTacticalMapBlockCells;
	s_lastTacticalMapCaptureCells = s_currentTacticalMapCaptureCells;
	s_lastTacticalMapOpenFourCells = s_currentTacticalMapOpenFourCells;
	s_lastTacticalClassificationsAvoided = s_currentTacticalClassificationsAvoided;
}

void AI::resetCandidateMetrics()
{
	s_currentRawCandidatesGenerated = 0;
	s_currentRawCandidatesKept = 0;
	s_currentExpensiveLegalityChecks = 0;
	s_currentDoubleThreeChecks = 0;
	s_currentRootCandidates = 0;
	s_currentInnerCandidateTotal = 0;
	s_currentInnerCandidateBatches = 0;
	s_currentLeafEvaluations = 0;
	s_currentEvaluatorCacheHits = 0;
	s_currentExtensionsUsed = 0;
	s_currentQuiescenceNodes = 0;
	s_currentMaxEffectiveDepth = 0;
	s_currentFastPathUsed = false;
	s_currentStopReason = "not-started";
	s_currentFastPathReason = "none";
	s_currentQuietPosition = true;
	s_currentMoveAnalysisCacheHits = 0;
	s_currentMoveAnalysisCacheMisses = 0;
	s_currentDoubleThreeChecksAvoided = 0;
	s_currentCaptureChecksAvoided = 0;
	s_currentFullHashRecomputations = 0;
	s_currentIncrementalHashUpdates = 0;
	s_currentLineEvalCacheHits = 0;
	s_currentTacticalMapBuilds = 0;
	s_currentTacticalMapHits = 0;
	s_currentTacticalMapWinCells = 0;
	s_currentTacticalMapBlockCells = 0;
	s_currentTacticalMapCaptureCells = 0;
	s_currentTacticalMapOpenFourCells = 0;
	s_currentTacticalClassificationsAvoided = 0;
	s_lastRawCandidatesGenerated = 0;
	s_lastRequestedMaxDepth = 0;
	s_lastRawCandidatesKept = 0;
	s_lastExpensiveLegalityChecks = 0;
	s_lastDoubleThreeChecks = 0;
	s_lastRootCandidates = 0;
	s_lastInnerCandidateTotal = 0;
	s_lastInnerCandidateBatches = 0;
	s_lastLeafEvaluations = 0;
	s_lastEvaluatorCacheHits = 0;
	s_lastExtensionsUsed = 0;
	s_lastQuiescenceNodes = 0;
	s_lastMaxEffectiveDepth = 0;
	s_lastFastPathUsed = false;
	s_lastStopReason = "not-started";
	s_lastFastPathReason = "none";
	s_lastQuietPosition = true;
	s_lastMoveAnalysisCacheSize = 0;
	s_lastMoveAnalysisCacheHits = 0;
	s_lastMoveAnalysisCacheMisses = 0;
	s_lastDoubleThreeChecksAvoided = 0;
	s_lastCaptureChecksAvoided = 0;
	s_lastFullHashRecomputations = 0;
	s_lastIncrementalHashUpdates = 0;
	s_lastLineEvalCacheHits = 0;
	s_lastTacticalMapBuilds = 0;
	s_lastTacticalMapHits = 0;
	s_lastTacticalMapWinCells = 0;
	s_lastTacticalMapBlockCells = 0;
	s_lastTacticalMapCaptureCells = 0;
	s_lastTacticalMapOpenFourCells = 0;
	s_lastTacticalClassificationsAvoided = 0;
}

void AI::recordRootCandidates(std::size_t count)
{
	s_currentRootCandidates = count;
}

void AI::recordInnerCandidates(std::size_t count)
{
	s_currentInnerCandidateTotal += count;
	++s_currentInnerCandidateBatches;
}

void AI::recordEffectiveDepth(int ply)
{
	if (ply > static_cast<int>(s_currentMaxEffectiveDepth))
		s_currentMaxEffectiveDepth = static_cast<std::size_t>(ply);
}

const char *AI::categoryName(int category)
{
	if (category >= 100)
	{
		if (category >= ANSWER_PENDING_CAPTURE)
			return "answer-pending-capture";
		if (category >= WIN_NOW)
			return "win-now";
		if (category >= CAPTURE_WIN_NOW)
			return "capture-win-now";
		return "block-win-now";
	}
	if (category >= BLOCK_CAPTURE_WIN)
		return "block-capture-win";
	if (category >= CREATE_OPEN_FOUR)
		return "open-four";
	if (category >= CREATE_CLOSED_FOUR)
		return "closed-four";
	if (category >= BLOCK_OPEN_FOUR)
		return "block-open-four";
	if (category >= CREATE_DOUBLE_THREAT)
		return "double-threat";
	if (category >= CAPTURE)
		return "capture";
	if (category >= CREATE_OPEN_THREE)
		return "open-three";
	return "normal";
}

void AI::printDebug(int maxDepth, int completedDepth, long long timeLimitMs,
	const std::vector<ScoredMove> &moves, const Move &chosen, long long nodes,
	long long cutoffs, const SearchStats &stats, bool timedOut, long long elapsedMs)
{
	const std::size_t limit = moves.size() < 5 ? moves.size() : 5;
	std::size_t urgentCount = 0;

	if (!s_debugEnabled)
		return;
	for (std::size_t i = 0; i < moves.size(); ++i)
	{
		if (moves[i].urgent)
			++urgentCount;
	}

	std::cout << "AI max depth requested: " << maxDepth << std::endl;
	std::cout << "AI completed depth: " << completedDepth << std::endl;
	std::cout << "AI max effective depth: " << s_currentMaxEffectiveDepth << std::endl;
	std::cout << "AI stop reason: " << s_currentStopReason << std::endl;
	std::cout << "AI fast path: " << (s_currentFastPathUsed ? "yes" : "no")
		<< " reason=" << s_currentFastPathReason << std::endl;
	std::cout << "AI time budget: " << timeLimitMs << " ms" << std::endl;
	std::cout << "AI profile: " << profileName(s_currentProfile)
		<< " root-limit=" << s_currentLimits.rootFinalLimit
		<< " inner-limit=" << s_currentLimits.searchFinalLimit << std::endl;
	std::cout << "AI position class: "
		<< (s_currentQuietPosition ? "quiet" : "tactical") << std::endl;
	std::cout << "AI candidates after limiting: " << moves.size() << std::endl;
	std::cout << "AI urgent candidates preserved: " << urgentCount << std::endl;
	std::cout << "AI root candidates: " << s_currentRootCandidates << std::endl;
	std::cout << "AI avg inner candidates: "
		<< (s_currentInnerCandidateBatches == 0 ? 0
			: static_cast<int>((s_currentInnerCandidateTotal
				+ s_currentInnerCandidateBatches / 2) / s_currentInnerCandidateBatches))
		<< std::endl;
	std::cout << "AI leaf evaluations: " << s_currentLeafEvaluations << std::endl;
	std::cout << "AI evaluator cache hits: " << s_currentEvaluatorCacheHits << std::endl;
	std::cout << "AI line eval cache hits: " << s_currentLineEvalCacheHits << std::endl;
	std::cout << "AI extensions used: " << s_currentExtensionsUsed << std::endl;
	std::cout << "AI quiescence nodes: " << s_currentQuiescenceNodes << std::endl;
	std::cout << "AI move analysis cache size: " << s_moveAnalysisCache.size() << std::endl;
	std::cout << "AI move analysis cache hits: " << s_currentMoveAnalysisCacheHits << std::endl;
	std::cout << "AI move analysis cache misses: " << s_currentMoveAnalysisCacheMisses << std::endl;
	std::cout << "AI double-three checks avoided: " << s_currentDoubleThreeChecksAvoided << std::endl;
	std::cout << "AI capture checks avoided: " << s_currentCaptureChecksAvoided << std::endl;
	std::cout << "AI full hash recomputations: " << s_currentFullHashRecomputations << std::endl;
	std::cout << "AI incremental hash updates: " << s_currentIncrementalHashUpdates << std::endl;
	std::cout << "AI tactical map builds: " << s_currentTacticalMapBuilds << std::endl;
	std::cout << "AI tactical map hits: " << s_currentTacticalMapHits << std::endl;
	std::cout << "AI tactical map cells win/block/capture/open-four: "
		<< s_currentTacticalMapWinCells << "/"
		<< s_currentTacticalMapBlockCells << "/"
		<< s_currentTacticalMapCaptureCells << "/"
		<< s_currentTacticalMapOpenFourCells << std::endl;
	std::cout << "AI tactical classifications avoided: "
		<< s_currentTacticalClassificationsAvoided << std::endl;
	std::cout << "AI nodes searched: " << nodes << std::endl;
	std::cout << "AI alpha-beta cutoffs: " << cutoffs << std::endl;
	std::cout << "AI TT size: " << s_transpositionTable.size() << std::endl;
	std::cout << "AI TT hits: " << stats.ttHits << std::endl;
	std::cout << "AI TT exact hits: " << stats.ttExactHits << std::endl;
	std::cout << "AI TT cutoffs: " << stats.ttCutoffs << std::endl;
	std::cout << "AI TT stores: " << stats.ttStores << std::endl;
	std::cout << "AI timeout: " << (timedOut ? "yes" : "no") << std::endl;
	for (std::size_t i = 0; i < limit; ++i)
	{
		std::cout << "  #" << i + 1 << " coordinate=(" << moves[i].x << ", "
			<< moves[i].y << ") category=" << categoryName(moves[i].category)
			<< " evaluator=" << moves[i].evaluatorScore
			<< " ordering=" << moves[i].orderingScore
			<< " score=" << moves[i].score << std::endl;
	}
	if (chosen.found)
		std::cout << "AI chosen: coordinate=(" << chosen.x << ", " << chosen.y << ")";
	else
		std::cout << "AI chosen: none";
	std::cout << " elapsed-ms=" << elapsedMs << std::endl;
}

void AI::printDepthComplete(int depth, const std::vector<ScoredMove> &moves,
	long long nodes, long long cutoffs)
{
	if (!s_debugEnabled || moves.empty())
		return;
	std::cout << "Depth " << depth << " complete: coordinate=(" << moves[0].x
		<< ", " << moves[0].y << ") score=" << moves[0].score
		<< " nodes=" << nodes << " cutoffs=" << cutoffs << std::endl;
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
