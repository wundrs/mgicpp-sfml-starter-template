#ifndef SFML_GAME_H
#define SFML_GAME_H

#include <SFML/Graphics.hpp>




class Game
{
public:
	enum class GameState { MENU, PLAYING, GAME_OVER, WIN };


	void startGame();
	void winGame();
	void endGame();



	GameState state = GameState::MENU;

	sf::Font font;
	sf::Text* title_text = nullptr;
	sf::Text* play_text = nullptr;
	sf::Text* quit_text = nullptr;
	sf::Text* lives_text = nullptr;
	sf::Text* gameover_text = nullptr;

	int lives = 3;
	const int max_lives = 3; Game(sf::RenderWindow& window);

	~Game();
	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;

	bool init();
	void update(float dt);
	void render();
	void mouseButtonPressed(const sf::Event::MouseButtonPressed* event);
	void mouseButtonReleased(const sf::Event::MouseButtonReleased* event);
	void keyPressed(const sf::Event::KeyPressed* event);
	void keyReleased(const sf::Event::KeyReleased* event);
	void newAnimal();
	void dragSprite(sf::Sprite* sprite);


private:
	sf::RenderWindow& window;
	sf::Texture background_texture;
	sf::Texture animals[3];
	sf::Texture passports[3];
	sf::Texture accept_button_texture;
	sf::Texture reject_button_texture;
	sf::Texture accept_stamp_texture;
	sf::Texture reject_stamp_texture;
	sf::FloatRect drop_zone;
	sf::RectangleShape zone_highlight;

	bool passportInZone() const;

	sf::Sprite* background = nullptr;
	sf::Sprite* character = nullptr;
	sf::Sprite* passport = nullptr;
	sf::Sprite* accept_button = nullptr;
	sf::Sprite* reject_button = nullptr;
	sf::Sprite* accept_stamp = nullptr;
	sf::Sprite* reject_stamp = nullptr;
	sf::RectangleShape hud_panel;
	sf::RectangleShape flash_overlay;
	float flash_time = 0.f;
	const float flash_duration = 0.3f;
	const int days_to_win = 5;
	sf::Text* win_text = nullptr;

	int animal_index = 0;
	int passport_index = 0;
	sf::Sprite* dragged = nullptr;
	sf::Vector2f drag_offset;
	bool show_buttons = false;
	bool passport_accepted = false;
	bool passport_rejected = false;
	sf::Vector2f stamp_offset = { 60.f, 60.f };
	bool should_accept = false;
	int score = 0;
	int streak = 0;
	int high_score = 0;
	sf::Text* score_text = nullptr;
	int rule_animal = -1;
	int day = 1;
	int animals_this_day = 0;
	const int animals_per_day = 5;
	sf::Text* rule_text = nullptr;

	void newRule();
	void advanceDay();

	float time_left = 10.f;
	float time_per_animal = 10.f;
	sf::RectangleShape timer_bar;
};

#endif 

