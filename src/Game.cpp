#include "Game.hpp"

#include "AI.hpp"
#include "Rules.hpp"

#include <chrono>
#include <iostream>
#include <string>
#include <vector>

static std::string cellName(Board::Cell cell)
{
	if (cell == Board::Black)
		return "Black";
	if (cell == Board::White)
		return "White";
	return "Empty";
}

Game::Game()
	: m_board(),
	  m_ui(),
	  m_window(sf::VideoMode(1040, 760), "Gomoku", sf::Style::Titlebar | sf::Style::Close),
	  m_gameMode(HumanVsHuman),
	  m_currentTurn(Board::Black),
	  m_winner(Board::Empty),
	  m_blackCaptures(0),
	  m_whiteCaptures(0),
	  m_lastAIThinkingMs(0),
	  m_lastAICompletedDepth(0),
	  m_lastAIEffectiveDepth(0),
	  m_lastAIStopReason("none"),
	  m_lastAIFastPathReason("none"),
	  m_hasSuggestion(false),
	  m_suggestionX(0),
	  m_suggestionY(0),
	  m_lastSuggestionMs(0),
	  m_lastSuggestionDepth(0),
	  m_lastSuggestionEffectiveDepth(0),
	  m_lastSuggestionStopReason("none"),
	  m_lastSuggestionFastPathReason("none"),
	  m_feedbackMessage(),
	  m_feedbackClock(),
	  m_debugOverlay(false),
	  m_pendingWin(false),
	  m_pendingWinner(Board::Empty),
	  m_pendingLine(),
	  m_gameOver(false)
{
	m_window.setFramerateLimit(60);
	updateWindowTitle();
}

void Game::run()
{
	while (m_window.isOpen())
	{
		processEvents();
		render();
	}
}

void Game::processEvents()
{
	sf::Event event;

	while (m_window.pollEvent(event))
	{
		if (event.type == sf::Event::Closed)
			m_window.close();
		else if (event.type == sf::Event::MouseButtonPressed)
			handleMouseClick(event.mouseButton);
		else if (event.type == sf::Event::KeyPressed)
			handleKeyPress(event.key);
	}
}

void Game::handleMouseClick(const sf::Event::MouseButtonEvent &mouseButton)
{
	std::size_t x;
	std::size_t y;

	if (mouseButton.button != sf::Mouse::Left)
		return;
	if (m_gameOver)
		return;
	if (m_gameMode == HumanVsAI && m_currentTurn == Board::White)
		return;
	if (!m_ui.mouseToBoard(sf::Vector2i(mouseButton.x, mouseButton.y), x, y))
	{
		setFeedback("Illegal move: outside board");
		return;
	}
	if (!m_board.isEmpty(x, y))
	{
		setFeedback("Illegal move: occupied cell");
		return;
	}
	if (playMove(x, y, true))
	{
		clearSuggestion();
		updateWindowTitle();
		maybePlayAI();
	}
}

void Game::handleKeyPress(const sf::Event::KeyEvent &key)
{
	if (key.code == sf::Keyboard::R)
		restart();
	else if (key.code == sf::Keyboard::M)
		toggleGameMode();
	else if (key.code == sf::Keyboard::S)
		suggestMove();
	else if (key.code == sf::Keyboard::D)
	{
		m_debugOverlay = !m_debugOverlay;
		setFeedback(m_debugOverlay ? "Debug overlay on" : "Debug overlay off");
	}
	else if (key.code == sf::Keyboard::Escape)
		m_window.close();
	else if (key.code == sf::Keyboard::F1)
	{
		clearForDebugSetup();
		std::cout << "F1: board cleared. Black to move." << std::endl;
	}
	else if (key.code == sf::Keyboard::F2)
		setupIllegalDoubleThree();
	else if (key.code == sf::Keyboard::F3)
		setupSingleFreeThree();
	else if (key.code == sf::Keyboard::F4)
		setupBlockedThree();
	else if (key.code == sf::Keyboard::F5)
		setupDoubleThreeByCapture();
}

