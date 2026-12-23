#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr float BASE_SCALE = 1.0f;
    constexpr float PULSE_STRENGTH = 0.5f;

    struct SavedScale {
        Ref<CCSprite> sprite;
        float x;
        float y;
    };

    std::vector<SavedScale> s_saved;
    void setVisualScale(CCSprite* sprite, float x, float y) {
        sprite->CCSprite::setScaleX(x);
        sprite->CCSprite::setScaleY(y);
    }

    void restoreScales() {
        for (auto& saved : s_saved) {
            setVisualScale(saved.sprite, saved.x, saved.y);
        }
        s_saved.clear();
    }

    float musicLevel(float dt) {
        static float s_peak = 0.f;
        auto group = FMODAudioEngine::get()->m_backgroundMusicChannel;
        if (!group) return 0.f;
        FMOD::DSP* dsp = nullptr;
        if (group->getDSP(FMOD_CHANNELCONTROL_DSP_HEAD, &dsp) != FMOD_OK || !dsp) return 0.f;
        dsp->setMeteringEnabled(false, true);
        FMOD_DSP_METERING_INFO info = {};
        if (dsp->getMeteringInfo(nullptr, &info) != FMOD_OK || info.numchannels <= 0) return 0.f;
        float rms = 0.f;
        for (int i = 0; i < std::min<int>(info.numchannels, 32); i++) {
            rms = std::max(rms, info.rmslevel[i]);
        }
        s_peak = std::max({ rms, s_peak - s_peak * dt * 0.5f, 0.001f });
        float level = std::clamp(rms / s_peak, 0.f, 1.f);
        return level * level * level;
    }

    void pulseNode(CCNode* node, float scale) {
        if (!node || !node->isVisible()) return;
        if (auto sprite = typeinfo_cast<CCSprite*>(node)) {
            float x = sprite->getScaleX();
            float y = sprite->getScaleY();
            s_saved.push_back({ sprite, x, y });
            setVisualScale(sprite, x * scale, y * scale);
            return;
        }
        for (auto child : CCArrayExt<CCNode*>(node->getChildren())) {
            pulseNode(child, scale);
        }
    }
}

class $modify(PulseScheduler, CCScheduler) {
    void update(float dt) {
        restoreScales();
        CCScheduler::update(dt);
        auto layer = PlayLayer::get();
        if (!layer || !layer->m_objectLayer) return;
        pulseNode(layer->m_objectLayer, BASE_SCALE + musicLevel(dt) * PULSE_STRENGTH);
    }
};
