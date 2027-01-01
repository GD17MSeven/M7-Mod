#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/ScrollLayer.hpp>
#include <vector>
#include <string>

using namespace geode::prelude;

struct OptionDef { std::string id; std::string label; bool defVal = false; };
struct CurrencyRow { std::string name; std::string statId; ccColor3B color; };

struct M7Runtime {
    int noclipDeaths = 0;
    int clicks = 0;
    float timeElapsed = 0.f;
    float fps = 60.f;
    int frames = 0;
    float fpsTimer = 0.f;
    std::vector<CCRect> trail;
};

static M7Runtime g_rt;

bool m7Get(std::string const& id, bool def = false) { return Mod::get()->getSavedValue<bool>(id, def); }
void m7Set(std::string const& id, bool val) { Mod::get()->setSavedValue<bool>(id, val); }
float m7Speed() { return Mod::get()->getSavedValue<float>("gp_speed", 1.0f); }
void m7SetSpeed(float v) { Mod::get()->setSavedValue<float>("gp_speed", v); }
int m7LabelPos() { return Mod::get()->getSavedValue<int>("lbl_pos", 0); }
void m7SetLabelPos(int p) { Mod::get()->setSavedValue<int>("lbl_pos", p); }

bool m7HasCheats() {
    return m7Get("gp_noclip") || m7Get("gp_jumphack") || m7Get("gp_instantcomplete") ||
           m7Get("gp_nospike") || m7Speed() != 1.0f;
}

void m7AddCurrency(std::string const& statKey, int amount) {
    auto gsm = GameStatsManager::sharedState();
    if (!gsm) return;
    int next = std::max(0, gsm->getStat(statKey.c_str()) + amount);
    gsm->setStat(statKey.c_str(), next);
    if (auto gm = GameManager::sharedState()) gm->save();
    FMODAudioEngine::sharedEngine()->playEffect("buyItem01.ogg");
    Notification::create(fmt::format("Updated: {} ({}{})", next, amount >= 0 ? "+" : "", amount), NotificationIcon::Success)->show();
}

std::vector<OptionDef> const& getTabOptions(int tab) {
    static const std::vector<OptionDef> gp = {
        {"gp_noclip", "Noclip (Invincible)"},
        {"gp_safemode", "Auto Safe Mode", true},
        {"gp_jumphack", "Jump Hack (Infinite Air Jump)"},
        {"gp_instantcomplete", "Instant Complete Level"},
        {"gp_nospike", "Ignore Spikes"},
        {"gp_antigrav", "Force Upside-Down Gravity"},
        {"gp_mini", "Force Mini Mode"},
        {"gp_giant", "Force Normal Size"},
        {"gp_auto_prac", "Auto Practice on Start"},
        {"gp_practice_music", "Practice Music Sync"}
    };
    static const std::vector<OptionDef> vis = {
        {"vis_hitbox", "Show Hitboxes"},
        {"vis_hitbox_trail", "Show Hitbox Trail"},
        {"vis_hitbox_death", "Show Hitboxes on Death"},
        {"vis_hitbox_fill", "Fill Hitbox Interiors"},
        {"vis_hitbox_player", "Show Player Hitbox", true},
        {"vis_hitbox_hazards", "Show Hazard Hitboxes", true},
        {"vis_hitbox_solids", "Show Solid Hitboxes", true},
        {"vis_hitbox_portals", "Show Portal Hitboxes", true},
        {"vis_notrail", "Hide Icon Trail"},
        {"vis_alwaystrail", "Force Always Trail"},
        {"vis_noshake", "Disable Camera Shake"},
        {"vis_hideplayer", "Hide Player Icon"},
        {"vis_hideui", "Hide Progress Bar"},
        {"vis_hidepct", "Hide Percentage Text"}
    };
    static const std::vector<OptionDef> crt = {
        {"crt_copyhack", "Copy Hack (Any Online Level)"},
        {"crt_verifyhack", "Verify Hack (Upload Unverified)"},
        {"crt_icon_hack", "Unlock All Icons & Colors"}
    };
    static const std::vector<OptionDef> lbl = {
        {"lbl_watermark", "Label: M7 Mod Watermark", true},
        {"lbl_fps", "Label: FPS Counter"},
        {"lbl_cps", "Label: Clicks Counter"},
        {"lbl_noclip_acc", "Label: Noclip Accuracy (%)"},
        {"lbl_noclip_deaths", "Label: Noclip Deaths"},
        {"lbl_attempts", "Label: Current Attempt"},
        {"lbl_progress", "Label: Exact Progress (%)"},
        {"lbl_time", "Label: Session Time"},
        {"lbl_speed", "Label: Speedhack Multiplier"},
        {"lbl_pos_x", "Label: Player X Position"},
        {"lbl_pos_y", "Label: Player Y Position"},
        {"lbl_level_name", "Label: Level Name"},
        {"lbl_level_id", "Label: Level ID"},
        {"lbl_session_best", "Label: Session Best (%)"},
        {"lbl_safemode", "Label: Safe Mode Status"},
        {"lbl_cheats", "Label: Active Cheats"},
        {"lbl_ping", "Label: Frame Time (ms)"}
    };
    if (tab == 0) return gp;
    if (tab == 1) return vis;
    if (tab == 2) return crt;
    return lbl;
}

