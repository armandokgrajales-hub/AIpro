#include "AIUI.h"

AIUI* AIUI::create() {
    auto* node = new AIUI();
    if (node && node->init()) {
        node->autorelease();
        return node;
    }
    CC_SAFE_DELETE(node);
    return nullptr;
}

bool AIUI::init() {
    if (!CCNode::init()) return false;

    // Semi-transparent background panel
    m_bg = CCLayerColor::create(ccc4(0, 0, 0, 140), 200.f, 80.f);
    if (!m_bg) return false;
    m_bg->setPosition({0.f, 0.f});
    this->addChild(m_bg, 0);

    auto makeLabel = [this](const char* text, float y) -> CCLabelBMFont* {
        auto* lbl = CCLabelBMFont::create(text, "chatFont.fnt");
        if (!lbl) return nullptr;
        lbl->setScale(0.55f);
        lbl->setAnchorPoint({0.f, 0.5f});
        lbl->setPosition({6.f, y});
        this->addChild(lbl, 1);
        return lbl;
    };

    m_labelStatus   = makeLabel("ProAI: OFF",  66.f);
    m_labelAttempts = makeLabel("Attempts: 0", 50.f);
    m_labelDeaths   = makeLabel("Deaths: 0",   34.f);
    m_labelPercent  = makeLabel("Best: 0.00%", 18.f);

    return true;
}

void AIUI::updateStats(int attempts, int deaths, float percent, bool enabled) {
    if (m_labelStatus)
        m_labelStatus->setString(enabled ? "ProAI: ON" : "ProAI: OFF");

    char buf[64];
    if (m_labelAttempts) {
        snprintf(buf, sizeof(buf), "Attempts: %d", attempts);
        m_labelAttempts->setString(buf);
    }
    if (m_labelDeaths) {
        snprintf(buf, sizeof(buf), "Deaths: %d", deaths);
        m_labelDeaths->setString(buf);
    }
    if (m_labelPercent) {
        snprintf(buf, sizeof(buf), "Best: %.2f%%", percent);
        m_labelPercent->setString(buf);
    }
}