bool Game::playMove(std::size_t x, std::size_t y, bool printDebug)
{
	std::vector<Rules::Position> captures;
	int freeThrees;
	bool legal;

	if (!m_board.isEmpty(x, y))
		return false;
	legal = isDoubleThreeMoveLegal(x, y, freeThrees, captures);
	if (printDebug)
		printMoveAttempt(x, y, freeThrees, captures.size(), legal);
	if (!legal)
	{
		showIllegalDoubleThree(x, y, freeThrees);
		return false;
	}
	if (!m_board.setCell(x, y, m_currentTurn))
		return false;
	applyCaptures(captures);
	if (captureCountFor(m_currentTurn) >= 10)
	{
		m_winner = m_currentTurn;
		m_gameOver = true;
		updateWindowTitle();
		return true;
	}
	if (m_pendingWin)
		resolvePendingWin(captures);
	if (m_gameOver)
		return true;
	handleAlignmentAfterMove(x, y);
	return true;
}

void Game::maybePlayAI()
{
	if (m_gameMode == HumanVsAI && !m_gameOver && m_currentTurn == Board::White)
		playAI();
}

void Game::playAI()
{
	const AI::GameState state = {
		m_board,
		Board::White,
		Board::Black,
		m_whiteCaptures,
		m_blackCaptures,
		m_pendingWin,
		m_pendingLine
	};
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	const AI::Move move = AI::findBestMove(state);
	const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();

	m_window.setTitle("Gomoku - AI thinking...");
	m_lastAIThinkingMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
	m_lastAICompletedDepth = AI::getLastCompletedDepth();
	m_lastAIEffectiveDepth = AI::getLastMaxEffectiveDepth();
	m_lastAIStopReason = AI::getLastStopReason();
	m_lastAIFastPathReason = AI::getLastFastPathReason();
	if (move.found)
	{
		std::cout << "AI move: coordinate=(" << move.x << ", " << move.y
			<< ") thinking-ms=" << m_lastAIThinkingMs << std::endl;
		playMove(move.x, move.y, true);
	}
	else
		updateWindowTitle();
}

void Game::toggleGameMode()
{
	clearSuggestion();
	if (m_gameMode == HumanVsHuman)
	{
		m_gameMode = HumanVsAI;
		std::cout << "Mode: Human vs AI. Human is Black, AI is White." << std::endl;
	}
	else
	{
		m_gameMode = HumanVsHuman;
		std::cout << "Mode: Human vs Human." << std::endl;
	}
	updateWindowTitle();
	maybePlayAI();
}

void Game::suggestMove()
{
	if (m_gameMode != HumanVsHuman || m_gameOver)
		return;

	const AI::GameState state = {
		m_board,
		m_currentTurn,
		opponentOf(m_currentTurn),
		captureCountFor(m_currentTurn),
		captureCountFor(opponentOf(m_currentTurn)),
		m_pendingWin,
		m_pendingLine
	};
	const std::chrono::steady_clock::time_point start = std::chrono::steady_clock::now();
	const AI::Move move = AI::findBestMove(state);
	const std::chrono::steady_clock::time_point end = std::chrono::steady_clock::now();

	m_lastSuggestionMs = std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();
	m_lastSuggestionDepth = AI::getLastCompletedDepth();
	m_lastSuggestionEffectiveDepth = AI::getLastMaxEffectiveDepth();
	m_lastSuggestionStopReason = AI::getLastStopReason();
	m_lastSuggestionFastPathReason = AI::getLastFastPathReason();
	if (move.found)
	{
		m_hasSuggestion = true;
		m_suggestionX = move.x;
		m_suggestionY = move.y;
		std::cout << "Suggested move for " << cellName(m_currentTurn)
			<< ": " << formatCoordinate(move.x, move.y)
			<< " coordinate=(" << move.x << ", " << move.y << ")"
			<< " suggestion-ms=" << m_lastSuggestionMs << std::endl;
	}
	else
	{
		m_hasSuggestion = false;
		m_suggestionX = 0;
		m_suggestionY = 0;
		setFeedback("No legal suggestion found");
		std::cout << "No legal suggestion found for " << cellName(m_currentTurn) << std::endl;
	}
	updateWindowTitle();
}

