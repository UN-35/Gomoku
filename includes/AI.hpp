#ifndef AI_HPP
# define AI_HPP

# include "Board.hpp"
# include "Rules.hpp"

# include <chrono>
# include <array>
# include <cstddef>
# include <cstdint>
# include <unordered_map>
# include <vector>

class AI
{
public:
	struct Move
	{
		std::size_t x;
		std::size_t y;
		bool found;
	};

	struct ScoredMove
	{
		std::size_t x;
		std::size_t y;
		int score;
		int evaluatorScore;
		int orderingScore;
		int category;
		bool urgent;
	};

	struct GameState
	{
		const Board &board;
		Board::Cell aiCell;
		Board::Cell humanCell;
		std::size_t aiCaptures;
		std::size_t humanCaptures;
		bool hasPendingLine;
		std::vector<Rules::Position> pendingLine;
		std::uint64_t currentHash = 0;
		bool hasHash = false;
	};

	static Move findBestMove(const GameState &state);
	static std::vector<Move> generateCandidateMoves(const GameState &state, Board::Cell player);
	static std::vector<ScoredMove> orderAndLimitCandidates(const GameState &state, Board::Cell player,
		std::size_t limit);
	static void setMaxDepth(int depth);
	static int getMaxDepth();
	static void setSearchDepth(int depth);
	static int getSearchDepth();
	static void setTimeLimitMs(long long milliseconds);
	static long long getTimeLimitMs();
	static void setRootCandidateLimit(std::size_t limit);
	static std::size_t getRootCandidateLimit();
	static void setSearchCandidateLimit(std::size_t limit);
	static std::size_t getSearchCandidateLimit();
	static void setDebugEnabled(bool enabled);
	static bool isDebugEnabled();
	static void setValidationEnabled(bool enabled);
	static bool isValidationEnabled();
	static int getLastCompletedDepth();
	static int getLastRequestedMaxDepth();
	static long long getLastElapsedMs();
	static long long getLastNodes();
	static long long getLastCutoffs();
	static long long getLastTTHits();
	static long long getLastTTStores();
	static std::size_t getLastCandidatesBeforeLimit();
	static std::size_t getLastCandidatesAfterLimit();
	static std::size_t getLastRawCandidatesGenerated();
	static std::size_t getLastRawCandidatesKept();
	static std::size_t getLastExpensiveLegalityChecks();
	static std::size_t getLastDoubleThreeChecks();
	static std::size_t getLastRootCandidates();
	static double getLastAverageInnerCandidates();
	static std::size_t getLastLeafEvaluations();
	static std::size_t getLastEvaluatorCacheHits();
	static const char *getLastProfileName();
	static std::size_t getLastRootLimit();
	static std::size_t getLastInnerLimit();
	static std::size_t getLastExtensionsUsed();
	static std::size_t getLastQuiescenceNodes();
	static std::size_t getLastMaxEffectiveDepth();
	static bool wasLastExtensionUsed();
	static bool wasLastQuiescenceUsed();
	static bool wasLastFastPathUsed();
	static const char *getLastStopReason();
	static const char *getLastFastPathReason();
	static const char *getLastPositionClass();
	static bool debugApplyUndoRestores(const GameState &state, const Move &move);
	static std::size_t getLastMoveAnalysisCacheSize();
	static std::size_t getLastMoveAnalysisCacheHits();
	static std::size_t getLastMoveAnalysisCacheMisses();
	static std::size_t getLastDoubleThreeChecksAvoided();
	static std::size_t getLastCaptureChecksAvoided();
	static std::size_t getLastFullHashRecomputations();
	static std::size_t getLastIncrementalHashUpdates();
	static std::size_t getLastLineEvalCacheHits();
	static std::size_t getLastTacticalMapBuilds();
	static std::size_t getLastTacticalMapHits();
	static std::size_t getLastTacticalMapWinCells();
	static std::size_t getLastTacticalMapBlockCells();
	static std::size_t getLastTacticalMapCaptureCells();
	static std::size_t getLastTacticalMapOpenFourCells();
	static std::size_t getLastTacticalClassificationsAvoided();
	static bool debugCachedLegalMatches(const GameState &state, const Move &move);
	static bool debugHashApplyUndoRestores(const GameState &state, const Move &move);
	static int debugEvaluatePosition(const GameState &state);

private:
	struct SearchState
	{
		Board board;
		Board::Cell aiCell;
		Board::Cell humanCell;
		Board::Cell currentCell;
		Board::Cell winner;
		std::size_t aiCaptures;
		std::size_t humanCaptures;
		bool hasPendingLine;
		Board::Cell pendingWinner;
		std::vector<Rules::Position> pendingLine;
		std::uint64_t currentHash;
		int evaluationScore;
	};

