
#include "Game.h"
#include <iostream>

Game::Game(sf::RenderWindow& game_window)
	: window(game_window)
{
	srand(time(NULL));
}

Game::~Game()
{
	delete background;
	delete character;
	delete passport;
}


bool Game::init()
{
	if (!background_texture.loadFromFile("../Data/Images/WhackaMole worksheet/background.png"))
	{
		std::cout << "background texture failed to load\n";
		return false;
	}


	if (!animals[0].loadFromFile("../Data/Images/Critter crossing/elephant.png")) return false;
	if (!passports[0].loadFromFile("../Data/Images/Critter crossing/elephant passport.png")) return false;

	if (!animals[1].loadFromFile("../Data/Images/Critter crossing/moose.png")) return false;
	if (!passports[1].loadFromFile("../Data/Images/Critter crossing/moose passport.png")) return false;

	if (!animals[2].loadFromFile("../Data/Images/Critter crossing/penguin.png")) return false;
	if (!passports[2].loadFromFile("../Data/Images/Critter crossing/penguin passport.png")) return false;

	if (!accept_button_texture.loadFromFile("../Data/Images/Critter crossing/accept button.png")) return false;
	if (!reject_button_texture.loadFromFile("../Data/Images/Critter crossing/reject button.png")) return false;
	if (!accept_stamp_texture.loadFromFile("../Data/Images/Critter crossing/accept.png")) return false;
	if (!reject_stamp_texture.loadFromFile("../Data/Images/Critter crossing/reject.png")) return false;

	accept_button = new sf::Sprite(accept_button_texture);
	reject_button = new sf::Sprite(reject_button_texture);
	accept_stamp = new sf::Sprite(accept_stamp_texture);
	reject_stamp = new sf::Sprite(reject_stamp_texture);

	accept_button->setPosition({ 700.f, 300.f });
	reject_button->setPosition({ 700.f, 400.f });

	hud_panel.setPosition({ 10.f, 10.f });
	hud_panel.setSize({ 420.f, 160.f });
	hud_panel.setFillColor(sf::Color(0, 0, 0, 140));
	hud_panel.setOutlineColor(sf::Color(255, 255, 255, 120));
	hud_panel.setOutlineThickness(2.f);

	flash_overlay.setSize({ 1080.f, 720.f });

	drop_zone = sf::FloatRect({ 0.f, 0.f }, { 480.f, 720.f });

	zone_highlight.setPosition(drop_zone.position);
	zone_highlight.setSize(drop_zone.size);

	background = new sf::Sprite(background_texture);
	character = new sf::Sprite(animals[0]);
	passport = new sf::Sprite(passports[0]);

	newAnimal();

	character->setPosition({ 100.f, 200.f });
	passport->setPosition({ 546.f, 15.f });

	if (!font.openFromFile("../Data/Fonts/open-sans/OpenSans-Light.ttf"))
	{
		std::cout << "font failed to load\n";
		return false;
	}

	title_text = new sf::Text(font, "Critter Crossing", 64);
	title_text->setPosition({ 300.f, 120.f });
	title_text->setFillColor(sf::Color(255, 220, 120));
	title_text->setOutlineColor(sf::Color(60, 30, 0));
	title_text->setOutlineThickness(4.f);

	play_text = new sf::Text(font, "Play", 40);
	play_text->setPosition({ 480.f, 320.f });

	quit_text = new sf::Text(font, "Quit", 40);
	quit_text->setPosition({ 480.f, 400.f });

	lives_text = new sf::Text(font, "Lives: 3", 30);
	lives_text->setPosition({ 20.f, 20.f });

	gameover_text = new sf::Text(font, "Game Over\nClick to return to menu", 40);
	gameover_text->setPosition({ 280.f, 280.f });

	score_text = new sf::Text(font, "Score: 0", 30);
	score_text->setPosition({ 20.f, 60.f });

	rule_text = new sf::Text(font, "", 26);
	rule_text->setPosition({ 20.f, 130.f });

	win_text = new sf::Text(font, "", 40);
	win_text->setPosition({ 280.f, 240.f });
	win_text->setFillColor(sf::Color(255, 220, 120));

	timer_bar.setPosition({ 20.f, 100.f });
	timer_bar.setFillColor(sf::Color::Yellow);

	return true;
}

bool Game::passportInZone() const
{
	sf::FloatRect bounds = passport->getGlobalBounds();
	std::optional<sf::FloatRect> overlap = bounds.findIntersection(drop_zone);

	if (!overlap) return false;

	float overlap_area = overlap->size.x * overlap->size.y;
	float passport_area = bounds.size.x * bounds.size.y;
	return overlap_area >= 0.25f * passport_area;
}

