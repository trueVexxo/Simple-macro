#include "Macro.hpp"
#include <filesystem>
#include <fstream>
#include <sstream>

using namespace geode::prelude;

MacroManager& MacroManager::get() {
	static MacroManager instance;
	return instance;
}

void MacroManager::startRecording() {
	inputs.clear();
	frame = 0;
	cursor = 0;
	mode = MacroMode::Recording;
}

void MacroManager::startReplay() {
	frame = 0;
	cursor = 0;
	mode = MacroMode::Replaying;
}

void MacroManager::stop() {
	mode = MacroMode::Idle;
	frame = 0;
	cursor = 0;
}

void MacroManager::resetAttempt() {
	frame = 0;
	cursor = 0;
	if (mode == MacroMode::Recording) inputs.clear();
}

void MacroManager::notify(std::string const& text, bool ok) {
	if (!Mod::get()->getSettingValue<bool>("notifications")) return;
	Notification::create(
		text, ok ? NotificationIcon::Success : NotificationIcon::Error
	)->show();
}

static std::string sanitize(std::string name) {
	for (auto& c : name) {
		if (c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' ||
			c == '"' || c == '<' || c == '>' || c == '|') c = '_';
	}
	if (name.empty()) name = "macro";
	return name;
}

static std::filesystem::path macroPath(std::string const& name) {
	return Mod::get()->getSaveDir() / "macros" / (sanitize(name) + ".smacro");
}

bool MacroManager::save(std::string const& name) {
	if (inputs.empty()) return false;
	auto path = macroPath(name);
	std::error_code ec;
	std::filesystem::create_directories(path.parent_path(), ec);

	std::ofstream out(path);
	if (!out) return false;
	out << "SIMPLEMACRO 1\n";
	for (auto const& i : inputs) {
		out << i.frame << ' ' << i.button << ' ' << (i.down ? 1 : 0) << ' '
			<< (i.player1 ? 1 : 0) << '\n';
	}
	return out.good();
}

bool MacroManager::load(std::string const& name) {
	std::ifstream in(macroPath(name));
	if (!in) return false;

	std::string header;
	std::getline(in, header);
	if (header.rfind("SIMPLEMACRO", 0) != 0) return false;

	std::vector<MacroInput> loaded;
	std::string line;
	while (std::getline(in, line)) {
		std::istringstream ss(line);
		uint32_t f; int b, d, p;
		if (ss >> f >> b >> d >> p) {
			loaded.push_back({f, b, d != 0, p != 0});
		}
	}
	if (loaded.empty()) return false;
	inputs = std::move(loaded);
	return true;
}
