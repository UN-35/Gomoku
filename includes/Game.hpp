#ifndef GAME_HPP
# define GAME_HPP

# include "AI.hpp"
# include "Board.hpp"
# include "Rules.hpp"
# include "UI.hpp"

# include <SFML/Graphics.hpp>
# include <cstddef>
# include <string>
# include <vector>

class Game
{
public:
	Game();

	void run();

private:
	enum GameMode
	{
		HumanVsHuman,
		HumanVsAI
	};

	void processEvents();
	void handleMouseClick(const sf::Event::MouseButtonEvent &mouseButton);
	void handleKeyPress(const sf::Event::KeyEvent &key);
	bool playMove(std::size_t x, std::size_t y, bool printDebug);
	void maybePlayAI();
	void playAI();
	void toggleGameMode();
	void suggestMove();
	void clearSuggestion();
	void setFeedback(const std::string &message);
	bool hasActiveFeedback() const;
	UI::StatusPanel buildStatusPanel() const;
	std::string formatCoordinate(std::size_t x, std::size_t y) const;
	Board::Cell opponentOf(Board::Cell cell) const;
	bool isDoubleThreeMoveLegal(std::size_t x, std::size_t y, int &freeThrees, std::vector<Rules::Position> &captures) const;
	void printMoveAttempt(std::size_t x, std::size_t y, int freeThrees, std::size_t captures, bool legal) const;
	void showIllegalDoubleThree(std::size_t x, std::size_t y, int freeThrees);
	void clearForDebugSetup();
	void setupIllegalDoubleThree();
	void setupSingleFreeThree();
	void setupBlockedThree();
	void setupDoubleThreeByCapture();
	void applyCaptures(const std::vector<Rules::Position> &captures);
	void handleAlignmentAfterMove(std::size_t x, std::size_t y);
	void resolvePendingWin(const std::vector<Rules::Position> &captures);
	void clearPendingWin();
	std::size_t &captureCountFor(Board::Cell cell);
	void restart();
	void switchTurn();
	void updateWindowTitle();
	void render();

	Board m_board;
	UI m_ui;
	sf::RenderWindow m_window;
	GameMode m_gameMode;
	Board::Cell m_currentTurn;
	Board::Cell m_winner;
	std::size_t m_blackCaptures;
	std::size_t m_whiteCaptures;
	long long m_lastAIThinkingMs;
	int m_lastAICompletedDepth;
	std::size_t m_lastAIEffectiveDepth;
	std::string m_lastAIStopReason;
	std::string m_lastAIFastPathReason;
	bool m_hasSuggestion;
	std::size_t m_suggestionX;
	std::size_t m_suggestionY;
	long long m_lastSuggestionMs;
	int m_lastSuggestionDepth;
	std::size_t m_lastSuggestionEffectiveDepth;
	std::string m_lastSuggestionStopReason;
	std::string m_lastSuggestionFastPathReason;
	std::string m_feedbackMessage;
	sf::Clock m_feedbackClock;
	bool m_debugOverlay;
	bool m_pendingWin;
	Board::Cell m_pendingWinner;
	std::vector<Rules::Position> m_pendingLine;
	bool m_gameOver;
};

#endif