void Game::startGame()
{
	lives = max_lives;
	lives_text->setString("Lives: " + std::to_string(lives));
	score = 0;
	streak = 0;
	time_per_animal = 10.f;
	score_text->setString("Score: 0  Streak: 0");
	passport_accepted = false;
	passport_rejected = false;
	show_buttons = false;
	dragged = nullptr;
	day = 1;
	animals_this_day = 0;
	newRule();
	newAnimal();
	state = GameState::PLAYING;
}

void Game::winGame()
{
	dragged = nullptr;
	show_buttons = false;
	flash_time = 0.f;

	score += lives * 200;
	if (score > high_score) high_score = score;

	win_text->setString("You survived the border!\nScore: " + std::to_string(score) +
		"\nHigh score: " + std::to_string(high_score) +
		"\nClick to return to menu");
	state = GameState::WIN;
}

void Game::advanceDay()
{
	animals_this_day++;
	if (animals_this_day >= animals_per_day)
	{
		animals_this_day = 0;
		day++;
		if (day > days_to_win)
		{
			winGame();
			return;
		}
		newRule();
	}
}

void Game::endGame()
{
	dragged = nullptr;
	show_buttons = false;
	state = GameState::GAME_OVER;
	if (score > high_score) high_score = score;
}

void Game::update(float dt)
{
	if (state != GameState::PLAYING) return;

	dragSprite(dragged);


	sf::Vector2f passport_size = passport->getGlobalBounds().size;
	sf::Vector2f target = passport->getPosition() + sf::Vector2f(passport_size.x / 2.f, passport_size.y / 4.f);
	target.y -= 40.f;

	accept_stamp->setOrigin(accept_stamp->getLocalBounds().size / 2.f);
	reject_stamp->setOrigin(reject_stamp->getLocalBounds().size / 2.f);

	accept_stamp->setPosition(target);
	reject_stamp->setPosition(target);

	time_left -= dt;
	timer_bar.setSize({ 200.f * (time_left / time_per_animal), 15.f });
	float ratio = time_left / time_per_animal;
	if (ratio > 0.5f)       timer_bar.setFillColor(sf::Color(80, 200, 80));
	else if (ratio > 0.25f) timer_bar.setFillColor(sf::Color(240, 200, 40));
	else                    timer_bar.setFillColor(sf::Color(220, 60, 60));

	if (time_left <= 0.f)
	{
		lives--;
		streak = 0;
		flash_overlay.setFillColor(sf::Color(255, 0, 0, 100));
		flash_time = flash_duration;
		lives_text->setString("Lives: " + std::to_string(lives));
		score_text->setString("Score: " + std::to_string(score) +
			"  Streak: " + std::to_string(streak));

		if (lives <= 0)
			endGame();
		else
		{
			advanceDay();
			if (state == GameState::PLAYING) newAnimal();
		}
	}

	if (flash_time > 0.f)
	{
		flash_time -= dt;
		sf::Color c = flash_overlay.getFillColor();
		c.a = static_cast<std::uint8_t>(std::max(0.f, 100.f * (flash_time / flash_duration)));
		flash_overlay.setFillColor(c);
	}
}

void Game::newAnimal()
{
	animal_index = rand() % 3;
	should_accept = (rand() % 2 == 0);

	if (should_accept)
		passport_index = animal_index;
	else
		passport_index = (animal_index + 1 + rand() % 2) % 3;

	if (animal_index == rule_animal)
		should_accept = false;

	character->setTexture(animals[animal_index], true);
	passport->setTexture(passports[passport_index], true);

	character->setPosition({ 100.f, 200.f });
	passport->setPosition({ 546.f, 15.f });

	passport_accepted = false;
	passport_rejected = false;

	time_left = time_per_animal;
}

void Game::dragSprite(sf::Sprite* sprite)
{
	if (sprite != nullptr)
	{
		sf::Vector2i mouse_position = sf::Mouse::getPosition(window);
		sf::Vector2f mouse_positionf = static_cast<sf::Vector2f>(mouse_position);

		sf::Vector2f drag_position = mouse_positionf - drag_offset;
		sprite->setPosition({ drag_position.x, drag_position.y });
	}
}

