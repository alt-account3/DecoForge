#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/utils/web.hpp>
#include <Geode/utils/async.hpp>

#include <algorithm>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int kMaxObjects = 350;

    std::string jsonEscape(std::string const& value) {
        std::string out;
        for (unsigned char c : value) {
            switch (c) {
                case '"': out += "\\\""; break;
                case '\\': out += "\\\\"; break;
                case '\n': out += "\\n"; break;
                case '\r': out += "\\r"; break;
                case '\t': out += "\\t"; break;
                default: if (c >= 0x20) out += static_cast<char>(c);
            }
        }
        return out;
    }

    struct PlannedObject {
        int id = 1;
        float x = 0, y = 0, scale = 1, rotation = 0;
    };

    std::vector<std::string> split(std::string const& line, char delim) {
        std::vector<std::string> parts;
        std::stringstream ss(line);
        std::string part;
        while (std::getline(ss, part, delim)) parts.push_back(part);
        return parts;
    }
}

class GDAIChatPopup : public geode::Popup {
protected:
    EditorUI* m_editor = nullptr;
    TextInput* m_endpoint = nullptr;
    TextInput* m_prompt = nullptr;
    CCLabelBMFont* m_reply = nullptr;
    CCLabelBMFont* m_status = nullptr;
    std::vector<PlannedObject> m_plan;
    geode::async::TaskHolder<web::WebResponse> m_request;

    bool init(EditorUI* editor) {
        m_editor = editor;
        if (!geode::Popup::init(360.f, 270.f)) return false;
        setTitle("GD AI Assistant");

        auto endpointLabel = CCLabelBMFont::create("AI SERVER URL", "goldFont.fnt");
        endpointLabel->setScale(.38f);
        endpointLabel->setAnchorPoint({0.f,.5f});
        endpointLabel->setPosition({18.f,225.f});
        addChild(endpointLabel);

        m_endpoint = TextInput::create(322.f, "https://your-ai-server.example/chat");
        m_endpoint->setString(Mod::get()->getSavedValue<std::string>("endpoint", ""));
        m_endpoint->setPosition({180.f,202.f});
        addChild(m_endpoint);

        auto promptLabel = CCLabelBMFont::create("WHAT SHOULD I BUILD?", "goldFont.fnt");
        promptLabel->setScale(.38f);
        promptLabel->setAnchorPoint({0.f,.5f});
        promptLabel->setPosition({18.f,169.f});
        addChild(promptLabel);

        m_prompt = TextInput::create(322.f, "Make a 10-second easy demon wave layout...");
        m_prompt->setPosition({180.f,145.f});
        addChild(m_prompt);

        m_reply = CCLabelBMFont::create("Describe a layout and press SEND.", "bigFont.fnt");
        m_reply->setScale(.34f);
        m_reply->setAnchorPoint({.5f,.5f});
        m_reply->setPosition({180.f,105.f});
        m_reply->setDimensions({320.f, 42.f});
        addChild(m_reply);

        m_status = CCLabelBMFont::create("Nothing generated yet.", "bigFont.fnt");
        m_status->setScale(.32f);
        m_status->setPosition({180.f,72.f});
        addChild(m_status);

        auto menu = CCMenu::create();
        menu->setPosition({0,0});
        addChild(menu);

        auto send = CCMenuItemLabel::create(CCLabelBMFont::create("SEND TO AI", "goldFont.fnt"), this, menu_selector(GDAIChatPopup::onSend));
        send->setPosition({75.f,30.f});
        menu->addChild(send);

        auto apply = CCMenuItemLabel::create(CCLabelBMFont::create("APPLY LAYOUT", "goldFont.fnt"), this, menu_selector(GDAIChatPopup::onApply));
        apply->setPosition({255.f,30.f});
        menu->addChild(apply);

        return true;
    }

    void setStatus(std::string const& text) {
        if (m_status) m_status->setString(text.c_str());
    }

    void onSend(CCObject*) {
        auto endpoint = m_endpoint ? m_endpoint->getString() : "";
        auto prompt = m_prompt ? m_prompt->getString() : "";
        if (endpoint.rfind("https://", 0) != 0 || prompt.empty()) {
            FLAlertLayer::create("GD AI Assistant", "Enter an HTTPS server URL and a layout request first.", "OK")->show();
            return;
        }

        Mod::get()->setSavedValue("endpoint", endpoint);
        m_plan.clear();
        setStatus("Asking the AI...");
        m_reply->setString("Waiting for the AI response...");

        std::string body = "{\"prompt\":\"" + jsonEscape(prompt) + "\",\"game\":\"Geometry Dash\",\"format\":\"GD_AI_V1\"}";
        auto request = web::WebRequest()
            .header("Content-Type", "application/json")
            .header("Accept", "text/plain")
            .bodyString(body)
            .timeout(asp::Duration::seconds(45))
            .post(endpoint);

        m_request.spawn(std::move(request), [this](web::WebResponse response) {
            if (!response.ok()) {
                setStatus(fmt::format("Server error: HTTP {}", response.code()));
                m_reply->setString("Check your connection and AI server URL.");
                return;
            }
            auto const& bytes = response.data();
            std::string text(bytes.begin(), bytes.end());
            parsePlan(text);
        });
    }

    void parsePlan(std::string const& response) {
        m_plan.clear();
        std::string reply = "AI generated a layout.";
        std::stringstream stream(response);
        std::string line;
        while (std::getline(stream, line)) {
            if (line.rfind("REPLY|", 0) == 0) {
                reply = line.substr(6);
            } else if (line.rfind("OBJECT|", 0) == 0 && m_plan.size() < kMaxObjects) {
                auto p = split(line, '|');
                if (p.size() != 6) continue;
                try {
                    PlannedObject obj;
                    obj.id = std::clamp(std::stoi(p[1]), 1, 20000);
                    obj.x = std::clamp(std::stof(p[2]), -100000.f, 100000.f);
                    obj.y = std::clamp(std::stof(p[3]), -100000.f, 100000.f);
                    obj.scale = std::clamp(std::stof(p[4]), .1f, 5.f);
                    obj.rotation = std::clamp(std::stof(p[5]), -3600.f, 3600.f);
                    m_plan.push_back(obj);
                } catch (...) {}
            }
        }
        m_reply->setString(reply.c_str());
        setStatus(fmt::format("{} objects ready. Review, then tap APPLY.", m_plan.size()));
    }

    void onApply(CCObject*) {
        if (!m_editor || m_plan.empty()) {
            FLAlertLayer::create("GD AI Assistant", "There is no generated layout to apply yet.", "OK")->show();
            return;
        }
        std::ostringstream objects;
        for (auto const& obj : m_plan) {
            objects << "1," << obj.id
                    << ",2," << obj.x << ",3," << obj.y
                    << ",6," << obj.rotation << ",32," << obj.scale << ";";
        }
        auto created = m_editor->pasteObjects(objects.str(), false, false);
        auto count = created ? created->count() : 0;
        setStatus(fmt::format("Placed {} objects. Use Undo if needed.", count));
        m_plan.clear();
    }

public:
    static GDAIChatPopup* create(EditorUI* editor) {
        auto popup = new GDAIChatPopup();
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
            this, menu_selector(GDAIAssistantEditorUI::onOpenAssistant)
        );
        button->setID("gd-ai-assistant-open"_spr);
        menu->addChild(button);
        addChild(menu, 10000);
        return true;
    }

    void onOpenAssistant(CCObject*) {
        if (auto popup = GDAIChatPopup::create(this)) popup->show();
    }
};