class M7MenuPopup : public geode::Popup {
protected:
    int m_tab = 0;
    ScrollLayer* m_scroll = nullptr;
    std::vector<ButtonSprite*> m_tabSprs;

    void rebuildList() {
        if (!m_scroll) return;
        auto content = m_scroll->m_contentLayer;
        content->removeAllChildren();

        for (int i = 0; i < 5; i++) {
            if (i == 4) m_tabSprs[i]->updateBGImage(m_tab == 4 ? "GJ_button_03.png" : "GJ_button_05.png");
            else m_tabSprs[i]->updateBGImage(m_tab == i ? "GJ_button_01.png" : "GJ_button_04.png");
        }

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        content->addChild(menu);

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
            float totalH = std::max(m_scroll->getContentSize().height, rows.size() * rowH + 38.f);
            content->setContentSize({m_scroll->getContentSize().width, totalH});
            float y = totalH - 16.f;

            auto warn = CCLabelBMFont::create("Add/Remove Stats Locally:", "goldFont.fnt");
            warn->setScale(0.46f);
            warn->setColor({255, 235, 80});
            warn->setPosition({content->getContentSize().width / 2, y});
            content->addChild(warn);
            y -= 28.f;

            auto gsm = GameStatsManager::sharedState();
            for (auto const& r : rows) {
                int curVal = gsm ? gsm->getStat(r.statId.c_str()) : 0;
                auto lbl = CCLabelBMFont::create(fmt::format("{}: {}", r.name, curVal).c_str(), "bigFont.fnt");
                lbl->setScale(0.32f);
                lbl->setColor(r.color);
                lbl->setAnchorPoint({0.f, 0.5f});
                lbl->setPosition({10.f, y});
                content->addChild(lbl);

                int amounts[] = {-1000, 1000, 10000, 100000};
                const char* btnNames[] = {"-1K", "+1K", "+10K", "+100K"};
                for (int b = 0; b < 4; b++) {
                    auto bSpr = ButtonSprite::create(btnNames[b], 34, true, "bigFont.fnt", b == 0 ? "GJ_button_06.png" : "GJ_button_03.png", 18.f, 0.30f);
                    auto btn = CCMenuItemSpriteExtra::create(bSpr, this, menu_selector(M7MenuPopup::onCurrencyClick));
                    btn->setID(r.statId);
                    btn->setTag(amounts[b]);
                    btn->setPosition({222.f + b * 42.f, y});
                    menu->addChild(btn);
                }
                y -= rowH;
            }
            m_scroll->moveToTop();
            return;
        }

        auto const& opts = getTabOptions(m_tab);
        float rowH = 28.f;
        float extra = (m_tab == 0 || m_tab == 3) ? 34.f : 4.f;
        float totalH = std::max(m_scroll->getContentSize().height, opts.size() * rowH + extra + 10.f);
        content->setContentSize({m_scroll->getContentSize().width, totalH});
        float y = totalH - 18.f;

        if (m_tab == 0) {
            auto spTitle = CCLabelBMFont::create("Speedhack:", "goldFont.fnt");
            spTitle->setScale(0.55f);
            spTitle->setAnchorPoint({0.f, 0.5f});
            spTitle->setPosition({14.f, y});
            content->addChild(spTitle);

            auto spSpr = ButtonSprite::create(fmt::format("{:.2f}x", m7Speed()).c_str(), 60, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.45f);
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

            auto pSpr = ButtonSprite::create(posNames[m7LabelPos() % 4], 75, true, "bigFont.fnt", "GJ_button_05.png", 22.f, 0.42f);
            auto pBtn = CCMenuItemSpriteExtra::create(pSpr, this, menu_selector(M7MenuPopup::onCyclePos));
            pBtn->setPosition({content->getContentSize().width - 52.f, y});
            menu->addChild(pBtn);
            y -= 32.f;
        }