void Game::clearSuggestion()
{
	m_hasSuggestion = false;
	m_suggestionX = 0;
	m_suggestionY = 0;
	m_lastSuggestionMs = 0;
	m_lastSuggestionDepth = 0;
	m_lastSuggestionEffectiveDepth = 0;
	m_lastSuggestionStopReason = "none";
	m_lastSuggestionFastPathReason = "none";
}

void Game::setFeedback(const std::string &message)
{
	m_feedbackMessage = message;
	m_feedbackClock.restart();
	updateWindowTitle();
}

bool Game::hasActiveFeedback() const
{
	return !m_feedbackMessage.empty()
		&& m_feedbackClock.getElapsedTime().asSeconds() < 2.5f;
}

UI::StatusPanel Game::buildStatusPanel() const
{
	UI::StatusPanel panel;

	panel.debugEnabled = m_debugOverlay;
	panel.lines.push_back("Mode: " + std::string(m_gameMode == HumanVsAI
		? "Human vs AI" : "Human vs Human"));
	if (m_gameOver && m_winner != Board::Empty)
		panel.lines.push_back("Winner: " + cellName(m_winner));
	else
		panel.lines.push_back("Player: " + cellName(m_currentTurn));
	panel.lines.push_back("Black captures: " + std::to_string(m_blackCaptures));
	panel.lines.push_back("White captures: " + std::to_string(m_whiteCaptures));
	if (m_pendingWin)
	{
		const Board::Cell defender = opponentOf(m_pendingWinner);
		panel.lines.push_back(cellName(m_pendingWinner) + " has capturable five");
		panel.lines.push_back(cellName(defender) + " must capture");
	}
	if (hasActiveFeedback())
		panel.lines.push_back(m_feedbackMessage);
	panel.lines.push_back("AI time: " + std::to_string(m_lastAIThinkingMs) + " ms");
	panel.lines.push_back("AI depth: " + std::to_string(m_lastAICompletedDepth)
		+ " / eff " + std::to_string(m_lastAIEffectiveDepth));
	panel.lines.push_back("AI stop: " + m_lastAIStopReason);
	if (m_lastAIFastPathReason != "none")
		panel.lines.push_back("AI fast: " + m_lastAIFastPathReason);
	if (m_hasSuggestion)
	{
		panel.lines.push_back("Suggestion: " + formatCoordinate(m_suggestionX, m_suggestionY));
		panel.lines.push_back("Suggest ms: " + std::to_string(m_lastSuggestionMs));
		panel.lines.push_back("Suggest depth: " + std::to_string(m_lastSuggestionDepth)
			+ " / eff " + std::to_string(m_lastSuggestionEffectiveDepth));
	}
	panel.debugLines.push_back("Suggestion stop: " + m_lastSuggestionStopReason);
	panel.debugLines.push_back("Suggestion fast: " + m_lastSuggestionFastPathReason);
	panel.debugLines.push_back("AI nodes: " + std::to_string(AI::getLastNodes()));
	panel.debugLines.push_back("AI cutoffs: " + std::to_string(AI::getLastCutoffs()));
	panel.debugLines.push_back("TT hits: " + std::to_string(AI::getLastTTHits()));
	panel.debugLines.push_back("Candidates: " + std::to_string(AI::getLastCandidatesAfterLimit()));
	panel.debugLines.push_back("Validation: " + std::string(AI::isValidationEnabled() ? "on" : "off"));
	return panel;
}

std::string Game::formatCoordinate(std::size_t x, std::size_t y) const
{
	char column = static_cast<char>('A' + x);

	if (column >= 'I')
		++column;
	return std::string(1, column) + std::to_string(y + 1);
}

Board::Cell Game::opponentOf(Board::Cell cell) const
{
	if (cell == Board::Black)
		return Board::White;
	if (cell == Board::White)
		return Board::Black;
	return Board::Empty;
}

bool Game::isDoubleThreeMoveLegal(std::size_t x, std::size_t y, int &freeThrees, std::vector<Rules::Position> &captures) const
{
	Board testBoard = m_board;

	if (!testBoard.setCell(x, y, m_currentTurn))
	{
		freeThrees = 0;
		captures.clear();
		return false;
	}
	freeThrees = Rules::countFreeThrees(testBoard, x, y, m_currentTurn);
	captures = Rules::findCaptures(testBoard, x, y, m_currentTurn);
	return freeThrees < 2 || !captures.empty();
}