	struct SearchStats
	{
		long long nodes;
		long long cutoffs;
		long long ttHits;
		long long ttExactHits;
		long long ttCutoffs;
		long long ttStores;
	};

	struct SearchContext
	{
		std::chrono::steady_clock::time_point deadline;
		bool timedOut;
	};

	enum BoundType
	{
		Exact,
		Lower,
		Upper
	};

	enum TacticalCategory
	{
		NORMAL = 10,
		CREATE_OPEN_THREE = 40,
		CAPTURE = 50,
		CREATE_DOUBLE_THREAT = 60,
		BLOCK_OPEN_FOUR = 70,
		CREATE_OPEN_FOUR = 80,
		BLOCK_CAPTURE_WIN = 90,
		BLOCK_WIN_NOW = 100,
		CAPTURE_WIN_NOW = 110,
		WIN_NOW = 120,
		ANSWER_PENDING_CAPTURE = 130,
		CREATE_CLOSED_FOUR = 75
	};

	enum CandidateMode
	{
		RootMode,
		SearchMode,
		ForcingMode
	};

	enum SearchProfile
	{
		EarlyProfile,
		MidgameProfile,
		CrowdedProfile,
		TacticalProfile
	};

	struct AdaptiveLimits
	{
		std::size_t rootRawLimit;
		std::size_t rootFinalLimit;
		std::size_t searchRawLimit;
		std::size_t searchFinalLimit;
	};

	struct TTEntry
	{
		std::uint64_t hash;
		int depth;
		int score;
		BoundType bound;
		Move bestMove;
	};

	struct RawCandidate
	{
		std::size_t x;
		std::size_t y;
		int score;
		bool urgent;
	};

	struct UndoInfo
	{
		Board::Cell placedCell;
		Board::Cell previousCurrentCell;
		Board::Cell previousWinner;
		std::size_t previousAiCaptures;
		std::size_t previousHumanCaptures;
		bool previousHasPendingLine;
		Board::Cell previousPendingWinner;
		std::vector<Rules::Position> previousPendingLine;
		std::vector<Rules::Position> capturedStones;
		std::uint64_t previousHash;
		int previousEvaluationScore;
	};

	struct MoveAnalysis
	{
		bool legal;
		bool doubleThreeIllegal;
		bool wouldCapture;
		std::size_t capturedCount;
		int category;
		int quickScore;
		int orderingScore;
		std::vector<Rules::Position> captures;
	};

	struct TacticalMapCell
	{
		bool neighbor;
		bool winNow;
		bool blockWinNow;
		bool capture;
		bool captureWin;
		bool blockCaptureWin;
		bool createOpenFour;
		bool blockOpenFour;
		bool pendingAnswer;
		int category;
		std::size_t capturedCount;
		std::vector<Rules::Position> captures;
	};

	struct TacticalMap
	{
		std::array<TacticalMapCell, Board::Size * Board::Size> cells;
		std::size_t winCells;
		std::size_t blockCells;
		std::size_t captureCells;
		std::size_t openFourCells;
	};

