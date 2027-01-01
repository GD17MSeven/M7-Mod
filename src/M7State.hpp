#include "M7State.hpp"
#include "M7Menu.hpp"
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <ctime>

$execute {
    new EventListener<EventFilter<KeyboardInputEvent>>(+[](KeyboardInputEvent* ev) {
        if (ev->action == KeyboardInputEvent::Action::Press &&
            (ev->key == KEY_Tab || ev->key == KEY_Insert)) {
            if (auto existing = CCScene::get()->getChildByID("m7-popup"_spr)) {
                existing->removeFromParent();
            } else {
                auto pop = M7MenuPopup::create();
                pop->setID("m7-popup"_spr);
                pop->show();
            }
            return ListenerResult::Stop;
        }
        return ListenerResult::Propagate;
    });
}
class $modify(M7MenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Medium
        );
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7MenuLayer::onOpenM7));
        btn->setID("m7-menu-btn"_spr);
        if (auto menu = this->getChildByID("bottom-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }
    void onOpenM7(CCObject*) {
        auto pop = M7MenuPopup::create();
        pop->setID("m7-popup"_spr);
        pop->show();
    }
};

class $modify(M7PauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto spr = CircleButtonSprite::createWithSpriteFrameName(
            "GJ_optionsBtn_001.png", 1.f, CircleBaseColor::DarkPurple, CircleBaseSize::Small
        );
        auto btn = CCMenuItemSpriteExtra::create(spr, this, menu_selector(M7PauseLayer::onOpenM7));
        btn->setID("m7-pause-btn"_spr);
        if (auto menu = this->getChildByID("left-button-menu")) {
            menu->addChild(btn);
            menu->updateLayout();
        }
    }
    void onOpenM7(CCObject*) {
        auto pop = M7MenuPopup::create();
        pop->setID("m7-popup"_spr);
        pop->show();
    }
};

