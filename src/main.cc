#include <Geode/Geode.hpp>

#include <imgui-cocos.hpp>

#include "common.hh"

namespace uv {
    std::vector<std::string> installed_conflict_mods;
};

$on_mod(Loaded) {
    ImGuiCocos::get().setup(uv::gui::setup).draw(uv::gui::draw);
    
    std::vector<asp::fs::Path> paths = {
        uv::macro_path,
        uv::showcase_path,
    };

    std::error_code error;

    for (auto &path : paths) {
        std::filesystem::path std_path = uv::to_std_path(path);
        if (!std::filesystem::exists(std_path, error) || !std::filesystem::is_directory(std_path, error)) {
            if (!geode::utils::file::createDirectory(path)) {
                geode::log::warn("Couldn't create '{}'", path.string());
            }
        }
    }
    
    const std::vector<std::string> conflict_mods = {
        "syzzi.click_between_frames",
        "tobyadd.gdh",
    };

    for (auto &mod : conflict_mods) {
        geode::Mod *modobj = geode::Loader::get()->getLoadedMod(mod);
        // getLoadedMod only returns mods that are actually loaded (i.e. enabled),
        // so there's no separate isEnabled() check needed anymore.
        if (modobj) uv::installed_conflict_mods.push_back(modobj->getName());
    }

    if (!uv::installed_conflict_mods.empty()) {
        geode::Mod *uv = geode::Mod::get();
        std::vector<geode::Hook*> hooks = uv->getHooks();
        const std::unordered_set<std::string> essential_hooks = {
            "cocos2d::CCMouseDispatcher::dispatchScrollMSG",
            "cocos2d::CCIMEDispatcher::dispatchDeleteBackward",
            "cocos2d::CCIMEDispatcher::dispatchInsertText",
            "cocos2d::CCKeyboardDispatcher::dispatchKeyboardMSG",
            "cocos2d::CCTouchDispatcher::touches",
            "cocos2d::CCEGLView::swapBuffers",
            "cocos2d::CCEGLView::toggleFullScreen",
            "cocos2d::CCEGLView::onGLFWKeyCallback",
        };
        for (auto &i : hooks) {
            if (essential_hooks.contains(static_cast<std::string>(i->getDisplayName()))) continue;
            if (!i->disable().isOk()) geode::log::warn("Couldn't panic disable hook {}", i->getDisplayName());
        }
    }
}
