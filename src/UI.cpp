#include "UI.hpp"

#include <array>
#include <cmath>

UI::UI()
	: m_font(),
	  m_fontLoaded(false)
{
}

void UI::draw(sf::RenderTarget &target, const Board &board, bool hasSuggestion,
	std::size_t suggestionX, std::size_t suggestionY, const StatusPanel *status) const
{
	drawBackground(target);
	drawGrid(target, board);
	drawStarPoints(target);
	drawStones(target, board);
	if (hasSuggestion)
		drawSuggestion(target, suggestionX, suggestionY);
	if (status != 0)
		drawStatusPanel(target, *status);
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
	sf::RectangleShape background(sf::Vector2f(WindowWidth, WindowHeight));

	background.setFillColor(sf::Color(222, 184, 119));
	target.draw(background);

	sf::RectangleShape panel(sf::Vector2f(PanelWidth, static_cast<float>(WindowHeight)));

	panel.setPosition(PanelX, 0.0f);
	panel.setFillColor(sf::Color(238, 230, 208));
	target.draw(panel);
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

void UI::drawSuggestion(sf::RenderTarget &target, std::size_t x, std::size_t y) const
{
	sf::CircleShape marker(SuggestionRadius);
	sf::CircleShape dot(5.0f);

	marker.setOrigin(SuggestionRadius, SuggestionRadius);
	marker.setPosition(linePosition(x), linePosition(y));
	marker.setFillColor(sf::Color(40, 120, 230, 40));
	marker.setOutlineColor(sf::Color(20, 90, 210));
	marker.setOutlineThickness(5.0f);
	target.draw(marker);

	dot.setOrigin(5.0f, 5.0f);
	dot.setPosition(linePosition(x), linePosition(y));
	dot.setFillColor(sf::Color(20, 90, 210));
	target.draw(dot);
}

void UI::drawStatusPanel(sf::RenderTarget &target, const StatusPanel &status) const
{
	float y = 24.0f;

	if (!loadFont())
		return;
	drawTextLine(target, "Gomoku", PanelX + 18.0f, y, 24, sf::Color(35, 31, 25));
	y += 42.0f;
	for (std::size_t i = 0; i < status.lines.size(); ++i)
	{
		drawTextLine(target, status.lines[i], PanelX + 18.0f, y, 15, sf::Color(45, 40, 32));
		y += 22.0f;
	}
	y += 12.0f;
	drawTextLine(target, "Controls", PanelX + 18.0f, y, 18, sf::Color(35, 31, 25));
	y += 28.0f;
	drawTextLine(target, "M: toggle mode", PanelX + 18.0f, y, 14, sf::Color(58, 52, 42));
	y += 20.0f;
	drawTextLine(target, "S: AI suggestion", PanelX + 18.0f, y, 14, sf::Color(58, 52, 42));
	y += 20.0f;
	drawTextLine(target, "R: restart", PanelX + 18.0f, y, 14, sf::Color(58, 52, 42));
	y += 20.0f;
	drawTextLine(target, "D: debug overlay", PanelX + 18.0f, y, 14, sf::Color(58, 52, 42));
	y += 20.0f;
	drawTextLine(target, "Esc: quit", PanelX + 18.0f, y, 14, sf::Color(58, 52, 42));
	if (!status.debugEnabled)
		return;
	y += 34.0f;
	drawTextLine(target, "Debug", PanelX + 18.0f, y, 18, sf::Color(35, 31, 25));
	y += 28.0f;
	for (std::size_t i = 0; i < status.debugLines.size(); ++i)
	{
		drawTextLine(target, status.debugLines[i], PanelX + 18.0f, y, 13, sf::Color(68, 57, 45));
		y += 18.0f;
	}
}

void UI::drawTextLine(sf::RenderTarget &target, const std::string &text,
	float x, float y, unsigned int size, const sf::Color &color) const
{
	sf::Text label;

	label.setFont(m_font);
	label.setString(text);
	label.setCharacterSize(size);
	label.setFillColor(color);
	label.setPosition(x, y);
	target.draw(label);
}

bool UI::loadFont() const
{
	if (m_fontLoaded)
		return true;
	m_fontLoaded = m_font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf")
		|| m_font.loadFromFile("/usr/share/fonts/truetype/liberation2/LiberationSans-Regular.ttf")
		|| m_font.loadFromFile("/usr/share/fonts/truetype/freefont/FreeSans.ttf");
	return m_fontLoaded;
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
