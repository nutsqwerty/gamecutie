#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <optional>
#include <vector>
#include <string>
#include <cmath>

using namespace sf;
using namespace std;

// Game State Management
enum class GameState { SPLASH_SCREEN, START_SCREEN, INSTRUCTIONS, MENU, PLAYING, PAUSED, JUMPSCARE, LEVEL_COMPLETE, WIN_GAME };

void centerText(Text& text, float y) {
	FloatRect bounds = text.getLocalBounds();
	text.setOrigin({ bounds.getCenter().x, bounds.getCenter().y });
	text.setPosition({ 400.f, y });
}

vector<vector<vector<int>>> allLevels = {
	{ {1,1,1,1,1,1,1,1,1,1},{1,3,3,3,1,3,3,3,5,1},{1,3,1,3,1,3,1,1,3,1},{1,2,1,3,3,3,3,3,4,1},{1,1,1,1,1,1,1,1,1,1} },
	{ {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{1,3,3,3,3,1,3,3,3,3,3,3,3,1,3,3,5,1},{1,3,1,1,3,1,3,1,1,1,1,1,3,1,3,1,1,1},{1,2,1,3,3,3,3,3,3,2,3,3,3,3,3,3,2,1},{1,3,1,3,1,1,1,1,3,1,1,1,1,1,1,3,1,1},{1,3,3,3,1,3,3,3,3,3,3,3,3,3,3,3,3,1},{1,1,1,3,1,3,1,1,3,1,1,1,3,1,1,1,3,1},{1,2,3,3,3,3,3,2,3,3,3,3,3,3,3,3,4,1},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1} },
	{ {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},{1,3,3,3,3,3,3,1,3,3,3,3,3,3,3,1,3,3,3,5,1},{1,3,1,1,1,1,3,3,3,1,1,1,1,1,3,3,3,1,1,1,1},{1,2,3,3,1,3,3,1,3,3,2,3,3,1,3,3,1,3,3,3,1},{1,1,1,3,1,3,1,1,1,1,3,1,1,1,1,3,1,3,1,3,1},{1,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,1,3,1},{1,3,1,1,1,1,1,3,1,1,1,1,1,3,1,1,1,1,1,3,1},{1,2,3,1,2,3,3,3,3,3,3,3,3,3,3,3,2,1,2,3,1},{1,1,3,1,3,1,1,1,1,3,1,3,1,1,1,1,3,1,3,1,1},{1,3,3,3,3,3,3,2,3,3,1,3,3,2,3,3,3,3,3,4,1},{1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1} }
};

