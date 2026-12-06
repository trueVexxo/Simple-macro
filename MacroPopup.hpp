#pragma once
#include <Geode/Geode.hpp>

class MacroPopup : public geode::Popup<> {
protected:
	cocos2d::CCLabelBMFont* m_status = nullptr;
	geode::TextInput* m_nameInput = nullptr;
	PauseLayer* m_pause = nullptr;

	bool setup() override;
	void refresh();
	CCMenuItemSpriteExtra* makeButton(char const* text, cocos2d::SEL_MenuHandler cb, char const* bg);

	void onRecord(cocos2d::CCObject*);
	void onReplay(cocos2d::CCObject*);
	void onStop(cocos2d::CCObject*);
	void onSave(cocos2d::CCObject*);
	void onLoad(cocos2d::CCObject*);

	std::string name() const;

public:
	static MacroPopup* create(PauseLayer* pause);
};
