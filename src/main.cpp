#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/ui/Popup.hpp>

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    constexpr int kPreviewTag = 0xDEC0F012;
    constexpr int kMainChannel = 1;
    constexpr int kSupportChannel = 2;
    // Object 1 is the standard solid block, unlike decoration-only object 3092.
    constexpr int kSquareObjectID = 1;
    constexpr std::size_t kMaxGeneratedPieces = 1800;
    constexpr std::size_t kMaxSelectedObjects = 48;

    enum class DecoStyle { Hell = 0, Modern, Simple, Aquatic, Heaven, Dark, Happy, Pixel };

    struct Palette {
        ccColor4F mainPreview, supportPreview;
        int mainR, mainG, mainB, supportR, supportG, supportB;
    };

    struct DecoPiece { float x, y, scale, rotation; int channel; };

    struct DecoPlan {
        std::vector<DecoPiece> pieces;
        float firstX = 0.f;
        float averageY = 0.f;
        bool hasTargets = false;
    };

    static Palette paletteFor(DecoStyle style) {
        switch (style) {
            case DecoStyle::Hell: return {{1.f,.18f,.10f,.95f},{.28f,.035f,.025f,.95f},255,46,26,92,10,8};
            case DecoStyle::Modern: return {{.10f,.84f,.92f,.95f},{.035f,.18f,.24f,.95f},26,214,235,8,46,61};
            case DecoStyle::Simple: return {{.88f,.92f,1.f,.95f},{.34f,.42f,.52f,.95f},224,235,255,86,108,132};
            case DecoStyle::Aquatic: return {{.12f,.78f,1.f,.95f},{.025f,.28f,.52f,.95f},31,199,255,6,70,132};
            case DecoStyle::Heaven: return {{1.f,.88f,.45f,.95f},{.45f,.75f,1.f,.95f},255,224,115,115,190,255};
            case DecoStyle::Dark: return {{.48f,.30f,.72f,.95f},{.13f,.08f,.20f,.95f},122,76,184,33,20,51};
            case DecoStyle::Happy: return {{1.f,.36f,.64f,.95f},{1.f,.82f,.22f,.95f},255,92,163,255,209,56};
            case DecoStyle::Pixel: return {{.20f,1.f,.58f,.95f},{.18f,.38f,1.f,.95f},51,255,148,46,97,255};
        }
        return {{1.f,1.f,1.f,1.f},{.5f,.5f,.5f,1.f},255,255,255,128,128,128};
    }

    static void addPiece(DecoPlan& plan, float x, float y, float scale, int channel, float rotation = 0.f) {
        if (plan.pieces.size() < kMaxGeneratedPieces) plan.pieces.push_back({x,y,scale,rotation,channel});
    }

    static std::vector<CCPoint> selectedBlockPositions(EditorUI* ui) {
        std::vector<CCPoint> positions;
        if (!ui) return positions;
        auto addObject = [&positions](GameObject* object) {
            if (!object || object->m_isTrigger) return;
            auto p = object->getPosition();
            auto duplicate = std::find_if(positions.begin(), positions.end(), [p](CCPoint old) {
                return std::abs(old.x-p.x)<.1f && std::abs(old.y-p.y)<.1f;
            });
            if (duplicate == positions.end() && positions.size() < kMaxSelectedObjects) positions.push_back(p);
        };
        if (ui->m_selectedObjects) {
            for (unsigned int i=0; i<ui->m_selectedObjects->count(); ++i)
                addObject(static_cast<GameObject*>(ui->m_selectedObjects->objectAtIndex(i)));
        }
        addObject(ui->m_selectedObject);
        return positions;
    }

    static DecoPlan makePlan(EditorUI* ui, DecoStyle style, bool supports) {
        DecoPlan plan;
        auto targets = selectedBlockPositions(ui);
        if (targets.empty()) return plan;
        plan.hasTargets = true;
        plan.firstX = targets.front().x;
        float totalY = 0.f;
        for (auto const& p : targets) { plan.firstX = std::min(plan.firstX,p.x); totalY += p.y; }
        plan.averageY = totalY / static_cast<float>(targets.size());

        for (std::size_t index=0; index<targets.size(); ++index) {
            auto const p = targets[index];
            const float x=p.x, y=p.y;
            if (supports) {
                for (int i=-2;i<=2;++i) addPiece(plan,x+i*6.f,y-20.f,.34f,kSupportChannel);
                for (int side : {-1,1}) {
                    addPiece(plan,x+side*10.f,y-32.f,.38f,kSupportChannel);
                    addPiece(plan,x+side*10.f,y-44.f,.38f,kSupportChannel);
                    addPiece(plan,x+side*13.f,y-51.f,.48f,kSupportChannel);
                }
                addPiece(plan,x,y-49.f,.35f,kSupportChannel);
            }
            switch (style) {
                case DecoStyle::Hell:
                    for (int side : {-1,1}) {
                        addPiece(plan,x+side*18.f,y+17.f,.42f,kMainChannel,side*45.f);
                        addPiece(plan,x+side*25.f,y+25.f,.29f,kMainChannel,side*45.f);
                        addPiece(plan,x+side*18.f,y-10.f,.23f,kSupportChannel,side*18.f);
                    }
                    for (int i=-2;i<=2;++i) addPiece(plan,x+i*7.f,y+24.f,.20f,kMainChannel);
                    addPiece(plan,x,y+33.f,.24f,kSupportChannel,45.f);
                    break;
                case DecoStyle::Modern:
                    for (int i=-2;i<=2;++i) {
                        addPiece(plan,x+i*7.f,y+19.f,.18f,kMainChannel);
                        addPiece(plan,x+i*7.f,y-18.f,.16f,kSupportChannel);
                    }
                    for (int side : {-1,1}) {
                        addPiece(plan,x+side*19.f,y+13.f,.26f,kMainChannel);
                        addPiece(plan,x+side*19.f,y-13.f,.26f,kMainChannel);
                        addPiece(plan,x+side*24.f,y,.18f,kSupportChannel);
                    }
                    addPiece(plan,x,y+25.f,.30f,kSupportChannel);
                    break;
                case DecoStyle::Simple:
                    for (int side : {-1,1}) {
                        addPiece(plan,x+side*13.f,y+13.f,.28f,kMainChannel);
                        addPiece(plan,x+side*13.f,y-13.f,.20f,kSupportChannel);
                    }
                    addPiece(plan,x,y+20.f,.18f,kMainChannel);
                    break;
                case DecoStyle::Aquatic:
                    for (int i=0;i<7;++i) {
                        float dx=(static_cast<float>(i)-3.f)*5.5f;
                        float dy=21.f+std::sin(static_cast<float>(i)*.8f)*3.5f;
                        addPiece(plan,x+dx,y+dy,.21f,kMainChannel);
                    }
                    addPiece(plan,x-23.f,y+20.f,.25f,kSupportChannel);
                    addPiece(plan,x-27.f,y+31.f,.16f,kMainChannel);
                    addPiece(plan,x+23.f,y+24.f,.30f,kSupportChannel);
                    addPiece(plan,x+29.f,y+34.f,.17f,kMainChannel);
                    addPiece(plan,x+25.f,y+10.f,.13f,kMainChannel);
                    break;
                case DecoStyle::Heaven:
                    for (int i=-3;i<=3;++i) {
                        float dx=i*6.f, dy=23.f+(3-std::abs(i))*2.f;
                        addPiece(plan,x+dx,y+dy,.22f,kMainChannel);
                    }
                    for (int side : {-1,1}) {
                        addPiece(plan,x+side*23.f,y+12.f,.20f,kSupportChannel,side*30.f);
                        addPiece(plan,x+side*16.f,y+31.f,.16f,kSupportChannel,side*45.f);
                    }
                    addPiece(plan,x,y+34.f,.14f,kMainChannel);
                    break;
                case DecoStyle::Dark:
                    for (int side : {-1,1}) {
                        for (int i=0;i<4;++i)
                            addPiece(plan,x+side*(19.f+i*4.f),y+(i%2?8.f:17.f),.34f-i*.035f,kMainChannel,side*45.f);
                        addPiece(plan,x+side*22.f,y-13.f,.29f,kSupportChannel,side*25.f);
                    }
                    addPiece(plan,x-5.f,y+25.f,.20f,kSupportChannel,45.f);
                    addPiece(plan,x+7.f,y+28.f,.16f,kMainChannel,-45.f);
                    break;
                case DecoStyle::Happy:
                    for (int i=-3;i<=3;++i) {
                        float dx=i*7.f, dy=22.f+(i%2==0?0.f:6.f);
                        addPiece(plan,x+dx,y+dy,.20f+(i%3)*.025f,i%2?kSupportChannel:kMainChannel,i*12.f);
                    }
                    addPiece(plan,x-24.f,y+13.f,.17f,kMainChannel);
                    addPiece(plan,x+25.f,y+16.f,.17f,kSupportChannel);
                    addPiece(plan,x-17.f,y+31.f,.15f,kSupportChannel);
                    addPiece(plan,x+16.f,y+32.f,.15f,kMainChannel);
                    break;
                case DecoStyle::Pixel:
                    for (int side : {-1,1}) for (int row=0;row<3;++row) for (int col=0;col<3;++col) {
                        if ((row+col+static_cast<int>(index))%3==0) continue;
                        addPiece(plan,x+side*(19.f+col*5.f),y+17.f+row*5.f,.16f,
                            (row+col)%2?kMainChannel:kSupportChannel);
                    }
                    addPiece(plan,x-22.f,y-14.f,.16f,kMainChannel);
                    addPiece(plan,x+22.f,y-14.f,.16f,kSupportChannel);
                    break;
            }
        }
        return plan;
    }

    static std::string num(float value) {
        std::ostringstream out; out<<std::fixed<<std::setprecision(2)<<value; return out.str();
    }

    static std::string serializePlan(DecoPlan const& plan, DecoStyle style, bool triggers) {
        std::ostringstream out;
        auto palette=paletteFor(style);
        const int mainChannel=triggers?kMainChannel:0, supportChannel=triggers?kSupportChannel:0;
        if (triggers && plan.hasTargets) {
            float triggerX=plan.firstX-60.f;
            out<<"1,899,2,"<<num(triggerX)<<",3,0,7,"<<palette.supportR<<",8,"<<palette.supportG
               <<",9,"<<palette.supportB<<",10,0,23,"<<kSupportChannel<<";";
            out<<"1,899,2,"<<num(triggerX+24.f)<<",3,0,7,"<<palette.mainR<<",8,"<<palette.mainG
               <<",9,"<<palette.mainB<<",10,0,23,"<<kMainChannel<<";";
        }
        for (auto const& piece:plan.pieces) {
            int channel=piece.channel==kMainChannel?mainChannel:supportChannel;
            out<<"1,"<<kSquareObjectID<<",2,"<<num(piece.x)<<",3,"<<num(piece.y)
               <<",6,"<<num(piece.rotation)<<",21,"<<channel<<",32,"<<num(piece.scale)<<",24,3,25,0;";
        }
        return out.str();
    }

    static void removePreview(EditorUI* ui) {
        if (!ui || !ui->m_editorLayer || !ui->m_editorLayer->m_objectLayer) return;
        if (auto old=ui->m_editorLayer->m_objectLayer->getChildByTag(kPreviewTag))
            old->removeFromParentAndCleanup(true);
    }

    static void drawPreview(EditorUI* ui, DecoPlan const& plan, DecoStyle style) {
        if (!ui || !ui->m_editorLayer || !ui->m_editorLayer->m_objectLayer) return;
        removePreview(ui);
        if (!plan.hasTargets) return;
        auto palette=paletteFor(style);
        auto draw=CCDrawNode::create();
        if (!draw) return;
        draw->setTag(kPreviewTag);
        for (auto const& piece:plan.pieces) {
            float half=15.f*piece.scale;
            auto color=piece.channel==kMainChannel?palette.mainPreview:palette.supportPreview;
            CCPoint a{piece.x-half,piece.y-half}, b{piece.x+half,piece.y-half};
            CCPoint c{piece.x+half,piece.y+half}, d{piece.x-half,piece.y+half};
            draw->drawSegment(a,b,1.4f,color); draw->drawSegment(b,c,1.4f,color);
            draw->drawSegment(c,d,1.4f,color); draw->drawSegment(d,a,1.4f,color);
        }
        ui->m_editorLayer->m_objectLayer->addChild(draw,100000);
    }
}