class $modify(M7GameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (m7Get("crt_icon_hack")) return true;
        return GameManager::isIconUnlocked(id, type);
    }
    bool isColorUnlocked(int id, UnlockType type) {
        if (m7Get("crt_icon_hack")) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(M7PlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* hitboxDraw = nullptr;
        CCLabelBMFont* hudLabel = nullptr;
        bool isDead = false;
        float bestSession = 0.f;
    };

    void drawRectBox(CCDrawNode* dn, CCRect const& r, ccColor4F border, bool fill) {
        CCPoint pts[4] = {
            {r.getMinX(), r.getMinY()},
            {r.getMaxX(), r.getMinY()},
            {r.getMaxX(), r.getMaxY()},
            {r.getMinX(), r.getMaxY()}
        };
        ccColor4F fillCol = fill ? ccc4f(border.r, border.g, border.b, 0.22f) : ccc4f(0, 0, 0, 0);
        dn->drawPolygon(pts, 4, fillCol, 0.85f, border);
    }

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) return false;

        g_rt = M7Runtime{};
        CCDirector::sharedDirector()->getScheduler()->setTimeScale(m7Speed());

        if (m7Get("gp_auto_prac") && !m_isPracticeMode) {
            this->togglePracticeMode(true);
        }

        auto dn = CCDrawNode::create();
        dn->setID("m7-hitbox-node"_spr);
        if (m_objectLayer) m_objectLayer->addChild(dn, 999);
        m_fields->hitboxDraw = dn;

        auto hud = CCLabelBMFont::create("", "bigFont.fnt");
        hud->setScale(0.32f);
        hud->setOpacity(210);
        hud->setID("m7-hud-label"_spr);
        this->addChild(hud, 1000);
        m_fields->hudLabel = hud;

        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->isDead = false;
        g_rt.noclipDeaths = 0;
        g_rt.clicks = 0;
        g_rt.trail.clear();
    }

    void destroyPlayer(PlayerObject* player, GameObject* obj) {
        if (obj == m_anticheatSpike) {
            PlayLayer::destroyPlayer(player, obj);
            return;
        }
        if (m7Get("gp_noclip") || m7Get("gp_nospike")) {
            g_rt.noclipDeaths++;
            if (m7Get("gp_noclip_death") && m_fields->hitboxDraw) {
                m_fields->hitboxDraw->drawDot(player->getPosition(), 14.f, ccc4f(1.f, 0.f, 0.f, 0.45f));
            }
            return;
        }
        m_fields->isDead = true;
        PlayLayer::destroyPlayer(player, obj);
    }

    void levelComplete() {
        if (m7Get("gp_safemode", true) && m7HasCheats()) {
            this->resetLevel();
            Notification::create("Auto Safe Mode prevented completion!", NotificationIcon::Warning)->show();
            return;
        }
        PlayLayer::levelComplete();
    }

    void startMusic() {
        if (m7Get("gp_practice_music") && m_isPracticeMode) {
            bool prev = m_isPracticeMode;
            m_isPracticeMode = false;
            PlayLayer::startMusic();
            m_isPracticeMode = prev;
            return;
        }
        PlayLayer::startMusic();
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (m7Get("vis_noshake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (m_progressBar) m_progressBar->setVisible(!m7Get("vis_hideui"));
        if (m_percentageLabel) m_percentageLabel->setVisible(!m7Get("vis_hidepct"));
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (m7Get("gp_instantcomplete") && !m_levelEndAnimationStarted) {
            this->playEndAnimationToPos({0.f, 0.f});
        }

        g_rt.timeElapsed += dt;
        g_rt.frames++;
        g_rt.fpsTimer += dt;
        if (g_rt.fpsTimer >= 0.5f) {
            g_rt.fps = g_rt.frames / g_rt.fpsTimer;
            g_rt.frames = 0;
            g_rt.fpsTimer = 0.f;
        }

        float pct = this->getCurrentPercent();
        if (pct > m_fields->bestSession) m_fields->bestSession = pct;

        // HITBOXES + HITBOX TRAIL
        if (auto dn = m_fields->hitboxDraw) {
            dn->clear();
            bool showHB = m7Get("vis_hitbox") || (m7Get("vis_hitbox_death") && m_fields->isDead);
            bool showTrail = m7Get("vis_hitbox_trail");
            bool fill = m7Get("vis_hitbox_fill");

            if (m_player1 && (showHB || showTrail)) {
                CCRect pRect = m_player1->getObjectRect();
                if (showTrail) {
                    g_rt.trail.push_back({pRect, m7Get("gp_noclip")});
                    if (g_rt.trail.size() > 140) g_rt.trail.erase(g_rt.trail.begin());
                    for (auto const& pt : g_rt.trail) {
                        drawRectBox(dn, pt.rect, ccc4f(0.f, 1.f, 0.85f, 0.55f), false);
                    }
                }
                if (showHB && m7Get("vis_hitbox_player", true)) {
                    drawRectBox(dn, pRect, ccc4f(1.f, 0.15f, 0.15f, 1.f), fill);
                    CCRect core = {pRect.getMidX() - 3.f, pRect.getMidY() - 3.f, 6.f, 6.f};
                    drawRectBox(dn, core, ccc4f(0.2f, 0.5f, 1.f, 1.f), true);
                }
            }

            if (showHB && m_objects) {
                CCPoint pPos = m_player1 ? m_player1->getPosition() : CCPoint{0, 0};
                for (auto* obj : CCArrayExt<GameObject*>(m_objects)) {
                    if (!obj || std::abs(obj->getPositionX() - pPos.x) > 320.f) continue;
                    auto type = obj->m_objectType;
                    if (type == GameObjectType::Hazard || type == GameObjectType::AnimatedHazard) {
                        if (m7Get("vis_hitbox_hazards", true))
                            drawRectBox(dn, obj->getObjectRect(), ccc4f(1.f, 0.1f, 0.1f, 0.95f), fill);
                    } else if (type == GameObjectType::Solid || type == GameObjectType::Slope) {
                        if (m7Get("vis_hitbox_solids", true))
                            drawRectBox(dn, obj->getObjectRect(), ccc4f(0.15f, 0.55f, 1.f, 0.95f), fill);
                    } else if (m7Get("vis_hitbox_portals", true)) {
                        drawRectBox(dn, obj->getObjectRect(), ccc4f(0.15f, 1.f, 0.35f, 0.9f), fill);
                    }
                }
            }
        }

        // LABELS NA TELA
        if (auto hud = m_fields->hudLabel) {
            std::vector<std::string> lines;
            if (m7Get("lbl_watermark", true)) lines.push_back("M7 Mod v1.0.0");
            if (m7Get("lbl_fps")) lines.push_back(fmt::format("FPS: {:.0f}", g_rt.fps));
            if (m7Get("lbl_cps")) lines.push_back(fmt::format("Clicks: {}", g_rt.clicks));
            if (m7Get("lbl_noclip_acc")) {
                float acc = g_rt.frames > 0 ? std::max(0.f, 100.f - (g_rt.noclipDeaths * 0.25f)) : 100.f;
                lines.push_back(fmt::format("Accuracy: {:.2f}%", acc));
            }
            if (m7Get("lbl_noclip_deaths")) lines.push_back(fmt::format("Noclip Deaths: {}", g_rt.noclipDeaths));
            if (m7Get("lbl_attempts")) lines.push_back(fmt::format("Attempt: {}", m_attempts));
            if (m7Get("lbl_total_att") && m_level) lines.push_back(fmt::format("Total Att: {}", m_level->m_attempts.value()));
            if (m7Get("lbl_progress")) lines.push_back(fmt::format("Progress: {:.2f}%", pct));
            if (m7Get("lbl_time")) lines.push_back(fmt::format("Time: {:.1f}s", g_rt.timeElapsed));
            if (m7Get("lbl_clock")) {
std::time_t t = std::time(nullptr);
char buf[32];
std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&t));
lines.push_back(fmt::format("Clock: {}", buf));
}
if (m7Get("lbl_speed")) lines.push_back(fmt::format("Speed: {:.2f}x", m7Speed()));
if (m7Get("lbl_pos_x") && m_player1) lines.push_back(fmt::format("X: {:.1f}", m_player1->getPositionX()));
if (m7Get("lbl_pos_y") && m_player1) lines.push_back(fmt::format("Y: {:.1f}", m_player1->getPositionY()));
if (m7Get("lbl_vel_y") && m_player1) lines.push_back(fmt::format("Y-Vel: {:.2f}", m_player1->m_yVelocity));
if (m7Get("lbl_rot") && m_player1) lines.push_back(fmt::format("Rot: {:.0f}", m_player1->getRotation()));
if (m7Get("lbl_gamemode") && m_player1) {
const char* gm = m_player1->m_isShip ? "Ship" : m_player1->m_isBall ? "Ball" :
m_player1->m_isBird ? "UFO" : m_player1->m_isDart ? "Wave" :
m_player1->m_isRobot ? "Robot" : m_player1->m_isSpider ? "Spider" :
m_player1->m_isSwing ? "Swing" : "Cube";
lines.push_back(fmt::format("Mode: {}", gm));
}
if (m7Get("lbl_gravity") && m_player1) lines.push_back(m_player1->m_isUpsideDown ? "Gravity: Inverted" : "Gravity: Normal");
if (m7Get("lbl_size") && m_player1) lines.push_back(m_player1->m_vehicleSize < 0.8f ? "Size: Mini" : "Size: Normal");
if (m7Get("lbl_dual")) lines.push_back(m_isDualMode ? "Dual: ON" : "Dual: OFF");
if (m7Get("lbl_level_name") && m_level) lines.push_back(fmt::format("Level: {}", m_level->m_levelName));
if (m7Get("lbl_level_id") && m_level) lines.push_back(fmt::format("ID: {}", m_level->m_levelID.value()));
if (m7Get("lbl_level_author") && m_level) lines.push_back(fmt::format("By: {}", m_level->m_creatorName));
if (m7Get("lbl_level_stars") && m_level) lines.push_back(fmt::format("Stars: {}", m_level->m_stars.value()));
if (m7Get("lbl_objects") && m_objects) lines.push_back(fmt::format("Objects: {}", m_objects->count()));
if (m7Get("lbl_best_run") && m_level) lines.push_back(fmt::format("Best: {}%", m_level->m_normalPercent.value()));
if (m7Get("lbl_session_best")) lines.push_back(fmt::format("Session Best: {:.1f}%", m_fields->bestSession));
if (m7Get("lbl_practice")) lines.push_back(m_isPracticeMode ? "Practice Mode" : "Normal Mode");
if (m7Get("lbl_safemode")) lines.push_back(m7Get("gp_safemode", true) ? "Safe Mode: ON" : "Safe Mode: OFF");
if (m7Get("lbl_cheats")) lines.push_back(m7HasCheats() ? "Cheats: ACTIVE" : "Cheats: Clean");
if (m7Get("lbl_ping")) lines.push_back(fmt::format("Frame: {:.2f}ms", dt * 1000.f));
std::string joined;
for (size_t i = 0; i < lines.size(); i++) {
joined += lines[i] + (i + 1 < lines.size() ? "\n" : "");
}
hud->setString(joined.c_str());
auto win = CCDirector::sharedDirector()->getWinSize();
int pos = m7LabelPos();
if (pos == 0) { hud->setAnchorPoint({0.f, 1.f}); hud->setPosition({8.f, win.height - 8.f}); }
else if (pos == 1) { hud->setAnchorPoint({1.f, 1.f}); hud->setPosition({win.width - 8.f, win.height - 8.f}); }
else if (pos == 2) { hud->setAnchorPoint({0.f, 0.f}); hud->setPosition({8.f, 8.f}); }
else { hud->setAnchorPoint({1.f, 0.f}); hud->setPosition({win.width - 8.f, 8.f}); }
}
}
void onQuit() {
CCDirector::sharedDirector()->getScheduler()->setTimeScale(1.0f);
PlayLayer::onQuit();
}
};
class $modify(M7PlayerObject, PlayerObject) {
bool pushButton(PlayerButton btn) {
if (btn == PlayerButton::Jump) g_rt.clicks++;
return PlayerObject::pushButton(btn);
}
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
bool init(GJGameLevel* level, bool challenge) {
if (m7Get("crt_copyhack") && level) level->m_password = 1;
return LevelInfoLayer::init(level, challenge);
}
};
class $modify(M7EditLevelLayer, EditLevelLayer) {
bool init(GJGameLevel* level) {
if (m7Get("crt_verifyhack") && level) level->m_isVerified = true;
return EditLevelLayer::init(level);
}
};
