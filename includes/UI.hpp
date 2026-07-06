#ifndef UI_HPP
# define UI_HPP

# include "Board.hpp"

# include <SFML/Graphics.hpp>
# include <string>
# include <vector>

class UI
{
public:
	struct StatusPanel
	{
		std::vector<std::string> lines;
		std::vector<std::string> debugLines;
		bool debugEnabled;
	};

	UI();

	void draw(sf::RenderTarget &target, const Board &board, bool hasSuggestion = false,
		std::size_t suggestionX = 0, std::size_t suggestionY = 0,
		const StatusPanel *status = 0) const;
	bool mouseToBoard(const sf::Vector2i &mousePosition, std::size_t &x, std::size_t &y) const;

private:
	void drawBackground(sf::RenderTarget &target) const;
	void drawGrid(sf::RenderTarget &target, const Board &board) const;
	void drawStarPoints(sf::RenderTarget &target) const;
	void drawStones(sf::RenderTarget &target, const Board &board) const;
	void drawSuggestion(sf::RenderTarget &target, std::size_t x, std::size_t y) const;
	void drawStatusPanel(sf::RenderTarget &target, const StatusPanel &status) const;
	void drawTextLine(sf::RenderTarget &target, const std::string &text,
		float x, float y, unsigned int size, const sf::Color &color) const;
	bool loadFont() const;
	float gridStart() const;
	float gridEnd() const;
	float cellSpacing() const;
	float linePosition(std::size_t index) const;

	static constexpr unsigned int WindowWidth = 1040;
	static constexpr unsigned int WindowHeight = 760;
	static constexpr float Margin = 50.0f;
	static constexpr float BoardPixelSize = 660.0f;
	static constexpr float PanelX = 740.0f;
	static constexpr float PanelWidth = 280.0f;
	static constexpr float LineThickness = 2.0f;
	static constexpr float StoneRadius = 15.0f;
	static constexpr float SuggestionRadius = 18.0f;
	static constexpr float ClickTolerance = 13.0f;
	mutable sf::Font m_font;
	mutable bool m_fontLoaded;
};

#endif