class DecoForgePopup : public geode::Popup {
protected:
    EditorUI* m_editor=nullptr;
    DecoStyle m_style=DecoStyle::Hell;
    bool m_supports=true, m_triggers=false;
    CCLabelBMFont* m_status=nullptr;

    bool init(EditorUI* editor) {
        m_editor=editor;
        if (!geode::Popup::init(340.f,245.f)) return false;
        setTitle("DecoForge - Live Generator");
        auto hint=CCLabelBMFont::create("Select blocks, then choose a style","goldFont.fnt");
        hint->setScale(.34f); hint->setPosition({170.f,218.f}); addChild(hint);
        auto menu=CCMenu::create(); menu->setPosition({0.f,0.f}); addChild(menu);

        // Compact text-only menu items keep the popup inside the editor safe area.
        addStyleButton(menu,"HELL",45.f,180.f,menu_selector(DecoForgePopup::onHell));
        addStyleButton(menu,"MODERN",125.f,180.f,menu_selector(DecoForgePopup::onModern));
        addStyleButton(menu,"SIMPLE",205.f,180.f,menu_selector(DecoForgePopup::onSimple));
        addStyleButton(menu,"AQUATIC",285.f,180.f,menu_selector(DecoForgePopup::onAquatic));
        addStyleButton(menu,"HEAVEN",45.f,148.f,menu_selector(DecoForgePopup::onHeaven));
        addStyleButton(menu,"DARK",125.f,148.f,menu_selector(DecoForgePopup::onDark));
        addStyleButton(menu,"HAPPY",205.f,148.f,menu_selector(DecoForgePopup::onHappy));
        addStyleButton(menu,"PIXEL",285.f,148.f,menu_selector(DecoForgePopup::onPixel));

        auto supportLabel=CCLabelBMFont::create("SUPPORTS: ON","goldFont.fnt");
        supportLabel->setScale(.38f);
        auto supportButton=CCMenuItemLabel::create(supportLabel,this,menu_selector(DecoForgePopup::onToggleSupports));
        supportButton->setPosition({88.f,105.f}); menu->addChild(supportButton);

        auto triggerLabel=CCLabelBMFont::create("PALETTE: OFF","goldFont.fnt");
        triggerLabel->setScale(.38f);
        auto triggerButton=CCMenuItemLabel::create(triggerLabel,this,menu_selector(DecoForgePopup::onToggleTriggers));
        triggerButton->setPosition({252.f,105.f}); menu->addChild(triggerButton);

        m_status=CCLabelBMFont::create("Solid blocks | Palette channels 1 and 2","bigFont.fnt");
        m_status->setScale(.32f); m_status->setPosition({170.f,76.f}); addChild(m_status);

        auto previewLabel=CCLabelBMFont::create("PREVIEW","goldFont.fnt");
        previewLabel->setScale(.46f);
        auto previewButton=CCMenuItemLabel::create(previewLabel,this,menu_selector(DecoForgePopup::onRefreshPreview));
        previewButton->setPosition({95.f,36.f}); menu->addChild(previewButton);

        auto generateLabel=CCLabelBMFont::create("GENERATE","goldFont.fnt");
        generateLabel->setScale(.46f);
        auto generateButton=CCMenuItemLabel::create(generateLabel,this,menu_selector(DecoForgePopup::onGenerate));
        generateButton->setPosition({245.f,36.f}); menu->addChild(generateButton);
        updatePreview();
        return true;
    }

