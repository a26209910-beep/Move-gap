#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <algorithm>
#include <cfloat>

using namespace geode::prelude;

// Moving Wave Gap Spam
// Every physics step the wave is pressed or released so that on average it
// moves toward a target height (the center of the gap ahead, or a fixed Y).
// The press/release pattern is a sigma-delta duty cycle: duty 0.5 = flat
// (pure spam), >0.5 = climbs, <0.5 = descends.
class $modify(WaveGapLayer, GJBaseGameLayer) {
	struct Fields {
		float m_acc[2] = {0.f, 0.f};
		bool m_down[2] = {false, false};
		float m_gapY[2] = {0.f, 0.f};
		bool m_hasGap[2] = {false, false};
		int m_tick = 0;
	};

	// Looks for the nearest solid/hazard above and below the player within
	// `lookahead` units ahead, and returns the middle between them.
	bool findGapCenter(PlayerObject* p, float& out) {
		auto pos = p->getPosition();
		float lookahead = static_cast<float>(
			Mod::get()->getSettingValue<double>("wave-lookahead")
		);
		float top = FLT_MAX;
		float bottom = -FLT_MAX;

		for (auto obj : CCArrayExt<GameObject*>(m_objects)) {
			if (!obj) continue;
			auto type = obj->m_objectType;
			if (type != GameObjectType::Solid &&
				type != GameObjectType::Hazard &&
				type != GameObjectType::Slope) continue;

			auto r = obj->getObjectRect();
			if (r.getMaxX() < pos.x || r.getMinX() > pos.x + lookahead) continue;

			if (r.getMidY() > pos.y) top = std::min(top, r.getMinY());
			else bottom = std::max(bottom, r.getMaxY());
		}

		if (top == FLT_MAX || bottom == -FLT_MAX) return false;
		out = (top + bottom) * 0.5f;
		return true;
	}

	void setButton(int i, bool isP1, bool down) {
		auto f = m_fields.self();
		if (f->m_down[i] == down) return;
		f->m_down[i] = down;
		this->handleButton(down, 1, isP1);
	}

	void waveStep(PlayerObject* p, bool isP1, int i) {
		auto f = m_fields.self();

		// not a wave right now: release anything we were holding
		if (!p || !p->m_isDart) {
			this->setButton(i, isP1, false);
			return;
		}

		auto mode = Mod::get()->getSettingValue<std::string>("wave-target-mode");
		float target;
		if (mode == "Gap center") {
			// scanning all objects is expensive, so do it every 4th step
			if (f->m_tick % 4 == 0) {
				f->m_hasGap[i] = this->findGapCenter(p, f->m_gapY[i]);
			}
			if (!f->m_hasGap[i]) {
				this->setButton(i, isP1, false);
				return;
			}
			target = f->m_gapY[i];
		}
		else {
			target = static_cast<float>(
				Mod::get()->getSettingValue<double>("wave-fixed-y")
			);
		}

		float gain = static_cast<float>(Mod::get()->getSettingValue<double>("wave-gain"));
		float err = target - p->getPositionY();
		float duty = std::clamp(0.5f + err * gain, 0.f, 1.f);

		// with flipped gravity holding the button moves the wave down
		if (p->m_isUpsideDown) duty = 1.f - duty;

		f->m_acc[i] += duty;
		bool wantDown = f->m_acc[i] >= 1.f;
		if (wantDown) f->m_acc[i] -= 1.f;

		this->setButton(i, isP1, wantDown);
	}

	void processCommands(float dt) {
		GJBaseGameLayer::processCommands(dt);

		if (!PlayLayer::get()) return;
		if (!Mod::get()->getSettingValue<bool>("wave-gap-spam")) return;

		m_fields.self()->m_tick++;

		this->waveStep(m_player1, true, 0);
		if (m_gameState.m_isDualMode && m_player2) {
			this->waveStep(m_player2, false, 1);
		}
	}
}; 