	static bool isLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool isLegalMoveCounted(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool isOfficialLegalMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool hasPendingCaptureAnswer(const GameState &state);
	static void validateReturnedMove(const GameState &state, const Move &move, const char *context);
	static void validateAcceptedCandidate(const GameState &state, const Move &move,
		const MoveAnalysis &analysis);
	static void validateCachedAnalysis(const GameState &state, const Move &move,
		const MoveAnalysis &analysis);
	static void validateTacticalMap(const GameState &state, Board::Cell player,
		const TacticalMap &map);
	static void validationFailure(const GameState &state, const char *message,
		std::size_t x, std::size_t y);
	static void printBoard(const Board &board);
	static bool moveWinsImmediately(const GameState &state, std::size_t x, std::size_t y, Board::Cell cell, std::size_t captures);
	static bool moveCapturesPendingLine(const GameState &state, std::size_t x, std::size_t y);
	static bool hasNeighborInRadius(const Board &board, std::size_t x, std::size_t y, int radius);
	static bool isBoardEmpty(const Board &board);
	static void addCandidate(std::vector<Move> &moves, const Board &board, std::size_t x, std::size_t y, Board::Cell player);
	static std::vector<Move> generateCandidateMoves(const GameState &state, Board::Cell player,
		SearchContext &context, std::size_t rawLimit, CandidateMode mode);
	static std::vector<Move> validateRawCandidates(const GameState &state, Board::Cell player,
		const std::vector<RawCandidate> &rawCandidates, SearchContext &context);
	static std::uint64_t moveAnalysisKey(const GameState &state, std::size_t x, std::size_t y);
	static const MoveAnalysis &analyzeMove(const GameState &state, const Move &move, CandidateMode mode);
	static MoveAnalysis computeMoveAnalysis(const GameState &state, const Move &move, CandidateMode mode);
	static const TacticalMap &getTacticalMap(const GameState &state, Board::Cell player);
	static TacticalMap buildTacticalMap(const GameState &state, Board::Cell player);
	static std::uint64_t tacticalMapKey(const GameState &state, Board::Cell player);
	static const TacticalMapCell &tacticalMapCell(const GameState &state,
		Board::Cell player, std::size_t x, std::size_t y);
	static std::vector<RawCandidate> generateRawCandidates(const GameState &state,
		Board::Cell player, SearchContext &context, std::size_t rawLimit, CandidateMode mode);
	static void addRawCandidate(std::vector<RawCandidate> &candidates, std::size_t x,
		std::size_t y, int score, bool urgent);
	static int rawCandidateScore(const Board &board, std::size_t x, std::size_t y,
		Board::Cell player, Board::Cell opponent);
	static int adjacentCapturePatternScore(const Board &board, std::size_t x,
		std::size_t y, Board::Cell player);
	static void addUrgentRawCandidates(const GameState &state, Board::Cell player,
		std::vector<RawCandidate> &rawCandidates, SearchContext &context, CandidateMode mode);
	static bool moveBlocksOpponentCaptureWin(const GameState &state, std::size_t x,
		std::size_t y, Board::Cell player);
	static std::vector<ScoredMove> orderAndLimitCandidates(const GameState &state,
		const std::vector<Move> &candidates, std::size_t limit, SearchContext &context,
		CandidateMode mode);
	static std::vector<ScoredMove> scoreCandidates(const GameState &state, const std::vector<Move> &candidates);
	static std::vector<ScoredMove> scoreCandidates(const GameState &state,
		const std::vector<Move> &candidates, SearchContext &context, CandidateMode mode);
	static int scoreMove(const GameState &state, const Move &move);
	static int evaluatorScoreForMove(const GameState &state, const Move &move);
	static int quickMoveScore(const GameState &state, const Move &move, int category);
	static int categoryForMove(const GameState &state, const Move &move);
	static int searchCategoryForMove(const GameState &state, const Move &move);
	static bool isUrgentCategory(int category);
	static bool isForcingCategory(int category);
	static bool isExtensionCategory(int category);
	static bool isQuietPosition(const GameState &state, Board::Cell sideToMove);
	static bool hasOpenFourThreat(const GameState &state, Board::Cell player);
	static bool isImmediateFiveWin(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static bool isImmediateCaptureWin(const Board &board, std::size_t x, std::size_t y,
		Board::Cell cell, std::size_t captures);
	static bool hasImmediateFiveThreat(const GameState &state, Board::Cell player);
	static bool hasImmediateCaptureWinThreat(const GameState &state, Board::Cell player,
		std::size_t captures);
	static bool blocksOpponentOpenFour(const GameState &state, const Move &move);
	static bool blocksOpponentCaptureWin(const GameState &state, const Move &move);
	static bool createsDoubleThreat(const GameState &state, const Move &move);
	static bool createsCaptureOpportunity(const Board &board, std::size_t x, std::size_t y,
		Board::Cell cell);
	static bool hasVulnerablePair(const Board &board, Board::Cell player);
	static int countOpenThreeThreats(const Board &board, std::size_t x, std::size_t y,
		Board::Cell cell);
	static int lineCategoryAfterMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static int countDirection(const Board &board, int x, int y, int dx, int dy, Board::Cell cell);
	static bool isInBounds(int x, int y);
	static int centerScore(std::size_t x, std::size_t y);
	static const char *categoryName(int category);
	static std::vector<ScoredMove> searchRootMoves(const SearchState &state,
		const std::vector<ScoredMove> &orderedMoves, SearchStats &stats, SearchContext &context, int depth);
	static int negamax(SearchState &state, int depth, int alpha, int beta, SearchStats &stats,
		SearchContext &context, int extensionCount, int ply);
	static int quiescence(SearchState &state, int alpha, int beta,
		SearchStats &stats, SearchContext &context, int extensionCount, int ply);
	static bool probeTransposition(const SearchState &state, int depth, int &alpha, int &beta,
		int &score, Move &bestMove, SearchStats &stats);
	static void storeTransposition(const SearchState &state, int depth, int score,
		int originalAlpha, int beta, const Move &bestMove, SearchStats &stats);
	static void promoteBestMove(std::vector<ScoredMove> &moves, const Move &bestMove);
	static SearchState applyMoveToState(const SearchState &state, const Move &move);
	static void applySearchMove(SearchState &state, const Move &move, UndoInfo &undo);
	static void undoSearchMove(SearchState &state, const Move &move, const UndoInfo &undo);
	static bool searchStatesEqual(const SearchState &left, const SearchState &right);
	static Board applyMove(const Board &board, std::size_t x, std::size_t y, Board::Cell cell);
	static GameState toGameState(const SearchState &state, Board::Cell player);
	static SearchState toSearchState(const GameState &state);
	static int evaluateTerminal(const SearchState &state);
	static int evaluateLeaf(const SearchState &state, int color);
	static int fastEvaluatePosition(const SearchState &state);
	static int fastEvaluatePlayer(const Board &board, Board::Cell player);
	static int scoreAffectedLines(const Board &board, Board::Cell aiCell,
		Board::Cell humanCell, const std::vector<Rules::Position> &positions);
	static int scoreBoardLine(const Board &board, int lineType, int lineIndex,
		Board::Cell player);
	static int fastEvaluateLine(const std::vector<Board::Cell> &line, Board::Cell player);
	static int scoreLineWindow(const std::vector<Board::Cell> &line, std::size_t start, Board::Cell player);
	static std::uint64_t lineCacheKey(const std::vector<Board::Cell> &line, Board::Cell player);
	static SearchProfile selectSearchProfile(const GameState &state);
	static AdaptiveLimits limitsForProfile(SearchProfile profile);
	static const char *profileName(SearchProfile profile);
	static const char *fastPathReasonForMove(const GameState &state, const Move &move);
	static void markFastPath(const char *reason, std::size_t effectiveDepth);
	static std::size_t countStones(const Board &board);
	static bool hasTacticalPressure(const GameState &state);
	static std::size_t innerLimitForDepth(int depth);
	static void configureSearchProfile(const GameState &state);
	static Board::Cell opponentOf(Board::Cell cell);
	static std::uint64_t computeSearchHash(const SearchState &state);
	static std::uint64_t computeGameStateHash(const GameState &state, Board::Cell sideToMove);
	static bool isTimedOut(SearchContext &context);
	static bool isAlmostTimedOut(SearchContext &context);
	static Move firstLegalMove(const Board &board, Board::Cell player);
	static Move immediateTacticalFallback(const GameState &state);
	static void storeLastSearchStats(int completedDepth, long long elapsedMs,
		const SearchStats &stats, std::size_t candidatesBeforeLimit,
		std::size_t candidatesAfterLimit);
	static void resetCandidateMetrics();
	static void recordRootCandidates(std::size_t count);
	static void recordInnerCandidates(std::size_t count);
	static void recordEffectiveDepth(int ply);
	static void printDebug(int maxDepth, int completedDepth, long long timeLimitMs,
		const std::vector<ScoredMove> &moves, const Move &chosen, long long nodes,
		long long cutoffs, const SearchStats &stats, bool timedOut, long long elapsedMs);
	static void printDepthComplete(int depth, const std::vector<ScoredMove> &moves,
		long long nodes, long long cutoffs);
	static Move makeMove(std::size_t x, std::size_t y);
	static Move noMove();
	static int s_maxDepth;
	static long long s_timeLimitMs;
	static std::size_t s_rootCandidateLimit;
	static std::size_t s_searchCandidateLimit;
	static bool s_debugEnabled;
	static bool s_validationEnabled;
	static int s_lastCompletedDepth;
	static int s_lastRequestedMaxDepth;
	static long long s_lastElapsedMs;
	static long long s_lastNodes;
	static long long s_lastCutoffs;
	static long long s_lastTTHits;
	static long long s_lastTTStores;
	static std::size_t s_lastCandidatesBeforeLimit;
	static std::size_t s_lastCandidatesAfterLimit;
	static std::size_t s_lastRawCandidatesGenerated;
	static std::size_t s_lastRawCandidatesKept;
	static std::size_t s_lastExpensiveLegalityChecks;
	static std::size_t s_lastDoubleThreeChecks;
	static std::size_t s_lastRootCandidates;
	static std::size_t s_lastInnerCandidateTotal;
	static std::size_t s_lastInnerCandidateBatches;
	static std::size_t s_lastLeafEvaluations;
	static std::size_t s_lastEvaluatorCacheHits;
	static std::size_t s_lastExtensionsUsed;
	static std::size_t s_lastQuiescenceNodes;
	static std::size_t s_lastMaxEffectiveDepth;
	static bool s_lastFastPathUsed;
	static const char *s_lastStopReason;
	static const char *s_lastFastPathReason;
	static bool s_lastQuietPosition;
	static SearchProfile s_currentProfile;
	static AdaptiveLimits s_currentLimits;
	static SearchProfile s_lastProfile;
	static std::size_t s_lastRootLimit;
	static std::size_t s_lastInnerLimit;
	static std::size_t s_currentRawCandidatesGenerated;
	static std::size_t s_currentRawCandidatesKept;
	static std::size_t s_currentExpensiveLegalityChecks;
	static std::size_t s_currentDoubleThreeChecks;
	static std::size_t s_currentRootCandidates;
	static std::size_t s_currentInnerCandidateTotal;
	static std::size_t s_currentInnerCandidateBatches;
	static std::size_t s_currentLeafEvaluations;
	static std::size_t s_currentEvaluatorCacheHits;
	static std::size_t s_currentExtensionsUsed;
	static std::size_t s_currentQuiescenceNodes;
	static std::size_t s_currentMaxEffectiveDepth;
	static bool s_currentFastPathUsed;
	static const char *s_currentStopReason;
	static const char *s_currentFastPathReason;
	static bool s_currentQuietPosition;
	static std::unordered_map<std::uint64_t, TTEntry> s_transpositionTable;
	static std::unordered_map<std::uint64_t, int> s_evaluationCache;
	static std::unordered_map<std::uint64_t, MoveAnalysis> s_moveAnalysisCache;
	static std::size_t s_lastMoveAnalysisCacheSize;
	static std::size_t s_lastMoveAnalysisCacheHits;
	static std::size_t s_lastMoveAnalysisCacheMisses;
	static std::size_t s_lastDoubleThreeChecksAvoided;
	static std::size_t s_lastCaptureChecksAvoided;
	static std::size_t s_lastFullHashRecomputations;
	static std::size_t s_lastIncrementalHashUpdates;
	static std::size_t s_currentMoveAnalysisCacheHits;
	static std::size_t s_currentMoveAnalysisCacheMisses;
	static std::size_t s_currentDoubleThreeChecksAvoided;
	static std::size_t s_currentCaptureChecksAvoided;
	static std::size_t s_currentFullHashRecomputations;
	static std::size_t s_currentIncrementalHashUpdates;
	static std::unordered_map<std::uint64_t, int> s_lineEvalCache;
	static std::size_t s_lastLineEvalCacheHits;
	static std::size_t s_currentLineEvalCacheHits;
	static std::unordered_map<std::uint64_t, TacticalMap> s_tacticalMapCache;
	static std::size_t s_lastTacticalMapBuilds;
	static std::size_t s_lastTacticalMapHits;
	static std::size_t s_lastTacticalMapWinCells;
	static std::size_t s_lastTacticalMapBlockCells;
	static std::size_t s_lastTacticalMapCaptureCells;
	static std::size_t s_lastTacticalMapOpenFourCells;
	static std::size_t s_lastTacticalClassificationsAvoided;
	static std::size_t s_currentTacticalMapBuilds;
	static std::size_t s_currentTacticalMapHits;
	static std::size_t s_currentTacticalMapWinCells;
	static std::size_t s_currentTacticalMapBlockCells;
	static std::size_t s_currentTacticalMapCaptureCells;
	static std::size_t s_currentTacticalMapOpenFourCells;
	static std::size_t s_currentTacticalClassificationsAvoided;
};

#endif