    void addStyleButton(CCMenu* menu,char const* label,float x,float y,SEL_MenuHandler callback) {
        auto text=CCLabelBMFont::create(label,"goldFont.fnt");
        text->setScale(.40f);
        auto button=CCMenuItemLabel::create(text,this,callback);
        button->setPosition({x,y}); menu->addChild(button);
    }
    void setStyle(DecoStyle style) { m_style=style; updatePreview(); }
    void updateStatus() {
        if (!m_status) return;
        std::string text="Solid blocks | Palette channels 1 and 2 | "; text+=m_triggers?"Triggers ON":"Triggers OFF";
        m_status->setString(text.c_str());
    }
    void updatePreview() { if (m_editor) drawPreview(m_editor,makePlan(m_editor,m_style,m_supports),m_style); }
    void onHell(CCObject*) { setStyle(DecoStyle::Hell); }
    void onModern(CCObject*) { setStyle(DecoStyle::Modern); }
    void onSimple(CCObject*) { setStyle(DecoStyle::Simple); }
    void onAquatic(CCObject*) { setStyle(DecoStyle::Aquatic); }
    void onHeaven(CCObject*) { setStyle(DecoStyle::Heaven); }
    void onDark(CCObject*) { setStyle(DecoStyle::Dark); }
    void onHappy(CCObject*) { setStyle(DecoStyle::Happy); }
    void onPixel(CCObject*) { setStyle(DecoStyle::Pixel); }
    void onToggleSupports(CCObject*) { m_supports=!m_supports; updateStatus(); updatePreview(); }
    void onToggleTriggers(CCObject*) { m_triggers=!m_triggers; updateStatus(); }
    void onRefreshPreview(CCObject*) { updatePreview(); }
    void onGenerate(CCObject*) {
        if (!m_editor || !m_editor->m_editorLayer) return;
        auto plan=makePlan(m_editor,m_style,m_supports);
        if (!plan.hasTargets) {
            FLAlertLayer::create("DecoForge","Select one or more blocks in the editor first, then open DecoForge again.","OK")->show();
            return;
        }
        auto objectString=serializePlan(plan,m_style,m_triggers);
        auto created=m_editor->pasteObjects(objectString,false,false);
        removePreview(m_editor);
        auto count=created?created->count():0;
        FLAlertLayer::create("DecoForge",fmt::format("Generated {} solid decoration blocks{}.",count,m_triggers?" with 2 palette triggers (channels 1 and 2)":"" ).c_str(),"OK")->show();
        onClose(nullptr);
    }

public:
    static DecoForgePopup* create(EditorUI* editor) {
        auto popup=new DecoForgePopup();
        if (popup->init(editor)) { popup->autorelease(); return popup; }
        delete popup; return nullptr;
    }
    void onExit() override { removePreview(m_editor); geode::Popup::onExit(); }
};

class $modify(DecoForgeEditorUI,EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto winSize=CCDirector::sharedDirector()->getWinSize();
        auto menu=CCMenu::create(); menu->setPosition({winSize.width-55.f,winSize.height-62.f});
        auto button=CCMenuItemSpriteExtra::create(ButtonSprite::create("DECO"),this,menu_selector(DecoForgeEditorUI::onOpenDecoForge));
        button->setID("decoforge-open-button"_spr); menu->addChild(button);
        addChild(menu,10000);
        return true;
    }
    void onOpenDecoForge(CCObject*) { if (auto popup=DecoForgePopup::create(this)) popup->show(); }
};