void Game::printMoveAttempt(std::size_t x, std::size_t y, int freeThrees, std::size_t captures, bool legal) const
{
	std::cout << "Move attempt: player=" << cellName(m_currentTurn)
		<< " coordinate=(" << x << ", " << y << ")"
		<< " free-threes=" << freeThrees
		<< " captures-made=" << captures
		<< " decision=" << (legal ? "legal" : "illegal")
		<< std::endl;
}

void Game::showIllegalDoubleThree(std::size_t x, std::size_t y, int freeThrees)
{
	const std::string captures = " | Black captures: " + std::to_string(m_blackCaptures)
		+ " | White captures: " + std::to_string(m_whiteCaptures);

	std::cout << "Illegal double-three rejected: player=" << cellName(m_currentTurn)
		<< " coordinate=(" << x << ", " << y << ")"
		<< " free-threes=" << freeThrees << std::endl;
	setFeedback("Illegal move: forbidden double-three");
	m_window.setTitle("Illegal move: double-three" + captures);
}

void Game::clearForDebugSetup()
{
	m_board.clear();
	m_currentTurn = Board::Black;
	m_winner = Board::Empty;
	m_blackCaptures = 0;
	m_whiteCaptures = 0;
	m_lastAIThinkingMs = 0;
	m_lastAICompletedDepth = 0;
	m_lastAIEffectiveDepth = 0;
	m_lastAIStopReason = "none";
	m_lastAIFastPathReason = "none";
	m_feedbackMessage.clear();
	clearSuggestion();
	clearPendingWin();
	m_gameOver = false;
	updateWindowTitle();
}

void Game::setupIllegalDoubleThree()
{
	clearForDebugSetup();
	m_board.setCell(4, 5, Board::Black);
	m_board.setCell(6, 5, Board::Black);
	m_board.setCell(5, 4, Board::Black);
	m_board.setCell(5, 6, Board::Black);
	std::cout << "F2: illegal double-three setup." << std::endl;
	std::cout << "Player to move: Black. Click coordinate: (5, 5). Expected result: illegal double-three, no stone placed, no turn switch." << std::endl;
}

void Game::setupSingleFreeThree()
{
	clearForDebugSetup();
	m_board.setCell(4, 5, Board::Black);
	m_board.setCell(6, 5, Board::Black);
	std::cout << "F3: legal single free-three setup." << std::endl;
	std::cout << "Player to move: Black. Click coordinate: (5, 5). Expected result: legal move with one free-three." << std::endl;
}

void Game::setupBlockedThree()
{
	clearForDebugSetup();
	m_board.setCell(3, 5, Board::White);
	m_board.setCell(4, 5, Board::Black);
	m_board.setCell(6, 5, Board::Black);
	std::cout << "F4: blocked-three setup." << std::endl;
	std::cout << "Player to move: Black. Click coordinate: (5, 5). Expected result: legal move; blocked end prevents a free-three." << std::endl;
}

void Game::setupDoubleThreeByCapture()
{
	clearForDebugSetup();
	m_board.setCell(5, 4, Board::Black);
	m_board.setCell(5, 6, Board::Black);
	m_board.setCell(4, 4, Board::Black);
	m_board.setCell(6, 6, Board::Black);
	m_board.setCell(6, 5, Board::White);
	m_board.setCell(7, 5, Board::White);
	m_board.setCell(8, 5, Board::Black);
	std::cout << "F5: double-three-by-capture setup." << std::endl;
	std::cout << "Player to move: Black. Click coordinate: (5, 5). Expected result: legal because it captures the pair at (6, 5) and (7, 5)." << std::endl;
}

void Game::applyCaptures(const std::vector<Rules::Position> &captures)
{
	for (std::size_t i = 0; i < captures.size(); ++i)
		m_board.setCell(captures[i].x, captures[i].y, Board::Empty);
	captureCountFor(m_currentTurn) += captures.size();
}

