#pragma once
#include "M7State.hpp"
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>

struct CurrencyRow {
    std::string name;
    std::string statId;
    ccColor3B color;
};

class M7MenuPopup : public geode::Popup {
protected:
    int m_tab = 0; // 0=Gameplay, 1=Visual, 2=Creator, 3=Labels, 4=Orbs/Moons
    ScrollLayer* m_scroll = nullptr;
    std::vector<ButtonSprite*> m_tabSprs;

    void rebuildList() {
        if (!m_scroll) return;
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        for (int i = 0; i < 5; i++) {
            if (i == 4) {
                m_tabSprs[i]->updateBGImage(m_tab == 4 ? "GJ_button_03.png" : "GJ_button_05.png");
            } else {
                m_tabSprs[i]->updateBGImage(m_tab == i ? "GJ_button_01.png" : "GJ_button_04.png");
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu);

        // ABA 5: ORBS, DIAMONDS, MOONS, MORE... (AMARELA)
        if (m_tab == 4) {
            static const std::vector<CurrencyRow> rows = {
                {"Mana Orbs", "14", {0, 225, 255}},
                {"Diamonds", "13", {100, 240, 255}},
                {"Moons", "28", {140, 180, 255}},
                {"Stars", "6", {255, 225, 60}},
                {"User Coins", "12", {220, 220, 220}},
                {"Secret Coins", "8", {255, 200, 50}},
                {"Demons", "5", {255, 90, 90}}
            };

            float rowH = 34.f;
            float totalH = std::max(m_scroll->getContentSize().height, rows.size() * rowH + 36.f);
            content->setContentSize({m_scroll->getContentSize().width, totalH});

            float y = totalH - 18.f;
            auto warn = CCLabelBMFont::create("Click buttons to add/remove stats locally:", "goldFont.fnt");
            warn->setScale(0.48f);
            warn->setColor({255, 235, 80});
            warn->setPosition({content->getContentSize().width / 2, y});
            content->addChild(warn);
            y -= 28.f;

            auto gsm = GameStatsManager::sharedState();
            for (size_t i = 0; i < rows.size(); i++) {
                auto const& r = rows[i];
                int curVal = gsm ? gsm->getStat(r.statId.c_str()) : 0;

                auto lbl = CCLabelBMFont::create(
                    fmt::format("{}: {}", r.name, curVal).c_str(), "bigFont.fnt"
                );
                lbl->setScale(0.35f);
                lbl->setColor(r.color);
                lbl->setAnchorPoint({0.f, 0.5f});
                lbl->setPosition({10.f, y});
                content->addChild(lbl);

                int amounts[] = {-1000, 1000, 10000, 100000};
                const char* btnNames[] = {"-1K", "+1K", "+10K", "+100K"};
                for (int b = 0; b < 4; b++) {
                    auto bSpr = ButtonSprite::create(
                        btnNames[b], 36, true, "bigFont.fnt",
                        b == 0 ? "GJ_button_06.png" : "GJ_button_03.png", 20.f, 0.34f
                    );
                    auto btn = CCMenuItemSpriteExtra::create(
                        bSpr, this, menu_selector(M7MenuPopup::onCurrencyClick)
                    );
                    btn->setID(r.statId);
                    btn->setTag(amounts[b]);
                    btn->setPosition({228.f + b * 44.f, y});
                    menu->addChild(btn);
                }
                y -= rowH;
            }
            m_scroll->moveToTop();
            return;
        }

        // ABAS 0..3
        auto const& opts = getTabOptions(m_tab);
        float rowH = 28.f;
        float extraHeader = (m_tab == 0 || m_tab == 3) ? 34.f : 4.f;
        float totalH = std::max(m_scroll->getContentSize().height, opts.size() * rowH + extraHeader + 10.f);
        content->setContentSize({m_scroll->getContentSize().width, totalH});

        float y = totalH - 18.f;
        if (m_tab == 0) {
            auto spTitle = CCLabelBMFont::create("Speedhack Multiplier:", "goldFont.fnt");
            spTitle->setScale(0.55f);
            spTitle->setAnchorPoint({0.f, 0.5f});
            spTitle->setPosition({14.f, y});
            content->addChild(spTitle);

            auto spSpr = ButtonSprite::create(
                fmt::format("{:.2f}x", m7Speed()).c_str(), 60, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.45f
            );
            auto spBtn = CCMenuItemSpriteExtra::create(spSpr, this, menu_selector(M7MenuPopup::onCycleSpeed));
            spBtn->setPosition({content->getContentSize().width - 45.f, y});
            menu->addChild(spBtn);
            y -= 32.f;
        } else if (m_tab == 3) {
            const char* posNames[] = {"Top-Left", "Top-Right", "Bot-Left", "Bot-Right"};
            auto pTitle = CCLabelBMFont::create("Labels Corner:", "goldFont.fnt");
            pTitle->setScale(0.55f);
            pTitle->setAnchorPoint({0.f, 0.5f});
            pTitle->setPosition({14.f, y});
            content->addChild(pTitle);

            auto pSpr = ButtonSprite::create(
                posNames[m7LabelPos() % 4], 75, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.42f
            );
            auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(M7MenuPopup::onCyclePos));
            pBtn->setPosition({content->getContentSize().width - 52.f, y});
            menu->addChild(pBtn);
            y -= 32.f;
        }

        for (size_t i = 0; i < opts.size(); i++) {
            auto const& opt = opts[i];
            auto lbl = CCLabelBMFont::create(
                fmt::format("{}. {}", i + 1, opt.label).c_str(), "bigFont.fnt"
            );
            lbl->setScale(0.36f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({14.f, y});
            content->addChild(lbl);

            auto tog = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(M7MenuPopup::onToggleOption), 0.62f
            );
            tog->setID(opt.id);
            tog->toggle(m7Get(opt.id, opt.defVal));
            tog->setPosition({content->getContentSize().width - 26.f, y});
            menu->addChild(tog);
            y -= rowH;
        }
        m_scroll->moveToTop();
    }

