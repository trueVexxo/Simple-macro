#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include "Macro.hpp"
#include "MacroPopup.hpp"

using namespace geode::prelude;

// ---------- Input recording / replaying ----------
class $modify(MacroGameLayer, GJBaseGameLayer) {
	void processCommands(float dt) {
		auto& m = MacroManager::get();
		bool active = PlayLayer::get() != nullptr;

		if (active && m.mode == MacroMode::Replaying) {
			while (m.cursor < m.inputs.size() && m.inputs[m.cursor].frame <= m.frame) {
				auto const& in = m.inputs[m.cursor++];
				m.injecting = true;
				GJBaseGameLayer::handleButton(in.down, in.button, in.player1);
				m.injecting = false;
			}
		}

		GJBaseGameLayer::processCommands(dt);

		if (active && m.mode != MacroMode::Idle) m.frame++;
	}

	void handleButton(bool down, int button, bool isPlayer1) {
		auto& m = MacroManager::get();
		if (PlayLayer::get()) {
			if (m.mode == MacroMode::Recording) {
				m.inputs.push_back({m.frame, button, down, isPlayer1});
			}
			else if (m.mode == MacroMode::Replaying && !m.injecting &&
				Mod::get()->getSettingValue<bool>("block-input")) {
				return;
			}
		}
		GJBaseGameLayer::handleButton(down, button, isPlayer1);
	}
};

// ---------- Attempt lifecycle ----------
class $modify(MacroPlayLayer, PlayLayer) {
	struct Fields {
		CCLabelBMFont* hud = nullptr;
	};

	void setupHasCompleted() {
		PlayLayer::setupHasCompleted();
		auto label = CCLabelBMFont::create("", "bigFont.fnt");
		label->setScale(0.4f);
		label->setAnchorPoint({0.f, 1.f});
		label->setOpacity(190);
		label->setVisible(false);
		auto win = CCDirector::get()->getWinSize();
		label->setPosition({8.f, win.height - 8.f});
		m_uiLayer->addChild(label, 100);
		m_fields->hud = label;
	}

	void postUpdate(float dt) {
		PlayLayer::postUpdate(dt);
		auto& m = MacroManager::get();
		auto hud = m_fields->hud;
		if (!hud) return;
		if (m.mode == MacroMode::Idle) {
			hud->setVisible(false);
			return;
		}
		hud->setVisible(true);
		bool rec = m.mode == MacroMode::Recording;
		hud->setString(fmt::format("{} f{}", rec ? "REC" : "PLAY", m.frame).c_str());
		hud->setColor(rec ? ccColor3B{255, 80, 80} : ccColor3B{90, 255, 150});
	}

	void resetLevel() {
		PlayLayer::resetLevel();
		MacroManager::get().resetAttempt();
	}

	void levelComplete() {
		auto& m = MacroManager::get();
		if (m.mode == MacroMode::Recording) {
			MacroManager::notify(
				fmt::format("Recorded {} inputs. Save it from the pause menu!", m.inputs.size())
			);
			m.mode = MacroMode::Idle;
		}
		else if (m.mode == MacroMode::Replaying) {
			m.mode = MacroMode::Idle;
		}
		PlayLayer::levelComplete();
	}

	void onQuit() {
		auto& m = MacroManager::get();
		if (m.mode != MacroMode::Idle) m.mode = MacroMode::Idle;
		m.frame = 0;
		m.cursor = 0;
		PlayLayer::onQuit();
	}
};

// ---------- Pause menu UI ----------
class $modify(MacroPauseLayer, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();

		auto win = CCDirector::get()->getWinSize();
		auto menu = CCMenu::create();
		menu->setID("macro-menu"_spr);
		menu->setPosition({0.f, 0.f});

		auto spr = ButtonSprite::create("Macro", "goldFont.fnt", "GJ_button_01.png", 0.8f);
		spr->setScale(0.7f);
		auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(MacroPauseLayer::onMacro));
		btn->setPosition({win.width - 50.f, 28.f});
		menu->addChild(btn);

		this->addChild(menu, 10);
	}

	void onMacro(CCObject*) {
		MacroPopup::create(this)->show();
	}
};
