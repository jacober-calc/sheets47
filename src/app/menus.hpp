// Original Sheets47 code, MIT license. Shared menu registration for UI/actions.
#pragma once
#include <array>

namespace sheets47 {
enum class Menu { Worksheet, Range, File, More, History };
enum class MenuSection { Onsheets, Offsheets };
enum class MenuAction { None, GoTo, InsertRow, DeleteRow, Help, Info, History, Undo, Redo, Back };

struct MenuItem {
    const char* label;
    MenuAction action;
};

struct MenuPage {
    Menu id, parent;
    MenuSection section;
    const char* title;
    std::array<MenuItem, 6> items;
};

// Register implemented pages here. Future offsheet pages use the same actions,
// section and parent contract; unimplemented tools do not create dead buttons.
inline const MenuPage* menu_page(Menu id) {
    static constexpr MenuPage pages[] = {
        {Menu::More, Menu::Worksheet, MenuSection::Onsheets, "Worksheet tools",
         {{{"GO TO", MenuAction::GoTo},
           {"INSROW", MenuAction::InsertRow},
           {"DELROW", MenuAction::DeleteRow},
           {"HELP", MenuAction::Help},
           {"INFO", MenuAction::Info},
           {">>", MenuAction::History}}}},
        {Menu::History, Menu::More, MenuSection::Onsheets, "Edit history",
         {{{"UNDO", MenuAction::Undo},
           {"REDO", MenuAction::Redo},
           {"", MenuAction::None},
           {"", MenuAction::None},
           {"", MenuAction::None},
           {"BACK", MenuAction::Back}}}},
    };
    for (const auto& page : pages)
        if (page.id == id) return &page;
    return nullptr;
}
}  // namespace sheets47