void Game::handleAlignmentAfterMove(std::size_t x, std::size_t y)
{
	const std::vector<Rules::Position> winningLine = Rules::findWinningLine(m_board, x, y, m_currentTurn);

	if (!winningLine.empty())
	{
		if (Rules::canOpponentCaptureLine(m_board, winningLine, m_currentTurn))
		{
			m_pendingWin = true;
			m_pendingWinner = m_currentTurn;
			m_pendingLine = winningLine;
			switchTurn();
			updateWindowTitle();
			return;
		}
		m_winner = m_currentTurn;
		m_gameOver = true;
		updateWindowTitle();
		return;
	}
	switchTurn();
	updateWindowTitle();
}

void Game::resolvePendingWin(const std::vector<Rules::Position> &captures)
{
	if (Rules::capturesLine(captures, m_pendingLine))
	{
		clearPendingWin();
		return;
	}
	setFeedback("Pending capture missed - " + cellName(m_pendingWinner) + " wins");
	m_winner = m_pendingWinner;
	m_gameOver = true;
	updateWindowTitle();
}

void Game::clearPendingWin()
{
	m_pendingWin = false;
	m_pendingWinner = Board::Empty;
	m_pendingLine.clear();
}

std::size_t &Game::captureCountFor(Board::Cell cell)
{
	if (cell == Board::Black)
		return m_blackCaptures;
	return m_whiteCaptures;
}

void Game::restart()
{
	m_board.clear();
	m_currentTurn = Board::Black;
	m_winner = Board::Empty;
	m_blackCaptures = 0;
	m_whiteCaptures = 0;
	m_lastAIThinkingMs = 0;
	m_lastAICompletedDepth = 0;
	m_lastAIEffectiveDepth = 0;
	m_lastAIStopReason = "none";
	m_lastAIFastPathReason = "none";
	m_feedbackMessage.clear();
	clearSuggestion();
	clearPendingWin();
	m_gameOver = false;
	updateWindowTitle();
}

void Game::switchTurn()
{
	if (m_currentTurn == Board::Black)
		m_currentTurn = Board::White;
	else
		m_currentTurn = Board::Black;
}

void Game::updateWindowTitle()
{
	const std::string mode = (m_gameMode == HumanVsAI) ? "HvAI" : "HvH";
	const std::string captures = " | Black captures: " + std::to_string(m_blackCaptures)
		+ " | White captures: " + std::to_string(m_whiteCaptures)
		+ " | Mode: " + mode
		+ " | AI: " + std::to_string(m_lastAIThinkingMs) + " ms";
	const std::string suggestion = m_hasSuggestion
		? " | Suggested move: " + formatCoordinate(m_suggestionX, m_suggestionY)
			+ " | Suggestion: " + std::to_string(m_lastSuggestionMs) + " ms"
			+ " d" + std::to_string(m_lastSuggestionDepth)
			+ "/e" + std::to_string(m_lastSuggestionEffectiveDepth)
		: (m_lastSuggestionMs > 0 ? " | Suggestion: " + std::to_string(m_lastSuggestionMs) + " ms" : "");
	const std::string feedback = hasActiveFeedback() ? " | " + m_feedbackMessage : "";

	if (m_gameOver && m_winner == Board::Black)
		m_window.setTitle("Gomoku - Black wins! Press R to restart" + captures + suggestion + feedback);
	else if (m_gameOver && m_winner == Board::White)
		m_window.setTitle("Gomoku - White wins! Press R to restart" + captures + suggestion + feedback);
	else if (m_pendingWin && m_pendingWinner == Board::Black)
		m_window.setTitle("Gomoku - Black has capturable five; White must capture" + captures + suggestion + feedback);
	else if (m_pendingWin && m_pendingWinner == Board::White)
		m_window.setTitle("Gomoku - White has capturable five; Black must capture" + captures + suggestion + feedback);
	else if (m_currentTurn == Board::Black)
		m_window.setTitle("Gomoku - Black to move" + captures + suggestion + feedback);
	else
		m_window.setTitle("Gomoku - White to move" + captures + suggestion + feedback);
}

void Game::render()
{
	const UI::StatusPanel panel = buildStatusPanel();

	m_window.clear();
	m_ui.draw(m_window, m_board, m_hasSuggestion, m_suggestionX, m_suggestionY, &panel);
	m_window.display();
}