    bool init() {
        // Fundo escuro translucido estilo QOLMod Mobile (da pra ver o jogo atras!)
        if (!Popup::init(445.f, 280.f, "square02_001.png")) return false;
        this->setOpacity(95);
        if (m_bgSprite) {
            m_bgSprite->setColor({12, 12, 18});
            m_bgSprite->setOpacity(175);
        }

        this->setTitle("M7 MOD MENU");

        auto sz = m_mainLayer->getContentSize();
        auto tabMenu = CCMenu::create();
        tabMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(tabMenu);

        const char* tabs[] = {"Gameplay", "Visual", "Creator", "Labels"};
        for (int i = 0; i < 4; i++) {
            auto spr = ButtonSprite::create(tabs[i], 82, true, "goldFont.fnt", "GJ_button_04.png", 22.f, 0.44f);
            m_tabSprs.push_back(spr);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7MenuPopup::onTab));
            btn->setTag(i);
            btn->setPosition({64.f + i * 105.f, sz.height - 46.f});
            tabMenu->addChild(btn);
        }

        auto yellowSpr = ButtonSprite::create(
            "Orbs, Diamonds, Moons, more...", 310, true, "goldFont.fnt", "GJ_button_03.png", 22.f, 0.45f
        );
        yellowSpr->m_label->setColor({255, 245, 70});
        m_tabSprs.push_back(yellowSpr);
        auto yellowBtn = CCMenuItemSpriteExtra::create(yellowSpr, this, menu_selector(M7MenuPopup::onTab));
        yellowBtn->setTag(4);
        yellowBtn->setPosition({sz.width / 2, sz.height - 74.f});
        tabMenu->addChild(yellowBtn);

        auto bg = CCScale9Sprite::create("square02_001.png");
        bg->setColor({8, 8, 12});
        bg->setOpacity(130);
        bg->setContentSize({412.f, 162.f});
        bg->setPosition({sz.width / 2, 110.f});
        m_mainLayer->addChild(bg);

        m_scroll = ScrollLayer::create({408.f, 158.f});
        m_scroll->setPosition({sz.width / 2 - 204.f, 31.f});
        m_mainLayer->addChild(m_scroll);

        auto hint = CCLabelBMFont::create("Drag the floating button anywhere on screen!", "chatFont.fnt");
        hint->setScale(0.52f);
        hint->setOpacity(180);
        hint->setPosition({sz.width / 2, 15.f});
        m_mainLayer->addChild(hint);

        rebuildList();
        return true;
    }

    void onTab(CCObject* s) { m_tab = s->getTag(); rebuildList(); }
    void onCurrencyClick(CCObject* s) {
        auto btn = static_cast<CCMenuItemSpriteExtra*>(s);
        m7AddCurrency(btn->getID(), btn->getTag());
        rebuildList();
    }
    void onToggleOption(CCObject* s) {
        auto tog = static_cast<CCMenuItemToggler*>(s);
        m7Set(tog->getID(), !tog->isToggled());
    }
    void onCycleSpeed(CCObject*) {
        float list[] = {1.0f, 0.25f, 0.5f, 0.75f, 1.25f, 1.5f, 2.0f, 3.0f};
        float cur = m7Speed(), next = 1.0f;
        for (int i = 0; i < 8; i++) if (std::abs(cur - list[i]) < 0.05f) { next = list[(i + 1) % 8]; break; }
        m7SetSpeed(next);
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(next);
        rebuildList();
    }
    void onPos(CCObject*) { m7SetLabelPos((m7LabelPos() + 1) % 4); rebuildList(); }

