#ifndef UI_HPP
# define UI_HPP

# include "Board.hpp"

# include <SFML/Graphics.hpp>

class UI
{
public:
	UI();

	void draw(sf::RenderTarget &target, const Board &board) const;
	bool mouseToBoard(const sf::Vector2i &mousePosition, std::size_t &x, std::size_t &y) const;

private:
	void drawBackground(sf::RenderTarget &target) const;
	void drawGrid(sf::RenderTarget &target, const Board &board) const;
	void drawStarPoints(sf::RenderTarget &target) const;
	void drawStones(sf::RenderTarget &target, const Board &board) const;
	float gridStart() const;
	float gridEnd() const;
	float cellSpacing() const;
	float linePosition(std::size_t index) const;

	static constexpr unsigned int WindowSize = 760;
	static constexpr float Margin = 50.0f;
	static constexpr float BoardPixelSize = 660.0f;
	static constexpr float LineThickness = 2.0f;
	static constexpr float StoneRadius = 15.0f;
	static constexpr float ClickTolerance = 13.0f;
};

#endif
