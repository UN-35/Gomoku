#include "Game.hpp"

#include "AI.hpp"
#include "Rules.hpp"

#include <chrono>
#include <iostream>
#include <string>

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
	  m_window(sf::VideoMode(760, 760), "Gomoku", sf::Style::Titlebar | sf::Style::Close),
	  m_gameMode(HumanVsHuman),
	  m_currentTurn(Board::Black),
	  m_winner(Board::Empty),
	  m_blackCaptures(0),
	  m_whiteCaptures(0),
	  m_lastAIThinkingMs(0),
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
		return;
	if (!m_board.isEmpty(x, y))
		return;
	if (playMove(x, y, true))
		maybePlayAI();
}

void Game::handleKeyPress(const sf::Event::KeyEvent &key)
{
	if (key.code == sf::Keyboard::R)
		restart();
	else if (key.code == sf::Keyboard::M)
		toggleGameMode();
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
	m_window.setTitle("Illegal move: double-three" + captures);
}

void Game::clearForDebugSetup()
{
	m_board.clear();
	m_currentTurn = Board::Black;
	m_winner = Board::Empty;
	m_blackCaptures = 0;
	m_whiteCaptures = 0;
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

	if (m_gameOver && m_winner == Board::Black)
		m_window.setTitle("Gomoku - Black wins! Press R to restart" + captures);
	else if (m_gameOver && m_winner == Board::White)
		m_window.setTitle("Gomoku - White wins! Press R to restart" + captures);
	else if (m_pendingWin && m_pendingWinner == Board::Black)
		m_window.setTitle("Gomoku - Black has five; White must capture" + captures);
	else if (m_pendingWin && m_pendingWinner == Board::White)
		m_window.setTitle("Gomoku - White has five; Black must capture" + captures);
	else if (m_currentTurn == Board::Black)
		m_window.setTitle("Gomoku - Black to move" + captures);
	else
		m_window.setTitle("Gomoku - White to move" + captures);
}

void Game::render()
{
	m_window.clear();
	m_ui.draw(m_window, m_board);
	m_window.display();
}
