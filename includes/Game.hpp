#ifndef GAME_HPP
# define GAME_HPP

# include "Board.hpp"
# include "Rules.hpp"
# include "UI.hpp"

# include <SFML/Graphics.hpp>
# include <cstddef>
# include <vector>

class Game
{
public:
	Game();

	void run();

private:
	void processEvents();
	void handleMouseClick(const sf::Event::MouseButtonEvent &mouseButton);
	void handleKeyPress(const sf::Event::KeyEvent &key);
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
	Board::Cell m_currentTurn;
	Board::Cell m_winner;
	std::size_t m_blackCaptures;
	std::size_t m_whiteCaptures;
	bool m_pendingWin;
	Board::Cell m_pendingWinner;
	std::vector<Rules::Position> m_pendingLine;
	bool m_gameOver;
};

#endif