int main() {
	RenderWindow window(VideoMode({ 800u, 600u }), "I Maze U");
	window.setFramerateLimit(60);

	const float tileSize = 100.f;
	View worldView(FloatRect({ 0.f, 0.f }, { 800.f, 600.f }));
	View uiView(FloatRect({ 0.f, 0.f }, { 800.f, 600.f }));

	GameState state = GameState::SPLASH_SCREEN;
	float splashTimer = 6.0f;

	vector<vector<int>> currentMap;
	int currentLevelIdx = 0, unlockedLevel = 0;
	int potionsRemaining = 0, potionsGathered = 0, totalPotionsInLevel = 0;
	Vector2i gridPos;
	Vector2f visualPos, enemyVisualPos;
	bool hasSpeedBoost = false, isMuted = false;
	float currentEnemySpeed = 0.f, basePlayerLerp = 0.13f, potionTimer = 0.f;

	Texture playerTex, wallTex, grassTex, goalTex, enemyTex, potionTex, uiBackTex, jumpTex, splashTex;
	if (!playerTex.loadFromFile("player.png") || !wallTex.loadFromFile("wall.jpg") ||
		!grassTex.loadFromFile("grass.jpg") || !goalTex.loadFromFile("goal.png") ||
		!enemyTex.loadFromFile("enemy.png") || !potionTex.loadFromFile("potion.png") ||
		!uiBackTex.loadFromFile("uibackground.png") || !jumpTex.loadFromFile("rickrolled.jpg") ||
		!splashTex.loadFromFile("splash.png")) return -1;

	Sprite splashSprite(splashTex);
	splashSprite.setScale({ 800.f / splashTex.getSize().x, 600.f / splashTex.getSize().y });

	Music menuMusic, gameMusic, jumpMusic, winMusic;
	if (!menuMusic.openFromFile("intro.wav") || !gameMusic.openFromFile("tensionado.wav") ||
		!jumpMusic.openFromFile("rickroll.wav") || !winMusic.openFromFile("win.wav")) return -1;
	menuMusic.setLooping(true); gameMusic.setLooping(true);

	Font font;
	if (!font.openFromFile("C:/Windows/Fonts/ariblk.ttf")) return -1;

	auto loadLevel = [&](int idx) {
		currentLevelIdx = idx; currentMap = allLevels[idx];
		gridPos = { 1, 1 }; visualPos = { 1.f * tileSize, 1.f * tileSize };
		currentEnemySpeed = 320.f + (idx * 60.f);
		hasSpeedBoost = false; potionsRemaining = 0; potionsGathered = 0; totalPotionsInLevel = 0;
		for (int y = 0; y < (int)currentMap.size(); y++) {
			for (int x = 0; x < (int)currentMap[y].size(); x++) {
				if (currentMap[y][x] == 2) { potionsRemaining++; totalPotionsInLevel++; }
				if (currentMap[y][x] == 5) {
					enemyVisualPos = { x * tileSize + tileSize / 2.f, y * tileSize + tileSize / 2.f };
					currentMap[y][x] = 3;
				}
			}
		}
		state = GameState::PLAYING; jumpMusic.stop(); winMusic.stop();
		};

	Clock dtClock;
	while (window.isOpen()) {
		float dt = dtClock.restart().asSeconds();
		Vector2f mouseUI = window.mapPixelToCoords(Mouse::getPosition(window), uiView);
		Listener::setGlobalVolume(isMuted ? 0.f : 100.f);

		if (state == GameState::SPLASH_SCREEN) {
			splashTimer -= dt;
			if (splashTimer <= 0) state = GameState::START_SCREEN;
		}

		if (state == GameState::START_SCREEN || state == GameState::MENU || state == GameState::INSTRUCTIONS || state == GameState::SPLASH_SCREEN) {
			if (menuMusic.getStatus() != SoundSource::Status::Playing) { gameMusic.stop(); jumpMusic.stop(); winMusic.stop(); menuMusic.play(); }
		}
		else if (state == GameState::PLAYING) {
			if (gameMusic.getStatus() != SoundSource::Status::Playing) { menuMusic.stop(); jumpMusic.stop(); winMusic.stop(); gameMusic.play(); }
		}
		else if (state == GameState::JUMPSCARE) {
			if (jumpMusic.getStatus() != SoundSource::Status::Playing) { gameMusic.stop(); menuMusic.stop(); winMusic.stop(); jumpMusic.play(); }
		}
		else if (state == GameState::LEVEL_COMPLETE || state == GameState::WIN_GAME) {
			if (winMusic.getStatus() != SoundSource::Status::Playing) { gameMusic.stop(); menuMusic.stop(); jumpMusic.stop(); winMusic.play(); }
		}

		while (const optional event = window.pollEvent()) {
			if (event->is<Event::Closed>()) window.close();
			if (const auto* kp = event->getIf<Event::KeyPressed>()) {
				if (state == GameState::SPLASH_SCREEN) state = GameState::START_SCREEN;
				else if (kp->code == Keyboard::Key::M) isMuted = !isMuted;
				else if (state == GameState::START_SCREEN && kp->code == Keyboard::Key::Enter) state = GameState::INSTRUCTIONS;
				else if (state == GameState::INSTRUCTIONS && kp->code == Keyboard::Key::Enter) state = GameState::MENU;
				else if (state == GameState::PLAYING && kp->code == Keyboard::Key::Escape) state = GameState::PAUSED;
				else if (state == GameState::PAUSED) {
					if (kp->code == Keyboard::Key::Enter) state = GameState::PLAYING;
					if (kp->code == Keyboard::Key::Q) { state = GameState::MENU; gameMusic.stop(); }
				}
				else if (state == GameState::JUMPSCARE) {
					if (kp->code == Keyboard::Key::Enter) loadLevel(currentLevelIdx);
					if (kp->code == Keyboard::Key::Escape) state = GameState::MENU;
				}
				else if (state == GameState::LEVEL_COMPLETE) {
					if (kp->code == Keyboard::Key::Enter) loadLevel(currentLevelIdx + 1);
					if (kp->code == Keyboard::Key::Escape) state = GameState::MENU;
				}
				else if (state == GameState::WIN_GAME && kp->code == Keyboard::Key::Enter) state = GameState::MENU;
				else if (state == GameState::PLAYING) {
					Vector2i next = gridPos;
					if (kp->code == Keyboard::Key::W) next.y--; if (kp->code == Keyboard::Key::S) next.y++;
					if (kp->code == Keyboard::Key::A) next.x--; if (kp->code == Keyboard::Key::D) next.x++;
					if (next.y >= 0 && next.y < (int)currentMap.size() && next.x >= 0 && next.x < (int)currentMap[next.y].size() && currentMap[next.y][next.x] != 1) {
						gridPos = next;
						if (currentMap[gridPos.y][gridPos.x] == 2) {
							hasSpeedBoost = true; potionTimer = 6.0f;
							currentMap[gridPos.y][gridPos.x] = 3; potionsRemaining--; potionsGathered++;
						}
						if (currentMap[gridPos.y][gridPos.x] == 4 && potionsRemaining <= 0) {
							if (currentLevelIdx + 1 < (int)allLevels.size()) {
								state = GameState::LEVEL_COMPLETE;
								if (currentLevelIdx == unlockedLevel) unlockedLevel++;
							}
							else state = GameState::WIN_GAME;
						}
					}
				}
			}
			if (const auto* mb = event->getIf<Event::MouseButtonPressed>()) {
				if (state == GameState::MENU) {
					for (int i = 0; i < (int)allLevels.size(); ++i) {
						if (FloatRect({ 250.f, 150.f + (i * 90.f) }, { 300.f, 60.f }).contains(mouseUI) && i <= unlockedLevel) loadLevel(i);
					}
				}
			}
		}

		if (state == GameState::PLAYING) {
			visualPos += (Vector2f(gridPos.x * tileSize, gridPos.y * tileSize) - visualPos) * (hasSpeedBoost ? 0.25f : basePlayerLerp);
			if (hasSpeedBoost) { potionTimer -= dt; if (potionTimer <= 0) hasSpeedBoost = false; }
			Vector2f diff = (visualPos + Vector2f(tileSize / 2.f, tileSize / 2.f)) - enemyVisualPos;
			float dist = sqrt(diff.x * diff.x + diff.y * diff.y);
			if (dist > 5.f) {
				Vector2f dir = diff / dist; float s = currentEnemySpeed * dt;
				auto isC = [&](Vector2f p) { int gx = p.x / tileSize, gy = p.y / tileSize; return (gy >= 0 && gy < (int)currentMap.size() && gx >= 0 && gx < (int)currentMap[0].size() && currentMap[gy][gx] != 1); };
				if (isC(enemyVisualPos + dir * s)) enemyVisualPos += dir * s;
				else if (isC(enemyVisualPos + Vector2f(dir.x * s, 0.f))) enemyVisualPos += Vector2f(dir.x * s, 0.f);
				else if (isC(enemyVisualPos + Vector2f(0.f, dir.y * s))) enemyVisualPos += Vector2f(0.f, dir.y * s);
			}
			if (dist < 60.f) state = GameState::JUMPSCARE;
			worldView.setCenter(visualPos + Vector2f(tileSize / 2.f, tileSize / 2.f));
		}

		window.clear(Color::Black);

		if (state == GameState::SPLASH_SCREEN) {
			window.setView(uiView);
			float alphaFac = (splashTimer > 3.0f) ? (6.0f - splashTimer) / 3.0f : splashTimer / 3.0f;
			int alphaValue = static_cast<int>(255 * alphaFac);
			splashSprite.setColor(Color(255, 255, 255, alphaValue));
			window.draw(splashSprite);
		}
		else if (state == GameState::START_SCREEN || state == GameState::MENU || state == GameState::INSTRUCTIONS || state == GameState::WIN_GAME) {
			window.setView(uiView);
			Sprite bg(uiBackTex); bg.setScale({ 800.f / uiBackTex.getSize().x, 600.f / uiBackTex.getSize().y });
			window.draw(bg);

			if (state == GameState::START_SCREEN) {
				Text t(font, "I Maze U", 70); centerText(t, 100); window.draw(t);
				Text i(font, "Press [ENTER] to Begin", 25); centerText(i, 300); window.draw(i);
			}
			else if (state == GameState::INSTRUCTIONS) {
				Text t(font, "SURVIVAL GUIDE", 50); t.setFillColor(Color::Red); centerText(t, 80); window.draw(t);
				Text m(font, "CONTROLS:\n[WASD] to Move\n[ESC] to Pause\n[M] to Mute\n\nOBJECTIVE:\n1. Collect ALL Potions to unlock Exit\n2. Potions give YOU a Speed Boost\n3. Reach the Exit Portal to win", 22);
				centerText(m, 280); window.draw(m);
				Text start(font, "Press [ENTER] to continue to Menu", 20); start.setFillColor(Color::Yellow); centerText(start, 500); window.draw(start);
			}
			else if (state == GameState::MENU) {
				for (int i = 0; i < (int)allLevels.size(); i++) {
					bool L = i > unlockedLevel;
					Text t(font, L ? "LOCKED" : "LEVEL " + to_string(i + 1), 40);
					centerText(t, 180.f + (i * 90.f));
					t.setFillColor(L ? Color(100, 100, 100) : t.getGlobalBounds().contains(mouseUI) ? Color::Yellow : Color::White);
					window.draw(t);
				}
			}
			else if (state == GameState::WIN_GAME) {
				RectangleShape overlay({ 800.f, 600.f }); overlay.setFillColor(Color(0, 0, 0, 150)); window.draw(overlay);
				Text t(font, "CONGRATULATIONS!", 60); t.setFillColor(Color::Yellow); centerText(t, 150); window.draw(t);

				// Added the new text here
				Text s(font, "KINABOG MO SIS", 35); s.setFillColor(Color(255, 105, 180)); centerText(s, 230); window.draw(s);

				Text m(font, "YOU HAVE CONQUERED ALL LEVELS\nAND ESCAPED THE MAZE!", 30); centerText(m, 320); window.draw(m);
				Text r(font, "TANI MAKAPASAR 2ND TERM", 20); r.setFillColor(Color::Cyan); centerText(r, 420); window.draw(r);
				Text exit(font, "Press [ENTER] to return to Menu", 18); centerText(exit, 520); window.draw(exit);
			}
		}
		else if (state == GameState::JUMPSCARE) {
			window.setView(uiView);
			Sprite j(jumpTex); j.setScale({ 800.f / jumpTex.getSize().x, 600.f / jumpTex.getSize().y });
			window.draw(j);
			Text m(font, "YOU GOT RICKROLLED!", 40); centerText(m, 480); window.draw(m);
			Text sub(font, "Press [ENTER] to Retry or [ESC] for Menu", 20); centerText(sub, 540); window.draw(sub);
		}
		else {
			window.setView(worldView);
			for (int y = 0; y < (int)currentMap.size(); y++) {
				for (int x = 0; x < (int)currentMap[y].size(); x++) {
					Texture& tx = (currentMap[y][x] == 1) ? wallTex : (currentMap[y][x] == 4) ? goalTex : (currentMap[y][x] == 2) ? potionTex : grassTex;
					Sprite s(tx); s.setPosition({ x * tileSize, y * tileSize });
					s.setScale({ tileSize / tx.getSize().x, tileSize / tx.getSize().y });
					window.draw(s);
				}
			}
			Sprite p(playerTex), e(enemyTex);
			p.setScale({ tileSize * 0.7f / playerTex.getSize().x, tileSize * 0.7f / playerTex.getSize().x });
			e.setScale({ tileSize * 0.7f / enemyTex.getSize().x, tileSize * 0.7f / enemyTex.getSize().x });
			p.setPosition(visualPos + Vector2f(tileSize * 0.15f, tileSize * 0.15f));
			e.setOrigin({ enemyTex.getSize().x / 2.f, enemyTex.getSize().y / 2.f });
			e.setPosition(enemyVisualPos);
			window.draw(p); window.draw(e);

			window.setView(uiView);
			string uiString = "Potions: " + to_string(potionsGathered) + " / " + to_string(totalPotionsInLevel);
			Text pCount(font, uiString, 20); pCount.setPosition({ 20.f, 20.f }); pCount.setOutlineThickness(2.f); pCount.setOutlineColor(Color::Black);
			if (potionsRemaining == 0) { pCount.setString("PORTAL ACTIVE! (" + to_string(potionsGathered) + "/" + to_string(totalPotionsInLevel) + ")"); pCount.setFillColor(Color::Green); }
			else if (hasSpeedBoost) {
				pCount.setFillColor(Color::Yellow);
				Text tLabel(font, "SPEED BOOST: " + to_string((int)potionTimer + 1) + "s", 18);
				tLabel.setPosition({ 20.f, 50.f }); tLabel.setOutlineThickness(2.f); window.draw(tLabel);
			}
			window.draw(pCount);

			if (state == GameState::PAUSED) {
				RectangleShape o({ 800.f, 600.f }); o.setFillColor(Color(0, 0, 0, 150)); window.draw(o);
				Text pt(font, "PAUSED", 60); centerText(pt, 200); window.draw(pt);
				Text pSub(font, "Press [ENTER] to Resume or [Q] to Quit", 20); centerText(pSub, 300); window.draw(pSub);
			}
			else if (state == GameState::LEVEL_COMPLETE) {
				RectangleShape o({ 800.f, 600.f }); o.setFillColor(Color(0, 0, 0, 180)); window.draw(o);
				Text wt(font, "LEVEL ACCOMPLISHED!", 50); wt.setFillColor(Color::Cyan); centerText(wt, 250); window.draw(wt);
				Text sub(font, "Press [ENTER] for Next Level or [ESC] for Menu", 20); centerText(sub, 330); window.draw(sub);
			}
		}

		Text mt(font, isMuted ? "UNMUTE" : "MUTE", 18); mt.setPosition({ 700.f, 20.f });
		mt.setFillColor(mt.getGlobalBounds().contains(mouseUI) ? Color::Yellow : isMuted ? Color::Red : Color::White);
		window.draw(mt);
		window.display();
	}
	return 0;
}