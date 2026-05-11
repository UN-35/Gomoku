#include "UI.hpp"

#include <array>
#include <cmath>

UI::UI()
{
}

void UI::draw(sf::RenderTarget &target, const Board &board) const
{
	drawBackground(target);
	drawGrid(target, board);
	drawStarPoints(target);
	drawStones(target, board);
}

bool UI::mouseToBoard(const sf::Vector2i &mousePosition, std::size_t &x, std::size_t &y) const
{
	const float mouseX = static_cast<float>(mousePosition.x);
	const float mouseY = static_cast<float>(mousePosition.y);

	if (mouseX < gridStart() || mouseX > gridEnd() || mouseY < gridStart() || mouseY > gridEnd())
		return false;

	const float rawX = (mouseX - gridStart()) / cellSpacing();
	const float rawY = (mouseY - gridStart()) / cellSpacing();
	const std::size_t nearestX = static_cast<std::size_t>(std::round(rawX));
	const std::size_t nearestY = static_cast<std::size_t>(std::round(rawY));

	if (nearestX >= Board::Size || nearestY >= Board::Size)
		return false;

	const float intersectionX = linePosition(nearestX);
	const float intersectionY = linePosition(nearestY);
	const float deltaX = mouseX - intersectionX;
	const float deltaY = mouseY - intersectionY;

	if (std::sqrt(deltaX * deltaX + deltaY * deltaY) > ClickTolerance)
		return false;
	x = nearestX;
	y = nearestY;
	return true;
}

void UI::drawBackground(sf::RenderTarget &target) const
{
	sf::RectangleShape background(sf::Vector2f(WindowSize, WindowSize));

	background.setFillColor(sf::Color(222, 184, 119));
	target.draw(background);
}

void UI::drawGrid(sf::RenderTarget &target, const Board &board) const
{
	const sf::Color lineColor(55, 42, 27);

	for (std::size_t i = 0; i < board.size(); ++i)
	{
		const float position = linePosition(i);

		sf::RectangleShape horizontal(sf::Vector2f(BoardPixelSize, LineThickness));
		horizontal.setPosition(gridStart(), position - LineThickness / 2.0f);
		horizontal.setFillColor(lineColor);
		target.draw(horizontal);

		sf::RectangleShape vertical(sf::Vector2f(LineThickness, BoardPixelSize));
		vertical.setPosition(position - LineThickness / 2.0f, gridStart());
		vertical.setFillColor(lineColor);
		target.draw(vertical);
	}
}

void UI::drawStarPoints(sf::RenderTarget &target) const
{
	const std::array<std::size_t, 3> starIndexes = {{3, 9, 15}};

	for (std::size_t rowIndex = 0; rowIndex < starIndexes.size(); ++rowIndex)
	{
		for (std::size_t columnIndex = 0; columnIndex < starIndexes.size(); ++columnIndex)
		{
			sf::CircleShape point(5.0f);

			point.setOrigin(5.0f, 5.0f);
			point.setPosition(linePosition(starIndexes[columnIndex]), linePosition(starIndexes[rowIndex]));
			point.setFillColor(sf::Color(55, 42, 27));
			target.draw(point);
		}
	}
}

void UI::drawStones(sf::RenderTarget &target, const Board &board) const
{
	for (std::size_t y = 0; y < board.size(); ++y)
	{
		for (std::size_t x = 0; x < board.size(); ++x)
		{
			const Board::Cell cell = board.getCell(x, y);

			if (cell == Board::Empty)
				continue;

			sf::CircleShape stone(StoneRadius);

			stone.setOrigin(StoneRadius, StoneRadius);
			stone.setPosition(linePosition(x), linePosition(y));
			if (cell == Board::Black)
			{
				stone.setFillColor(sf::Color(26, 25, 24));
				stone.setOutlineColor(sf::Color(5, 5, 5));
			}
			else
			{
				stone.setFillColor(sf::Color(238, 235, 226));
				stone.setOutlineColor(sf::Color(170, 160, 145));
			}
			stone.setOutlineThickness(1.5f);
			target.draw(stone);
		}
	}
}

float UI::gridStart() const
{
	return Margin;
}

float UI::gridEnd() const
{
	return Margin + BoardPixelSize;
}

float UI::cellSpacing() const
{
	return BoardPixelSize / static_cast<float>(Board::Size - 1);
}

float UI::linePosition(std::size_t index) const
{
	return gridStart() + cellSpacing() * static_cast<float>(index);
}
