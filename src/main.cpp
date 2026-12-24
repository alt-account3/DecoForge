#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <cctype>
#include <string>
#include <vector>
#include <sstream>

using namespace geode::prelude;

namespace {
    constexpr int kMaxObjects = 350;
    constexpr int kBlock = 1;
    constexpr int kSpike = 8;

    std::string lower(std::string value) {
        std::transform(value.begin(), value.end(), value.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return value;
    }

    struct PlannedObject {
        int id;
        float x;
        float y;
        float rotation = 0.f;
        float scale = 1.f;
    };

    void addBlock(std::vector<PlannedObject>& out, float x, float y) {
        if (out.size() < kMaxObjects) out.push_back({kBlock, x, y});
    }

    void addSpike(std::vector<PlannedObject>& out, float x, float y, float rotation = 0.f) {
        if (out.size() < kMaxObjects) out.push_back({kSpike, x, y, rotation});
    }

    std::vector<PlannedObject> makeLayout(std::string const& prompt) {
        auto p = lower(prompt);
        std::vector<PlannedObject> out;
        float x = 90.f;
        float floorY = 105.f;

        // Every layout gets a continuous solid floor so it is playable.
        for (int i = 0; i < 24; ++i) addBlock(out, x + i * 30.f, floorY);

        if (p.find("wave") != std::string::npos) {
            // Alternating solid ceiling/floor obstacles make a simple wave corridor.
            for (int i = 0; i < 10; ++i) {
                float xx = x + 105.f + i * 54.f;
                if (i % 2 == 0) {
                    addBlock(out, xx, floorY + 105.f);
                    addBlock(out, xx + 30.f, floorY + 105.f);
                } else {
                    addBlock(out, xx, floorY + 225.f);
                    addBlock(out, xx + 30.f, floorY + 225.f);
                }
            }
        } else if (p.find("stair") != std::string::npos) {
            for (int i = 0; i < 12; ++i) {
                for (int j = 0; j <= i / 2; ++j) addBlock(out, x + 90.f + i * 30.f, floorY + 30.f + j * 30.f);
            }
        } else if (p.find("platform") != std::string::npos || p.find("jump") != std::string::npos) {
            for (int i = 0; i < 7; ++i) {
                float xx = x + 105.f + i * 105.f;
                float yy = floorY + 60.f + (i % 2) * 30.f;
                for (int j = 0; j < 3; ++j) addBlock(out, xx + j * 30.f, yy);
            }
        } else {
            // Default cube layout: low-density jump sections.
            for (int i = 0; i < 8; ++i) {
                float xx = x + 105.f + i * 75.f;
                addSpike(out, xx, floorY + 30.f);
                if (i % 2 == 1) addBlock(out, xx + 30.f, floorY + 60.f);
            }
        }

        if (p.find("hard") != std::string::npos || p.find("demon") != std::string::npos) {
            for (int i = 0; i < 6; ++i) addSpike(out, x + 180.f + i * 90.f, floorY + 30.f);
        }
        if (p.find("easy") != std::string::npos) {
            // Leave wider gaps for a gentler first draft.
            out.erase(std::remove_if(out.begin(), out.end(),
                [](PlannedObject const& o) { return o.id == kSpike && static_cast<int>(o.x) % 2 == 0; }), out.end());
        }
        return out;
    }
}

class GDAIOfflinePopup : public geode::Popup {
protected:
    EditorUI* m_editor = nullptr;
    TextInput* m_prompt = nullptr;
    CCLabelBMFont* m_reply = nullptr;
    CCLabelBMFont* m_status = nullptr;
    std::vector<PlannedObject> m_plan;