        for (auto const& opt : opts) {
            auto lbl = CCLabelBMFont::create(opt.label.c_str(), "bigFont.fnt");
            lbl->setScale(0.36f);
            lbl->setAnchorPoint({0.f, 0.5f});
            lbl->setPosition({14.f, y});
            content->addChild(lbl);

            auto tog = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(M7MenuPopup::onToggleOption), 0.62f);
            tog->setID(opt.id);
            tog->toggle(m7Get(opt.id, opt.defVal));
            tog->setPosition({content->getContentSize().width - 26.f, y});
            menu->addChild(tog);
            y -= rowH;}
m_scroll->moveToTop();
}
bool init() {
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
auto yellowSpr = ButtonSprite::create("Orbs, Diamonds, Moons, more...", 310, true, "goldFont.fnt", "GJ_button_03.png", 22.f, 0.45f);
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
rebuildList();
return true;
}
void onTab(CCObject* s) { m_tab = s->getTag(); rebuildList(); }
void onCurrencyClick(CCObject* s) {
auto b = static_cast<CCMenuItemSpriteExtra*>(s);
m7AddCurrency(b->getID(), b->getTag());
rebuildList();
}
void onToggleOption(CCObject* s) {
auto t = static_cast<CCMenuItemToggler*>(s);
m7Set(t->getID(), !t->isToggled());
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
void toggleM7() {
if (auto existing = CCScene::get()->getChildByID("m7-popup"_spr)) {
existing->removeFromParentAndCleanup(true);
} else {
auto pop = M7MenuPopup::create();
if (pop) { pop->setID("m7-popup"_spr); pop->show(); }
}
}
class $modify(M7MenuLayer, MenuLayer) {
bool init() {
if (!MenuLayer::init()) return false;
auto spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium);
spr->setCascadeOpacityEnabled(true);
spr->setOpacity(170);
auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7MenuLayer::onBtn));
btn->setID("m7-btn"_spr);
if (auto menu = this->getChildByID("bottom-menu")) { menu->addChild(btn); menu->updateLayout(); }
return true;
}
void onBtn(CCObject*) { toggleM7(); }
};
class $modify(M7PauseLayer, PauseLayer) {
void customSetup() {
PauseLayer::customSetup();
auto spr = CircleButtonSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Small);
spr->setCascadeOpacityEnabled(true);
spr->setOpacity(170);
auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7PauseLayer::onBtn));
btn->setID("m7-pause-btn"_spr);
if (auto menu = this->getChildByID("left-button-menu")) { menu->addChild(btn); menu->updateLayout(); }
}
void onBtn(CCObject*) { toggleM7(); }
};
class $modify(M7GameManager, GameManager) {
bool isIconUnlocked(int id, IconType type) { return m7Get("crt_icon_hack") ? true : GameManager::isIconUnlocked(id, type); }
bool isColorUnlocked(int id, UnlockType type) { return m7Get("crt_icon_hack") ? true : GameManager::isColorUnlocked(id, type); }
};
class $modify(M7PlayLayer, PlayLayer) {
struct Fields { CCDrawNode* hb = nullptr; CCLabelBMFont* hud = nullptr; bool dead = false; float best = 0.f; };
void box(CCDrawNode* dn, CCRect const& r, ccColor4F col, bool fill) {
CCPoint p[4] = {{r.getMinX(), r.getMinY()}, {r.getMaxX(), r.getMinY()}, {r.getMaxX(), r.getMaxY()}, {r.getMinX(), r.getMaxY()}};
dn->drawPolygon(p, 4, fill ? ccc4f(col.r, col.g, col.b, 0.22f) : ccc4f(0, 0, 0, 0), 0.85f, col);
}
bool init(GJGameLevel* l, bool rep, bool noObj) {
if (!PlayLayer::init(l, rep, noObj)) return false;
g_rt = M7Runtime{};
CCDirector::sharedDirector()->getScheduler()->setTimeScale(m7Speed());
if (m7Get("gp_auto_prac") && !m_isPracticeMode) this->togglePracticeMode(true);
auto dn = CCDrawNode::create();
if (m_objectLayer) m_objectLayer->addChild(dn, 999);
m_fields->hb = dn;
auto h = CCLabelBMFont::create("", "bigFont.fnt");
h->setScale(0.32f); h->setOpacity(210);
this->addChild(h, 1000);
m_fields->hud = h;
return true;
}
void resetLevel() { PlayLayer::resetLevel(); m_fields->dead = false; g_rt.noclipDeaths = 0; g_rt.clicks = 0; g_rt.trail.clear(); }
void destroyPlayer(PlayerObject* p, GameObject* obj) {
if (obj != m_anticheatSpike && (m7Get("gp_noclip") || m7Get("gp_nospike"))) { g_rt.noclipDeaths++; return; }
m_fields->dead = true;
PlayLayer::destroyPlayer(p, obj);
}
void levelComplete() {
if (m7Get("gp_safemode", true) && m7HasCheats()) {
this->resetLevel();
Notification::create("Safe Mode blocked completion!", NotificationIcon::Warning)->show();
return;
}
PlayLayer::levelComplete();
}
void startMusic() {
if (m7Get("gp_practice_music") && m_isPracticeMode) {
m_isPracticeMode = false; PlayLayer::startMusic(); m_isPracticeMode = true; return;
}
PlayLayer::startMusic();
}
void shakeCamera(float d, float s, float i) { if (!m7Get("vis_noshake")) PlayLayer::shakeCamera(d, s, i); }
void updateProgressbar() {
PlayLayer::updateProgressbar();
if (m_progressBar) m_progressBar->setVisible(!m7Get("vis_hideui"));
if (m_percentageLabel) m_percentageLabel->setVisible(!m7Get("vis_hidepct"));
}
void postUpdate(float dt) {
PlayLayer::postUpdate(dt);
if (m7Get("gp_instantcomplete") && !m_levelEndAnimationStarted) this->playEndAnimationToPos({0.f, 0.f});
g_rt.timeElapsed += dt; g_rt.frames++; g_rt.fpsTimer += dt;
if (g_rt.fpsTimer >= 0.5f) { g_rt.fps = g_rt.frames / g_rt.fpsTimer; g_rt.frames = 0; g_rt.fpsTimer = 0.f; }
float pct = this->getCurrentPercent();
if (pct > m_fields->best) m_fields->best = pct;
if (auto dn = m_fields->hb) {
dn->clear();
bool showHB = m7Get("vis_hitbox") || (m7Get("vis_hitbox_death") && m_fields->dead);
bool showTr = m7Get("vis_hitbox_trail");
bool fill = m7Get("vis_hitbox_fill");
if (m_player1 && (showHB || showTr)) {
CCRect pr = m_player1->getObjectRect();
if (showTr) {
g_rt.trail.push_back(pr);
if (g_rt.trail.size() > 140) g_rt.trail.erase(g_rt.trail.begin());
for (auto const& r : g_rt.trail) box(dn, r, ccc4f(0.f, 1.f, 0.85f, 0.55f), false);
}
if (showHB && m7Get("vis_hitbox_player", true)) box(dn, pr, ccc4f(1.f, 0.15f, 0.15f, 1.f), fill);
}
if (showHB && m_objects) {
float px = m_player1 ? m_player1->getPositionX() : 0.f;
for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
if (!obj || std::abs(obj->getPositionX() - px) > 320.f) continue;
auto t = obj->m_objectType;
if ((t == GameObjectType::Hazard || t == GameObjectType::AnimatedHazard) && m7Get("vis_hitbox_hazards", true))
box(dn, obj->getObjectRect(), ccc4f(1.f, 0.1f, 0.1f, 0.95f), fill);
else if ((t == GameObjectType::Solid || t == GameObjectType::Slope) && m7Get("vis_hitbox_solids", true))
box(dn, obj->getObjectRect(), ccc4f(0.15f, 0.55f, 1.f, 0.95f), fill);
else if (m7Get("vis_hitbox_portals", true))
box(dn, obj->getObjectRect(), ccc4f(0.15f, 1.f, 0.35f, 0.9f), fill);
}
}
}
if (auto hud = m_fields->hud) {
std::vectorstd::string L;
if (m7Get("lbl_watermark", true)) L.push_back("M7 Mod v1.0.0");
if (m7Get("lbl_fps")) L.push_back(fmt::format("FPS: {:.0f}", g_rt.fps));
if (m7Get("lbl_cps")) L.push_back(fmt::format("Clicks: {}", g_rt.clicks));
if (m7Get("lbl_noclip_acc")) L.push_back(fmt::format("Accuracy: {:.2f}%", std::max(0.f, 100.f - g_rt.noclipDeaths * 0.25f)));
if (m7Get("lbl_noclip_deaths")) L.push_back(fmt::format("Deaths: {}", g_rt.noclipDeaths));
if (m7Get("lbl_attempts")) L.push_back(fmt::format("Attempt: {}", m_attempts));
if (m7Get("lbl_progress")) L.push_back(fmt::format("Progress: {:.2f}%", pct));
if (m7Get("lbl_time")) L.push_back(fmt::format("Time: {:.1f}s", g_rt.timeElapsed));
if (m7Get("lbl_speed")) L.push_back(fmt::format("Speed: {:.2f}x", m7Speed()));
if (m7Get("lbl_pos_x") && m_player1) L.push_back(fmt::format("X: {:.1f}", m_player1->getPositionX()));
if (m7Get("lbl_pos_y") && m_player1) L.push_back(fmt::format("Y: {:.1f}", m_player1->getPositionY()));
if (m7Get("lbl_level_name") && m_level) L.push_back(fmt::format("Level: {}", m_level->m_levelName));
if (m7Get("lbl_level_id") && m_level) L.push_back(fmt::format("ID: {}", m_level->m_levelID.value()));
if (m7Get("lbl_session_best")) L.push_back(fmt::format("Best Session: {:.1f}%", m_fields->best));
if (m7Get("lbl_safemode")) L.push_back(m7Get("gp_safemode", true) ? "Safe Mode: ON" : "Safe Mode: OFF");
if (m7Get("lbl_cheats")) L.push_back(m7HasCheats() ? "Cheats: ON" : "Cheats: OFF");
if (m7Get("lbl_ping")) L.push_back(fmt::format("Frame: {:.2f}ms", dt * 1000.f));
std::string txt;
for (size_t i = 0; i < L.size(); i++) txt += L[i] + (i + 1 < L.size() ? "\n" : "");
hud->setString(txt.c_str());
auto win = CCDirector::sharedDirector()->getWinSize();
int pos = m7LabelPos();
if (pos == 0) { hud->setAnchorPoint({0.f, 1.f}); hud->setPosition({8.f, win.height - 8.f}); }
else if (pos == 1) { hud->setAnchorPoint({1.f, 1.f}); hud->setPosition({win.width - 8.f, win.height - 8.f}); }
else if (pos == 2) { hud->setAnchorPoint({0.f, 0.f}); hud->setPosition({8.f, 8.f}); }
else { hud->setAnchorPoint({1.f, 0.f}); hud->setPosition({win.width - 8.f, 8.f}); }
}
}
void onQuit() { CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f); PlayLayer::onQuit(); }
};
class $modify(M7PlayerObject, PlayerObject) {
bool pushButton(PlayerButton b) { if (b == PlayerButton::Jump) g_rt.clicks++; return PlayerObject::pushButton(b); }
void update(float dt) {
PlayerObject::update(dt);
if (m7Get("gp_jumphack")) m_isOnGround = true;
if (m7Get("gp_mini")) this->togglePlayerScale(true, false);
if (m7Get("gp_giant")) this->togglePlayerScale(false, false);
if (m7Get("gp_antigrav")) this->flipGravity(true, true);
if (m7Get("vis_notrail") && m_regularTrail) m_regularTrail->setVisible(false);
if (m7Get("vis_alwaystrail") && m_regularTrail) m_regularTrail->setVisible(true);
if (m7Get("vis_hideplayer")) this->setVisible(false);
}
};
class $modify(M7LevelInfoLayer, LevelInfoLayer) {
bool init(GJGameLevel* l, bool c) { if (m7Get("crt_copyhack") && l) l->m_password = 1; return LevelInfoLayer::init(l, c); }
};
class $modify(M7EditLevelLayer, EditLevelLayer) {
bool init(GJGameLevel* l) { if (m7Get("crt_verifyhack") && l) l->m_isVerified = true; return EditLevelLayer::init(l); }
};
