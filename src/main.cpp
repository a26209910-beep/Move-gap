#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>

using namespace geode::prelude;

// ---------- Noclip ----------
class $modify(NoclipPlayLayer, PlayLayer) {
	void destroyPlayer(PlayerObject* player, GameObject* obj) {
		// m_anticheatSpike is the game's own safety spike, always let it kill
		if (Mod::get()->getSettingValue<bool>("noclip") && obj != m_anticheatSpike) {
			return;
		}
		PlayLayer::destroyPlayer(player, obj);
	}
};

// ---------- Autoclicker P1 / P2 ----------
class $modify(ClickerLayer, GJBaseGameLayer) {
	struct Fields {
		int m_tick1 = 0;
		int m_tick2 = 0;
		bool m_down1 = false;
		bool m_down2 = false;
	};

	void runClicker(bool isP1, int& tick, bool& down) {
		auto hold = Mod::get()->getSettingValue<int64_t>("click-hold-frames");
		auto release = Mod::get()->getSettingValue<int64_t>("click-release-frames");
		tick++;
		if (down && tick >= hold) {
			down = false;
			tick = 0;
			this->handleButton(false, 1, isP1);
		}
		else if (!down && tick >= release) {
			down = true;
			tick = 0;
			this->handleButton(true, 1, isP1);
		}
	}

	void processCommands(float dt) {
		GJBaseGameLayer::processCommands(dt);

		// only inside a real level, not in the editor
		if (!PlayLayer::get()) return;

		auto f = m_fields.self();
		if (Mod::get()->getSettingValue<bool>("autoclicker-p1")) {
			this->runClicker(true, f->m_tick1, f->m_down1);
		}
		if (Mod::get()->getSettingValue<bool>("autoclicker-p2")) {
			this->runClicker(false, f->m_tick2, f->m_down2);
		}
	}
}; 