void Game::render()
{
	window.draw(*background);

	switch (state)
	{
	case GameState::MENU:
	{
		sf::Vector2f mouse = static_cast<sf::Vector2f>(sf::Mouse::getPosition(window));
		play_text->setFillColor(play_text->getGlobalBounds().contains(mouse)
			? sf::Color::Yellow : sf::Color::White);
		quit_text->setFillColor(quit_text->getGlobalBounds().contains(mouse)
			? sf::Color::Yellow : sf::Color::White);

		window.draw(*title_text);
		window.draw(*play_text);
		window.draw(*quit_text);
		break;
	}

	case GameState::PLAYING:
		window.draw(*character);
		window.draw(hud_panel);
		window.draw(*rule_text);

		if (dragged != nullptr && (passport_accepted || passport_rejected))
		{
			if (passportInZone())
				zone_highlight.setFillColor(sf::Color(0, 255, 0, 70));
			else
				zone_highlight.setFillColor(sf::Color(255, 255, 255, 40));
			window.draw(zone_highlight);
		}

		window.draw(*passport);
		if (passport_accepted) window.draw(*accept_stamp);
		if (passport_rejected) window.draw(*reject_stamp);
		if (show_buttons)
		{
			window.draw(*accept_button);
			window.draw(*reject_button);
		}
		window.draw(*lives_text);
		window.draw(*score_text);
		window.draw(timer_bar);
		if (flash_time > 0.f) window.draw(flash_overlay);
		break;

	case GameState::WIN:
	{
		sf::RectangleShape dim({ 1080.f, 720.f });
		dim.setFillColor(sf::Color(0, 0, 0, 160));
		window.draw(dim);
		window.draw(*win_text);
		break;
	}

	case GameState::GAME_OVER:
	{
		sf::RectangleShape dim({ 1080.f, 720.f });
		dim.setFillColor(sf::Color(0, 0, 0, 160));
		window.draw(dim);
		window.draw(*gameover_text);
		break;
	}
	}
}

void Game::mouseButtonPressed(const sf::Event::MouseButtonPressed* event)
{
	sf::Vector2f click = static_cast<sf::Vector2f>(event->position);

	switch (state)
	{
	case GameState::MENU:
		if (event->button == sf::Mouse::Button::Left)
		{
			if (play_text->getGlobalBounds().contains(click))
				startGame();
			else if (quit_text->getGlobalBounds().contains(click))
				window.close();
		}
		break;

	case GameState::PLAYING:
		if (event->button == sf::Mouse::Button::Right)
		{
			show_buttons = !show_buttons;
		}
		else if (event->button == sf::Mouse::Button::Left)
		{
			if (show_buttons && accept_button->getGlobalBounds().contains(click))
			{
				passport_accepted = true;
				passport_rejected = false;
				show_buttons = false;
			}
			else if (show_buttons && reject_button->getGlobalBounds().contains(click))
			{
				passport_rejected = true;
				passport_accepted = false;
				show_buttons = false;
			}
			else if (passport->getGlobalBounds().contains(click))
			{
				dragged = passport;
				drag_offset = click - passport->getPosition();
			}
		}
		break;

	case GameState::WIN:
		if (event->button == sf::Mouse::Button::Left)
			state = GameState::MENU;
		break;

	case GameState::GAME_OVER:
		if (event->button == sf::Mouse::Button::Left)
			state = GameState::MENU;
		break;
	}

}


void Game::mouseButtonReleased(const sf::Event::MouseButtonReleased* event)
{
	if (state != GameState::PLAYING) return;

	if (event->button == sf::Mouse::Button::Left && dragged != nullptr)
	{
		dragged = nullptr;

		bool stamped = passport_accepted || passport_rejected;

		if (stamped && passportInZone())
		{
			if (passport_accepted == should_accept)
			{
				streak++;
				score += 100 + (streak - 1) * 25;
				flash_overlay.setFillColor(sf::Color(0, 255, 0, 100));
				flash_time = flash_duration;
			}
			else
			{
				streak = 0;
				lives--;
				lives_text->setString("Lives: " + std::to_string(lives));
				flash_overlay.setFillColor(sf::Color(255, 0, 0, 100));
				flash_time = flash_duration;
			}
			score_text->setString("Score: " + std::to_string(score) +
				"  Streak: " + std::to_string(streak));

			if (stamped && passportInZone())
			{

				if (lives <= 0)
					endGame();
				else
				{
					advanceDay();
					if (state == GameState::PLAYING) newAnimal();
				}
			}

		}
		else if (!stamped && passportInZone())
		{

			passport->setPosition({ 546.f, 15.f });
		}
	}
}

void Game::keyPressed(const sf::Event::KeyPressed* event)
{

	if (event->scancode == sf::Keyboard::Scancode::W)
	{

	}

	if (event->scancode == sf::Keyboard::Scancode::Escape && state == GameState::PLAYING)
		state = GameState::MENU;
}


void Game::keyReleased(const sf::Event::KeyReleased* event)
{

	if (event->scancode == sf::Keyboard::Scancode::W)
	{

	}

}

void Game::newRule()
{
	rule_animal = rand() % 3;
	std::string names[3] = { "elephants", "moose", "penguins" };
	rule_text->setString("Day " + std::to_string(day) + "/" + std::to_string(days_to_win) +
		": No " + names[rule_animal] + " allowed!");
}



