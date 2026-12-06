#include "MacroPopup.hpp"
#include "Macro.hpp"

using namespace geode::prelude;

MacroPopup* MacroPopup::create(PauseLayer* pause) {
	auto ret = new MacroPopup();
	ret->m_pause = pause;
	if (ret->initAnchored(300.f, 200.f)) {
		ret->autorelease();
		return ret;
	}
	CC_SAFE_DELETE(ret);
	return nullptr;
}

CCMenuItemSpriteExtra* MacroPopup::makeButton(char const* text, SEL_MenuHandler cb, char const* bg) {
	auto spr = ButtonSprite::create(text, "goldFont.fnt", bg, 0.8f);
	spr->setScale(0.75f);
	return CCMenuItemSpriteExtra::create(spr, this, cb);
}

bool MacroPopup::setup() {
	this->setTitle("Simple Macro");

	m_status = CCLabelBMFont::create("", "bigFont.fnt");
	m_status->setScale(0.45f);
	m_mainLayer->addChildAtPosition(m_status, Anchor::Top, {0.f, -50.f});

	m_nameInput = TextInput::create(200.f, "Macro name", "bigFont.fnt");
	m_nameInput->setString(Mod::get()->getSettingValue<std::string>("macro-name"));
	m_nameInput->setMaxCharCount(32);
	m_mainLayer->addChildAtPosition(m_nameInput, Anchor::Center, {0.f, 20.f});

	m_buttonMenu->addChildAtPosition(
		makeButton("Record", menu_selector(MacroPopup::onRecord), "GJ_button_06.png"),
		Anchor::Center, {-90.f, -30.f});
	m_buttonMenu->addChildAtPosition(
		makeButton("Replay", menu_selector(MacroPopup::onReplay), "GJ_button_01.png"),
		Anchor::Center, {0.f, -30.f});
	m_buttonMenu->addChildAtPosition(
		makeButton("Stop", menu_selector(MacroPopup::onStop), "GJ_button_06.png"),
		Anchor::Center, {90.f, -30.f});
	m_buttonMenu->addChildAtPosition(
		makeButton("Save", menu_selector(MacroPopup::onSave), "GJ_button_02.png"),
		Anchor::Center, {-50.f, -70.f});
	m_buttonMenu->addChildAtPosition(
		makeButton("Load", menu_selector(MacroPopup::onLoad), "GJ_button_02.png"),
		Anchor::Center, {50.f, -70.f});

	this->refresh();
	return true;
}

std::string MacroPopup::name() const {
	auto n = m_nameInput->getString();
	return n.empty() ? "macro" : n;
}

void MacroPopup::refresh() {
	auto& m = MacroManager::get();
	std::string text;
	ccColor3B color = {255, 255, 255};
	switch (m.mode) {
		case MacroMode::Recording:
			text = fmt::format("REC - {} inputs", m.inputs.size());
			color = {255, 90, 90};
			break;
		case MacroMode::Replaying:
			text = fmt::format("PLAYING - {} inputs", m.inputs.size());
			color = {90, 255, 150};
			break;
		default:
			text = fmt::format("Idle - {} inputs loaded", m.inputs.size());
	}
	m_status->setString(text.c_str());
	m_status->setColor(color);
}

void MacroPopup::onRecord(CCObject*) {
	MacroManager::get().startRecording();
	MacroManager::notify("Recording started");
	auto pause = m_pause;
	this->onClose(nullptr);
	if (pause) pause->onRestart(nullptr);
}

void MacroPopup::onReplay(CCObject*) {
	auto& m = MacroManager::get();
	if (m.inputs.empty()) {
		return MacroManager::notify("No macro loaded or recorded", false);
	}
	m.startReplay();
	MacroManager::notify(fmt::format("Replaying {} inputs", m.inputs.size()));
	auto pause = m_pause;
	this->onClose(nullptr);
	if (pause) pause->onRestart(nullptr);
}

void MacroPopup::onStop(CCObject*) {
	MacroManager::get().stop();
	MacroManager::notify("Stopped");
	this->refresh();
}

void MacroPopup::onSave(CCObject*) {
	auto n = name();
	Mod::get()->setSettingValue<std::string>("macro-name", n);
	if (MacroManager::get().save(n)) MacroManager::notify(fmt::format("Saved '{}'", n));
	else MacroManager::notify("Nothing to save (or write failed)", false);
}

void MacroPopup::onLoad(CCObject*) {
	auto n = name();
	Mod::get()->setSettingValue<std::string>("macro-name", n);
	if (MacroManager::get().load(n)) {
		MacroManager::notify(fmt::format("Loaded '{}' ({} inputs)", n, MacroManager::get().inputs.size()));
	} else {
		MacroManager::notify(fmt::format("Couldn't load '{}'", n), false);
	}
	this->refresh();
}