    bool init(EditorUI* editor) {
        m_editor = editor;
        if (!geode::Popup::init(360.f, 270.f)) return false;
        setTitle("GD AI Assistant - Offline");

        auto hint = CCLabelBMFont::create("BUILD: wave / platform / stairs / cube", "goldFont.fnt");
        hint->setScale(.36f);
        hint->setPosition({180.f, 222.f});
        addChild(hint);

        m_prompt = TextInput::create(322.f, "Build an easy wave layout");
        m_prompt->setPosition({180.f, 188.f});
        addChild(m_prompt);

        m_reply = CCLabelBMFont::create("No internet or API key needed.", "bigFont.fnt");
        m_reply->setScale(.34f);
        m_reply->setPosition({180.f, 145.f});
        addChild(m_reply);

        m_status = CCLabelBMFont::create("Describe a layout, then tap BUILD.", "bigFont.fnt");
        m_status->setScale(.32f);
        m_status->setPosition({180.f, 112.f});
        addChild(m_status);

        auto menu = CCMenu::create();
        menu->setPosition({0, 0});
        addChild(menu);

        auto build = CCMenuItemLabel::create(
            CCLabelBMFont::create("BUILD / EDIT", "goldFont.fnt"),
            this, menu_selector(GDAIOfflinePopup::onBuild));
        build->setPosition({82.f, 55.f});
        menu->addChild(build);

        auto apply = CCMenuItemLabel::create(
            CCLabelBMFont::create("APPLY", "goldFont.fnt"),
            this, menu_selector(GDAIOfflinePopup::onApply));
        apply->setPosition({180.f, 55.f});
        menu->addChild(apply);

        auto play = CCMenuItemLabel::create(
            CCLabelBMFont::create("PLAYTEST", "goldFont.fnt"),
            this, menu_selector(GDAIOfflinePopup::onPlaytest));
        play->setPosition({278.f, 55.f});
        menu->addChild(play);

        auto note = CCLabelBMFont::create("Offline command-based assistant | max 350 objects", "bigFont.fnt");
        note->setScale(.25f);
        note->setPosition({180.f, 25.f});
        addChild(note);
        return true;
    }

    void onBuild(CCObject*) {
        auto prompt = m_prompt ? lower(m_prompt->getString()) : "";
        if (prompt.empty()) {
            m_status->setString("Type a layout request first.");
            return;
        }

        // Refinement commands modify the current draft without requiring a model.
        if (!m_plan.empty() && (prompt.find("harder") != std::string::npos ||
                               prompt.find("add spikes") != std::string::npos)) {
            for (int i = 0; i < 5 && m_plan.size() < kMaxObjects; ++i)
                addSpike(m_plan, 300.f + i * 90.f, 135.f);
            m_reply->setString("Added obstacles to the current draft.");
        } else if (!m_plan.empty() && (prompt.find("easier") != std::string::npos ||
                                      prompt.find("remove spikes") != std::string::npos)) {
            m_plan.erase(std::remove_if(m_plan.begin(), m_plan.end(),
                [](PlannedObject const& o) { return o.id == kSpike; }), m_plan.end());
            m_reply->setString("Removed spike obstacles from the current draft.");
        } else if (!m_plan.empty() && prompt.find("longer") != std::string::npos) {
            for (int i = 0; i < 8 && m_plan.size() < kMaxObjects; ++i)
                addBlock(m_plan, 810.f + i * 30.f, 105.f);
            m_reply->setString("Extended the current draft.");
        } else {
            m_plan = makeLayout(prompt);
            m_reply->setString("Created a local layout draft. No AI server was contacted.");
        }
        m_status->setString(fmt::format("{} objects in draft. Tap APPLY, then PLAYTEST.", m_plan.size()).c_str());
    }

    void onApply(CCObject*) {
        if (!m_editor || m_plan.empty()) {
            FLAlertLayer::create("GD AI Assistant", "Build a layout first.", "OK")->show();
            return;
        }
        std::ostringstream data;
        for (auto const& obj : m_plan) {
            data << "1," << obj.id
                 << ",2," << obj.x
                 << ",3," << obj.y
                 << ",6," << obj.rotation
                 << ",32," << obj.scale << ";";
        }
        auto created = m_editor->pasteObjects(data.str(), false, false);
        auto count = created ? created->count() : 0;
        m_status->setString(fmt::format("Applied {} objects. Use Undo if needed.", count).c_str());
        m_plan.clear();
    }

    void onPlaytest(CCObject*) {
        if (m_editor) m_editor->onPlaytest(nullptr);
    }

public:
    static GDAIOfflinePopup* create(EditorUI* editor) {
        auto popup = new GDAIOfflinePopup();
        if (popup->init(editor)) { popup->autorelease(); return popup; }
        delete popup;
        return nullptr;
    }
};

class $modify(GDAIAssistantEditorUI, EditorUI) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorUI::init(layer)) return false;
        auto size = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({size.width - 58.f, size.height - 112.f});
        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("AI", "goldFont.fnt", "GJ_button_01.png", .7f),
            this, menu_selector(GDAIAssistantEditorUI::onOpenAssistant));
        button->setID("gd-ai-assistant-open"_spr);
        menu->addChild(button);
        addChild(menu, 10000);
        return true;
    }

    void onOpenAssistant(CCObject*) {
        if (auto popup = GDAIOfflinePopup::create(this)) popup->show();
    }
};