public:
    static M7MenuPopup* create() {
        auto r = new M7MenuPopup();
        if (r && r->init()) { r->autorelease(); return r; }
        delete r;
        return nullptr;
    }
};

// BOTAO FLUTUANTE ESTILO QOLMOD MOBILE (CCMENU ARRASTAVEL + TRANSLUCIDO)
class M7FloatingButton : public CCMenu {
protected:
    CCMenuItemSpriteExtra* m_btn = nullptr;
    CircleButtonSprite* m_spr = nullptr;
    CCPoint m_startTouch;
    CCPoint m_startPos;
    bool m_moved = false;

    bool init() {
        if (!CCMenu::init()) return false;
        this->setPosition({0.f, 0.f});

m_spr = CircleButtonSprite::createWithSpriteFrameName(
"GJ_optionsBtn_001.png", 1.0f, CircleBaseColor::DarkPurple, CircleBaseSize::Small
);
m_spr->setCascadeOpacityEnabled(true);
m_spr->setOpacity(135);
m_btn = CCMenuItemSpriteExtra::create(m_spr, this, menu_selector(M7FloatingButton::onBtnClick));
auto win = CCDirector::sharedDirector()->getWinSize();
float sx = Mod::get()->getSavedValue("float_x", 28.f);
float sy = Mod::get()->getSavedValue("float_y", win.height / 2.f);
m_btn->setPosition({
std::clamp(sx, 20.f, win.width - 20.f),
std::clamp(sy, 20.f, win.height - 20.f)
});
this->addChild(m_btn);
return true;
}
bool ccTouchBegan(CCTouch* touch, CCEvent* ev) override {
if (CCMenu::ccTouchBegan(touch, ev)) {
m_startTouch = touch->getLocation();
m_startPos = m_btn->getPosition();
m_moved = false;
m_spr->setOpacity(245);
return true;
}
return false;
}
void ccTouchMoved(CCTouch* touch, CCEvent* ev) override {
CCPoint pos = touch->getLocation();
if (!m_moved && pos.getDistance(m_startTouch) > 6.f) {
m_moved = true;
}
if (m_moved) {
auto win = CCDirector::sharedDirector()->getWinSize();
CCPoint d = pos - m_startTouch;
m_btn->setPosition({
std::clamp(m_startPos.x + d.x, 20.f, win.width - 20.f),
std::clamp(m_startPos.y + d.y, 20.f, win.height - 20.f)
});
} else {
CCMenu::ccTouchMoved(touch, ev);
}
}
void ccTouchEnded(CCTouch* touch, CCEvent* ev) override {
m_spr->setOpacity(135);
if (m_moved) {
m_btn->unselected();
m_pSelectedItem = nullptr;
m_eState = kCCMenuStateWaiting;
Mod::get()->setSavedValue("float_x", m_btn->getPositionX());
Mod::get()->setSavedValue("float_y", m_btn->getPositionY());
} else {
CCMenu::ccTouchEnded(touch, ev);
}
m_moved = false;
}
void onBtnClick(CCObject*) {
if (auto existing = CCScene::get()->getChildByID("m7-popup"_spr)) {
existing->removeFromParentAndCleanup(true);
} else {
auto pop = M7MenuPopup::create();
if (pop) {
pop->setID("m7-popup"_spr);
pop->show();
}
}
}
public:
static M7FloatingButton* create() {
auto r = new M7FloatingButton();
if (r && r->init()) { r->autorelease(); return r; }
delete r;
return nullptr;
}
};
