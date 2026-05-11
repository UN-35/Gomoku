#include "Game.hpp"

#include "Rules.hpp"

#include <string>

Game::Game()
	: m_board(),
	  m_ui(),
	  m_window(sf::VideoMode(760, 760), "Gomoku", sf::Style::Titlebar | sf::Style::Close),
	  m_currentTurn(Board::Black),
	  m_winner(Board::Empty),
	  m_blackCaptures(0),
	  m_whiteCaptures(0),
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
	if (!m_ui.mouseToBoard(sf::Vector2i(mouseButton.x, mouseButton.y), x, y))
		return;
	if (!m_board.isEmpty(x, y))
		return;
	if (!m_board.setCell(x, y, m_currentTurn))
		return;
	const std::vector<Rules::Position> captures = Rules::findCaptures(m_board, x, y, m_currentTurn);
	applyCaptures(captures);
	if (captureCountFor(m_currentTurn) >= 10)
	{
		m_winner = m_currentTurn;
		m_gameOver = true;
		updateWindowTitle();
		return;
	}
	if (m_pendingWin)
		resolvePendingWin(captures);
	if (m_gameOver)
		return;
	handleAlignmentAfterMove(x, y);
}

void Game::handleKeyPress(const sf::Event::KeyEvent &key)
{
	if (key.code == sf::Keyboard::R)
		restart();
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
	const std::string captures = " | Black captures: " + std::to_string(m_blackCaptures)
		+ " | White captures: " + std::to_string(m_whiteCaptures);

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
