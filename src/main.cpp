#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <algorithm>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr float BASE_SCALE = 0.9f;
    constexpr float PULSE_STRENGTH = 0.35f;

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
        auto audio = FMODAudioEngine::get();
        audio->enableMetering();
        float level = std::clamp(audio->m_pulse1, 0.f, 1.f);
        pulseNode(layer->m_objectLayer, BASE_SCALE + level * PULSE_STRENGTH);
    }
};
