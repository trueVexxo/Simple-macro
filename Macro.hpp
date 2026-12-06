#pragma once
#include <Geode/Geode.hpp>
#include <vector>
#include <string>

enum class MacroMode { Idle, Recording, Replaying };

struct MacroInput {
	uint32_t frame;
	int button;
	bool down;
	bool player1;
};

class MacroManager {
public:
	static MacroManager& get();

	MacroMode mode = MacroMode::Idle;
	std::vector<MacroInput> inputs;
	uint32_t frame = 0;
	size_t cursor = 0;
	bool injecting = false;

	void startRecording();
	void startReplay();
	void stop();
	void resetAttempt();

	bool save(std::string const& name);
	bool load(std::string const& name);

	static void notify(std::string const& text, bool ok = true);
};
