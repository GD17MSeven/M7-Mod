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
    std::vector<CCScale9Sprite*> m_tabBgs;

    void rebuildList() {
        if (!m_scroll) return;
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        for (int i = 0; i < 5; i++) {
            if (i == 4) {
                m_tabBgs[i]->setColor(m_tab == 4 ? ccc3(255, 210, 30) : ccc3(180, 140, 20));
                m_tabBgs[i]->setOpacity(m_tab == 4 ? 230 : 150);
            } else {
                m_tabBgs[i]->setColor(m_tab == i ? ccc3(130, 70, 255) : ccc3(30, 30, 40));
                m_tabBgs[i]->setOpacity(m_tab == i ? 220 : 150);
            }
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu);

        // ABA 5: ORBS, DIAMONDS, MOONS, MORE... (AMARELA)
        if (m_tab == 4) {
            static const std::vector<CurrencyRow> rows = {
                {"Mana Orbs", "14", {0, 235, 255}},
                {"Diamonds", "13", {120, 245, 255}},
                {"Moons", "28", {150, 190, 255}},
                {"Stars", "6", {255, 230, 60}},
                {"User Coins", "12", {225, 225, 225}},
                {"Secret Coins", "8", {255, 205, 50}},
                {"Demons", "5", {255, 95, 95}}
            };

            float rowH = 34.f;
            float totalH = std::max(m_scroll->getContentSize().height, rows.size() * rowH + 34.f);
            content->setContentSize({m_scroll->getContentSize().width, totalH});
            float y = totalH - 16.f;

            auto hdr = CCLabelBMFont::create("Orbs, Diamonds, Moons & Stats:", "goldFont.fnt");
            hdr->setScale(0.45f);
            hdr->setColor({255, 235, 70});
            hdr->setPosition({content->getContentSize().width / 2, y});
            content->addChild(hdr);
            y -= 28.f;

            auto gsm = GameStatsManager::sharedState();
            for (auto const& r : rows) {
                int curVal = gsm ? gsm->getStat(r.statId.c_str()) : 0;
                auto lbl = CCLabelBMFont::create(fmt::format("{}: {}", r.name, curVal).c_str(), "bigFont.fnt");
                lbl->setScale(0.32f);
                lbl->setColor(r.color);
                lbl->setAnchorPoint({0.f, 0.5f});
                lbl->setPosition({8.f, y});
                content->addChild(lbl);

                int amts[] = {-1000, 1000, 10000, 100000};
                const char* txts[] = {"-1K", "+1K", "+10K", "+100K"};
                for (int b = 0; b < 4; b++) {
                    auto bSpr = ButtonSprite::create(
                        txts[b], 32, true, "bigFont.fnt",
                        b == 0 ? "GJ_button_06.png" : "GJ_button_03.png", 18.f, 0.30f
                    );
                    auto btn = CCMenuItemSpriteExtra::create(bSpr, this, menu_selector(M7MenuPopup::onCurrency));
                    btn->setID(r.statId);
                    btn->setTag(amts[b]);
                    btn->setPosition({188.f + b * 38.f, y});
                    menu->addChild(btn);
                }
                y -= rowH;
            }
            m_scroll->moveToTop();
            return;
        }

        // ABAS 0..3
        auto const& opts = getTabOptions(m_tab);
        float rowH = 26.f;
        float extra = (m_tab == 0 || m_tab == 3) ? 32.f : 4.f;
        float totalH = std::max(m_scroll->getContentSize().height, opts.size() * rowH + extra + 8.f);
        content->setContentSize({m_scroll->getContentSize().width, totalH});
        float y = totalH - 16.f;

        if (m_tab == 0) {
            auto spTitle = CCLabelBMFont::create("Speedhack:", "goldFont.fnt");
            spTitle->setScale(0.50f);
            spTitle->setAnchorPoint({0.f, 0.5f});
            spTitle->setPosition({10.f, y});
            content->addChild(spTitle);

            auto spSpr = ButtonSprite::create(
                fmt::format("{:.2f}x", m7Speed()).c_str(), 55, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.40f
            );
            auto spBtn = CCMenuItemSpriteExtra::create(spSpr, this, menu_selector(M7MenuPopup::onSpeed));
            spBtn->setPosition({content->getContentSize().width - 42.f, y});
            menu->addChild(spBtn);
            y -= 30.f;
        } else if (m_tab == 3) {
            const char* posNames[] = {"Top-Left", "Top-Right", "Bot-Left", "Bot-Right"};
            auto pTitle = CCLabelBMFont::create("Labels Corner:", "goldFont.fnt");
            pTitle->setScale(0.50f);
            pTitle->setAnchorPoint({0.f, 0.5f});
            pTitle->setPosition({10.f, y});
            content->addChild(pTitle);

            auto pSpr = ButtonSprite::create(
                posNames[m7LabelPos() % 4], 70, true, "bigFont.fnt", "GJ_button_05.png", 20.f, 0.38f
            );
            auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(M7MenuPopup::onPos));
            pBtn->setPosition({content->getContentSize().width - 48.f, y});
            menu->addChild(pBtn);
            y -= 30.f;
        }

        for (size_t i = 0; i < opts.size(); i++) {
            auto const& opt = opts[i];
            auto lbl = CCLabelBMFont::create(opt.label.c_str(), "bigFont.fnt");
            lbl->setScale(0.34f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({10.f, y});
            content->addChild(lbl);

            auto tog = CCMenuItemToggler::createWithStandardSprites(
                this, menu_selector(M7MenuPopup::onToggle), 0.58f
            );
            tog->setID(opt.id);
            tog->toggle(m7Get(opt.id, opt.defVal));
            tog->setPosition({content->getContentSize().width - 22.f, y});
            menu->addChild(tog);
            y -= rowH;
        }
        m_scroll->moveToTop();
    }

    bool init() {
        if (!Popup::init(455.f, 265.f, "square02_001.png")) return false;

        this->setOpacity(110);
        if (m_bgSprite) {
            m_bgSprite->setColor({12, 12, 18});
            m_bgSprite->setOpacity(165);
        }

        auto sz = m_mainLayer->getContentSize();

        auto topBar = CCScale9Sprite::create("square02_001.png");
        topBar->setColor({18, 18, 28});
        topBar->setOpacity(190);
        topBar->setContentSize({sz.width - 12.f, 28.f});
        topBar->setPosition({sz.width / 2, sz.height - 20.f});
        m_mainLayer->addChild(topBar);

        auto title = CCLabelBMFont::create("M7 MOD", "bigFont.fnt");
        title->setScale(0.45f);
        title->setColor({180, 130, 255});
        title->setPosition({sz.width / 2, sz.height - 20.f});
        m_mainLayer->addChild(title);

        auto sideMenu = CCMenu::create();
        sideMenu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(sideMenu);

        const char* tabNames[] = {
            "Gameplay",
            "Visual",
            "Creator",
            "Labels",
            "Orbs, Moons..."
        };

        for (int i = 0; i < 5; i++) {
            auto tabBg = CCScale9Sprite::create("square02_001.png");
            tabBg->setContentSize({104.f, 32.f});
            m_tabBgs.push_back(tabBg);

            auto tabLbl = CCLabelBMFont::create(tabNames[i], "bigFont.fnt");
            tabLbl->setScale(i == 4 ? 0.27f : 0.34f);
            if (i == 4) tabLbl->setColor({255, 245, 90});
            tabLbl->setPosition(tabBg->getContentSize() / 2);
            tabBg->addChild(tabLbl);

            auto btn = CCMenuItemSpriteExtra::create(tabBg, this, menu_selector(M7MenuPopup::onTab));
            btn->setTag(i);
            btn->setPosition({60.f, sz.height - 56.f - i * 38.f});
            sideMenu->addChild(btn);
        }

        auto listBg = CCScale9Sprite::create("square02_001.png");
        listBg->setColor({10, 10, 15});
        listBg->setOpacity(135);
        listBg->setContentSize({328.f, 212.f});
        listBg->setPosition({282.f, 118.f});
        m_mainLayer->addChild(listBg);

        m_scroll = ScrollLayer::create({324.f, 208.f});
        m_scroll->setPosition({120.f, 14.f});
        m_mainLayer->addChild(m_scroll);

        rebuildList();
        return true;
    }

    void onTab(CCObject* s) { m_tab = s->getTag(); rebuildList(); }
    void onCurrencyClick(CCObject* s) {
        auto b = static_cast<CCMenuItemSpriteExtra*>(s);
        m7AddCurrency(b->getID(), b->getTag());
        rebuildList();
    }
    void onToggle(CCObject* s) {
        auto t = static_cast<CCMenuItemToggler*>(s);
        m7Set(t->getID(), !t->isToggled());
    }
    void onSpeed(CCObject*) {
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

// BOTAO FLUTUANTE ESTILO QOLMOD MOBILE (TRANSLUCIDO E ARRASTAVEL!)
class M7FloatingButton : public CCLayer {
protected:
    CircleButtonSprite* m_spr = nullptr;
    CCPoint m_touchStart;
    CCPoint m_btnStart;
    bool m_dragging = false;

    bool init() {
        if (!CCLayer::init()) return false;
        this->setTouchMode(kCCTouchesOneByOne);
        this->setTouchEnabled(true);
        this->setTouchPriority(-500);

        m_spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.0f, CircleBaseColor::DarkPurple, CircleBaseSize::Small
);
m_spr->setCascadeOpacityEnabled(true);
m_spr->setOpacity(115);
auto win = CCDirector::sharedDirector()->getWinSize();
float savedX = Mod::get()->getSavedValue("float_x", 28.f);
float savedY = Mod::get()->getSavedValue("float_y", win.height / 2.f);
m_spr->setPosition({
std::clamp(savedX, 20.f, win.width - 20.f),
std::clamp(savedY, 20.f, win.height - 20.f)
});
this->addChild(m_spr);
return true;
}
bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
if (!m_spr || !m_spr->isVisible()) return false;
CCPoint pos = touch->getLocation();
if (m_spr->getPosition().getDistance(pos) <= 24.f) {
m_touchStart = pos;
m_btnStart = m_spr->getPosition();
m_dragging = false;
m_spr->setOpacity(235);
m_spr->setScale(1.08f);
return true;
}
return false;
}
void ccTouchMoved(CCTouch* touch, CCEvent*) override {
CCPoint pos = touch->getLocation();
if (!m_dragging && pos.getDistance(m_touchStart) > 6.f) {
m_dragging = true;
}
if (m_dragging) {
auto win = CCDirector::sharedDirector()->getWinSize();
CCPoint delta = pos - m_touchStart;
float nx = std::clamp(m_btnStart.x + delta.x, 20.f, win.width - 20.f);
float ny = std::clamp(m_btnStart.y + delta.y, 20.f, win.height - 20.f);
m_spr->setPosition({nx, ny});
}
}
void ccTouchEnded(CCTouch*, CCEvent*) override {
m_spr->setOpacity(115);
m_spr->setScale(1.0f);
if (m_dragging) {
Mod::get()->setSavedValue("float_x", m_spr->getPositionX());
Mod::get()->setSavedValue("float_y", m_spr->getPositionY());
} else {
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
m_dragging = false;
}
public:
static M7FloatingButton* create() {
auto r = new M7FloatingButton();
if (r && r->init()) { r->autorelease(); return r; }
delete r;
return nullptr;
}
};
