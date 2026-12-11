#if defined(GEODE_IS_ANDROID) || defined(GEODE_IS_IOS)

#include <Geode/Geode.hpp>
#include <Geode/ui/Popup.hpp>
#include <Geode/ui/TextInput.hpp>
#include <Geode/ui/ScrollLayer.hpp>

#include "common.hh"

using namespace geode::prelude;

namespace uv::mobile_ui {
    class MobilePopup;
    static MobilePopup *instance = nullptr;

    // A single boolean hack toggle, bound by its uv::hacks id string.
    class HackToggle : public CCMenuItemToggler {
    public:
        std::string hack_id;
        bool default_value;
    };

    // A single numeric hack value, bound by its uv::hacks id string.
    // Plain +/- stepper buttons instead of a slider widget, since the exact
    // Geode slider header/API isn't something I could verify without a
    // real build - this only needs CCMenuItemSpriteExtra, which is solid.
    class HackStepper : public CCNode {
    public:
        std::string hack_id;
        float min_value, max_value, step, value;
        CCLabelBMFont *label = nullptr;
        std::string label_fmt;

        static HackStepper* create(std::string const &id, float def, float mn, float mx, float st, std::string const &fmt) {
            auto ret = new HackStepper();
            if (ret && ret->init(id, def, mn, mx, st, fmt)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        bool init(std::string const &id, float def, float mn, float mx, float st, std::string const &fmt) {
            if (!CCNode::init()) return false;
            hack_id = id;
            min_value = mn;
            max_value = mx;
            step = st;
            label_fmt = fmt;
            value = uv::hacks::get<float>(id, def);

            this->setContentSize({280.0f, 34.0f});
            this->setAnchorPoint({0.0f, 0.0f});

            label = CCLabelBMFont::create("", "bigFont.fnt");
            label->setScale(0.4f);
            label->setAnchorPoint({0.0f, 0.5f});
            label->setPosition({40.0f, 17.0f});
            this->addChild(label);
            updateLabel();

            auto menu = CCMenu::create();
            menu->setPosition({0.0f, 0.0f});
            this->addChild(menu);

            auto minus_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("-", "bigFont.fnt", "GJ_button_06.png", 0.9f),
                this, menu_selector(HackStepper::onMinus)
            );
            minus_btn->setPosition({14.0f, 17.0f});
            menu->addChild(minus_btn);

            auto plus_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("+", "bigFont.fnt", "GJ_button_01.png", 0.9f),
                this, menu_selector(HackStepper::onPlus)
            );
            plus_btn->setPosition({266.0f, 17.0f});
            menu->addChild(plus_btn);

            return true;
        }

        void updateLabel() {
            char buf[128];
            snprintf(buf, sizeof(buf), label_fmt.c_str(), value);
            label->setString(buf);
        }

        void onMinus(CCObject*) {
            value = std::max(min_value, value - step);
            uv::hacks::set<float>(hack_id, value);
            updateLabel();
        }

        void onPlus(CCObject*) {
            value = std::min(max_value, value + step);
            uv::hacks::set<float>(hack_id, value);
            updateLabel();
        }
    };

    class MobilePopup : public geode::Popup<> {
    protected:
        CCNode *bot_page = nullptr;
        CCNode *hacks_page = nullptr;
        geode::TextInput *macro_name_input = nullptr;
        geode::ScrollLayer *macro_list = nullptr;
        CCMenuItemSpriteExtra *bot_page_btn = nullptr;
        CCMenuItemSpriteExtra *hacks_page_btn = nullptr;
        std::vector<HackToggle*> toggles;

        bool setup() override {
            this->setTitle("uvBot");
            auto size = this->m_mainLayer->getContentSize();

            auto page_menu = CCMenu::create();
            bot_page_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Bot", "goldFont.fnt", "GJ_button_02.png", 0.8f),
                this, menu_selector(MobilePopup::onPageBot)
            );
            hacks_page_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Hacks", "goldFont.fnt", "GJ_button_01.png", 0.8f),
                this, menu_selector(MobilePopup::onPageHacks)
            );
            bot_page_btn->setPosition({-40.0f, 0.0f});
            hacks_page_btn->setPosition({40.0f, 0.0f});
            page_menu->addChild(bot_page_btn);
            page_menu->addChild(hacks_page_btn);
            page_menu->setPosition({size.width / 2.0f, size.height - 25.0f});
            this->m_mainLayer->addChild(page_menu);

