// Original Sheets47 code, MIT license.
#pragma once
#include "engine/functions.hpp"
#include "engine/workbook.hpp"
#include "menus.hpp"
#include "storage/storage.hpp"
#include <array>
#include <string_view>

namespace sheets47 {
enum class Key {
    None, Unmapped, Up, Down, Left, Right, Enter, Backspace, Exit, Shift, Digit, Character,
    Add, Subtract, Multiply, Divide, Dot, Sign, Exponent, F1, F2, F3, F4, F5, F6, Setup
};

struct Event {
    Key key = Key::None;
    char character = 0;
};

enum class Mode { Worksheet, Editor, Reference, Functions, Alphabet, GoTo, Help, Info, Confirm };

// Grid cells visible at once; the renderer draws exactly this window.
inline constexpr unsigned VisibleRows = 6, VisibleColumns = 4;

class Application {
public:
    explicit Application(Storage&);
    bool start();
    // Returns true when anything that is drawn may have changed.
    bool handle(Event);
    bool save();
    bool prepare_setup();
    bool suspend();
    void resumed();
    void notify(const char*);

    bool dirty() const { return workbook.revision() != saved_revision_; }
    bool editing() const { return mode == Mode::Editor || mode == Mode::GoTo || mode == Mode::Alphabet; }
    bool alpha() const { return mode == Mode::Alphabet; }
    Cell edit_origin() const { return edit_cell_; }
    // The cell whose address and stored source the formula bar shows.
    Cell formula_cell() const;
    // The open confirmation question; separate from status, which other events update.
    const char* prompt() const { return prompt_; }
    bool take_setup_request() {
        const bool value = setup_request_;
        setup_request_ = false;
        return value;
    }
    std::array<std::string_view, 6> softkeys() const;
    Area selection() const { return Area::between(selecting ? anchor : view.active, view.active); }

    // State read by the renderer and the platform loop.
    Workbook workbook;
    ViewState view;
    Mode mode = Mode::Worksheet;
    Menu menu = Menu::Worksheet;
    bool selecting = false;
    Cell anchor{};
    std::string editor;
    size_t edit_cursor = 0;
    unsigned function_index = 0;
    int function_category = -1;  // -1: category list, otherwise a FunctionCategory.
    unsigned function_category_index = 0;
    unsigned alphabet_bank = 0;
    bool shifted = false;
    char status[96]{};
    char memory_info[64]{};

private:
    enum class Pending { None, New, Demo, Open, Clear, DeleteRow, Setup };

    Storage& storage_;
    uint64_t saved_revision_ = 0;
    bool setup_request_ = false;
    bool setup_without_save_ = false;
    std::vector<Record> clipboard_;
    Area copied_{};
    Cell edit_cell_{};
    bool has_clipboard_ = false;
    Mode alphabet_return_ = Mode::Editor;
    Pending pending_ = Pending::None;
    const char* prompt_ = "";

    void move(int dx, int dy);
    void begin_edit(bool formula = false);
    bool fits(size_t length);
    bool append(std::string_view);
    bool append(char);
    void erase_before_cursor();
    void confirm(Pending, const char*);
    void execute(Pending);
    bool feedback(bool);
    void menu_action(MenuAction);
    void commit_edit();
    void cycle_format();
    void return_to_editor();

    void handle_confirm(Event);
    void handle_alphabet(Event);
    void handle_functions(Event);
    void handle_reference(Event);
    void handle_editor(Event, bool shifted_event);
    bool handle_worksheet(Event);
    void worksheet_softkey(unsigned);
    void range_softkey(unsigned);
    void file_softkey(unsigned);
};
}  // namespace sheets47
