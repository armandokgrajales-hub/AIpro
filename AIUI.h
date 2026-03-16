#pragma once
#include <Geode/Geode.hpp>

using namespace geode::prelude;

class AIUI : public CCNode {
public:
    static AIUI* create();
    bool init() override;

    void updateStats(int attempts, int deaths, float percent, bool enabled);

private:
    CCLabelBMFont* m_labelAttempts = nullptr;
    CCLabelBMFont* m_labelDeaths   = nullptr;
    CCLabelBMFont* m_labelPercent  = nullptr;
    CCLabelBMFont* m_labelStatus   = nullptr;
    CCLayerColor*  m_bg            = nullptr;
};