            bot_page = CCNode::create();
            bot_page->setAnchorPoint({0.0f, 0.0f});
            bot_page->setPosition({0.0f, 0.0f});
            bot_page->setContentSize(size);
            this->m_mainLayer->addChild(bot_page);
            buildBotPage(size);

            hacks_page = CCNode::create();
            hacks_page->setAnchorPoint({0.0f, 0.0f});
            hacks_page->setPosition({0.0f, 0.0f});
            hacks_page->setContentSize(size);
            hacks_page->setVisible(false);
            this->m_mainLayer->addChild(hacks_page);
            buildHacksPage(size);

            return true;
        }

        void onPageBot(CCObject*) {
            bot_page->setVisible(true);
            hacks_page->setVisible(false);
        }

        void onPageHacks(CCObject*) {
            bot_page->setVisible(false);
            hacks_page->setVisible(true);
            refreshMacroList();
        }

        // ---------- Bot page ----------

        void buildBotPage(CCSize const &size) {
            auto state_menu = CCMenu::create();
            const char *labels[3] = {"None", "Record", "Play"};
            for (int i = 0; i < 3; i++) {
                auto btn = CCMenuItemSpriteExtra::create(
                    ButtonSprite::create(labels[i], "bigFont.fnt",
                        (int)uv::bot::current_state == i ? "GJ_button_02.png" : "GJ_button_04.png", 0.7f),
                    this, menu_selector(MobilePopup::onStateButton)
                );
                btn->setTag(i);
                btn->setPosition({(i - 1) * 85.0f, size.height - 65.0f});
                state_menu->addChild(btn);
            }
            state_menu->setPosition({size.width / 2.0f, 0.0f});
            bot_page->addChild(state_menu);

            macro_name_input = geode::TextInput::create(220.0f, "Macro Name");
            macro_name_input->setPosition({size.width / 2.0f, size.height - 100.0f});
            bot_page->addChild(macro_name_input);

            auto action_menu = CCMenu::create();
            auto save_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Save", "bigFont.fnt", "GJ_button_01.png", 0.65f),
                this, menu_selector(MobilePopup::onSave)
            );
            auto load_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Load", "bigFont.fnt", "GJ_button_01.png", 0.65f),
                this, menu_selector(MobilePopup::onLoad)
            );
            auto clear_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Clear", "bigFont.fnt", "GJ_button_06.png", 0.65f),
                this, menu_selector(MobilePopup::onClear)
            );
            save_btn->setPosition({-75.0f, 0.0f});
            load_btn->setPosition({0.0f, 0.0f});
            clear_btn->setPosition({75.0f, 0.0f});
            action_menu->addChild(save_btn);
            action_menu->addChild(load_btn);
            action_menu->addChild(clear_btn);
            action_menu->setPosition({size.width / 2.0f, size.height - 140.0f});
            bot_page->addChild(action_menu);

            auto folder_menu = CCMenu::create();
            auto folder_btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create("Open Macros folder", "bigFont.fnt", "GJ_button_05.png", 0.65f),
                this, menu_selector(MobilePopup::onOpenFolder)
            );
            folder_menu->addChild(folder_btn);
            folder_menu->setPosition({size.width / 2.0f, size.height - 175.0f});
            bot_page->addChild(folder_menu);

            macro_list = geode::ScrollLayer::create({size.width - 40.0f, size.height - 210.0f});
            macro_list->setPosition({20.0f, 15.0f});
            bot_page->addChild(macro_list);
            refreshMacroList();
        }

        void onStateButton(CCObject *sender) {
            int tag = static_cast<CCNode*>(sender)->getTag();
            uv::bot::current_state = static_cast<uv::bot::state>(tag);
            uv::bot::current_input_action = 0;
            uv::bot::current_physic_player_1_action = 0;
            uv::bot::current_physic_player_2_action = 0;
            if (tag == uv::bot::state::recording) uv::bot::record_tps = uv::hacks::get("tps", 240.0f);
            // Refresh button sprites so the active state is visually highlighted.
            bot_page->removeAllChildren();
            buildBotPage(this->m_mainLayer->getContentSize());
        }

        void onSave(CCObject*) {
            std::string name = geode::utils::string::trim(macro_name_input->getString());
            if (!name.empty()) uv::bot::save(name);
        }

        void onLoad(CCObject*) {
            std::string name = geode::utils::string::trim(macro_name_input->getString());
            if (!name.empty()) uv::bot::load(name);
        }

        void onClear(CCObject*) {
            uv::bot::clear();
            macro_name_input->setString("");
        }

        void onOpenFolder(CCObject*) {
            geode::utils::file::openFolder(uv::macro_path);
        }

        void refreshMacroList() {
            if (!macro_list) return;
            macro_list->m_contentLayer->removeAllChildren();

            std::error_code error;
            float y = 0.0f;
            float row_h = 30.0f;
            int count = 0;

            for (auto const &dir_entry : std::filesystem::directory_iterator(uv::to_std_path(uv::macro_path), error)) {
                if (!dir_entry.is_regular_file()) continue;
                std::string path = dir_entry.path().string();
                std::string name;
                if (path.ends_with(".uv")) {
                    int from = path.rfind(dir_entry.path().preferred_separator);
                    if (from == std::string::npos) from = 0;
                    name = path.substr(from + 1, path.size() - from - 4);
                } else {
                    bool matched = false;
                    for (auto &ext : uv::bot::foreign::supported_exts) {
                        if (path.ends_with(ext)) { matched = true; break; }
                    }
                    if (!matched) continue;
                    int from = path.rfind(dir_entry.path().preferred_separator);
                    if (from == std::string::npos) from = 0;
                    name = path.substr(from + 1, path.size() - from - 1);
                }

                auto row_menu = CCMenu::create();
                auto btn = CCMenuItemSpriteExtra::create(
                    ButtonSprite::create(name.c_str(), "bigFont.fnt", "GJ_button_04.png", 0.6f),
                    this, menu_selector(MobilePopup::onMacroButton)
                );
                // Stash the macro name via a CCString user object since tags are ints only.
                btn->setUserObject(CCString::create(name));
                row_menu->addChild(btn);
                row_menu->setPosition({macro_list->getContentSize().width / 2.0f, y + row_h / 2.0f});
                macro_list->m_contentLayer->addChild(row_menu);

                y += row_h;
                count++;
            }

            macro_list->m_contentLayer->setContentSize({macro_list->getContentSize().width, std::max(y, macro_list->getContentSize().height)});
            if (count == 0) {
                auto empty_label = CCLabelBMFont::create("No macros saved... :_(", "bigFont.fnt");
                empty_label->setScale(0.5f);
                empty_label->setPosition({macro_list->getContentSize().width / 2.0f, macro_list->getContentSize().height / 2.0f});
                macro_list->m_contentLayer->addChild(empty_label);
            }
        }

        void onMacroButton(CCObject *sender) {
            auto btn = static_cast<CCNode*>(sender);
            auto name_obj = static_cast<CCString*>(btn->getUserObject());
            if (!name_obj) return;
            std::string name = name_obj->getCString();

            if (name.ends_with(".uv") || !name.contains(".")) {
                uv::bot::load(name);
            } else {
                uv::bot::foreign::load(name);
                size_t dot = name.rfind('.');
                if (dot != std::string::npos) name = name.substr(0, dot);
            }
            macro_name_input->setString(name);
        }

        // ---------- Hacks page ----------

        CCMenuItemToggler* addToggle(CCMenu *menu, std::string const &id, bool def, const char *label, CCPoint pos) {
            bool v = uv::hacks::get<bool>(id, def);
            auto on_sprite = CCSprite::createWithSpriteFrameName("GJ_checkOn_001.png");
            auto off_sprite = CCSprite::createWithSpriteFrameName("GJ_checkOff_001.png");
            auto toggler = CCMenuItemToggler::create(off_sprite, on_sprite, this, menu_selector(MobilePopup::onHackToggle));
            toggler->setScale(0.6f);
            toggler->toggle(v);
            toggler->setUserObject(CCString::create(id));
            toggler->setPosition(pos);
            menu->addChild(toggler);

            auto text = CCLabelBMFont::create(label, "bigFont.fnt");
            text->setScale(0.35f);
            text->setAnchorPoint({0.0f, 0.5f});
            text->setPosition({pos.x + 16.0f, pos.y});
            menu->addChild(text);

            return toggler;
        }

        void onHackToggle(CCObject *sender) {
            auto item = static_cast<CCMenuItemToggler*>(sender);
            auto id_obj = static_cast<CCString*>(item->getUserObject());
            if (!id_obj) return;
            // CCMenuItemToggler flips its internal on/off state before calling
            // the selector, so isToggled() already reflects the new value.
            uv::hacks::set<bool>(id_obj->getCString(), item->isToggled());
        }

        void buildHacksPage(CCSize const &size) {
            auto scroll = geode::ScrollLayer::create({size.width - 40.0f, size.height - 60.0f});
            scroll->setPosition({20.0f, 10.0f});
            hacks_page->addChild(scroll);

            auto menu = CCMenu::create();
            menu->setPosition({0.0f, 0.0f});
            scroll->m_contentLayer->addChild(menu);

            float y = scroll->getContentSize().height - 20.0f;
            float row = 26.0f;
            float x = 20.0f;

            addToggle(menu, "speedhack", false, "Speedhack", {x, y}); y -= row;
            addToggle(menu, "speedhack-classic", false, "Classic Mode Speedhack", {x, y}); y -= row;
            addToggle(menu, "lock-delta", false, "Lock DeltaTime", {x, y}); y -= row;
            addToggle(menu, "practice-fix", true, "Practice Fix", {x, y}); y -= row;
            addToggle(menu, "accuracy-fix", true, "Accuracy Fix", {x, y}); y -= row * 1.5f;

            addToggle(menu, "noclip", false, "Noclip", {x, y}); y -= row;
            addToggle(menu, "noclip-p1", false, "Noclip Player 1", {x, y}); y -= row;
            addToggle(menu, "noclip-p2", false, "Noclip Player 2", {x, y}); y -= row * 1.5f;

            addToggle(menu, "hitboxes", false, "Show Hitboxes", {x, y}); y -= row;
            addToggle(menu, "hitboxes-trajectory", false, "Show Trajectory", {x, y}); y -= row * 1.5f;

            addToggle(menu, "layout-mode", false, "Layout Mode", {x, y}); y -= row;
            addToggle(menu, "layout-mode-shake", true, "Remove Shake Triggers", {x, y}); y -= row * 1.5f;

            addToggle(menu, "copy-hack", false, "Copy Hack", {x, y}); y -= row * 1.5f;

            auto add_stepper = [&](std::string const &id, float def, float mn, float mx, float st, std::string const &fmt) {
                auto s = HackStepper::create(id, def, mn, mx, st, fmt);
                s->setPosition({x, y - 10.0f});
                menu->addChild(s);
                y -= 40.0f;
            };

            add_stepper("tps", 240.0f, 240.0f, 10000.0f, 10.0f, "TPS: %.2f");
            add_stepper("speedhack-multiplier", 1.0f, 0.0f, 3.0f, 0.1f, "Speedhack: %.2fx");
            add_stepper("hitboxes-thickness", 0.3f, 0.01f, 3.0f, 0.05f, "Hitboxes Thickness: %.2f");
            add_stepper("hitboxes-trajectory-length", 100.0f, 1.0f, 1000.0f, 10.0f, "Trajectory Length: %.0f frames");

            scroll->m_contentLayer->setContentSize({scroll->getContentSize().width, scroll->getContentSize().height - y + 20.0f});
        }

    public:
        static MobilePopup* create() {
            auto ret = new MobilePopup();
            if (ret && ret->initAnchored(340.0f, 280.0f)) {
                ret->autorelease();
                return ret;
            }
            delete ret;
            return nullptr;
        }

        void onClose(CCObject *sender) override {
            geode::Popup<>::onClose(sender);
            instance = nullptr;
        }
    };

    void toggle(void) {
        if (instance) {
            instance->onClose(nullptr);
            return;
        }
        instance = MobilePopup::create();
        if (instance) instance->show();
    }
}

#endif
