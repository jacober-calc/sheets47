// Original Sheets47 code, MIT license.
#include "application.hpp"
#include "util/text.hpp"
#include <algorithm>

namespace sheets47 {
namespace {
// One table drives both the ABC softkey labels and the inserted characters.
constexpr std::string_view AlphabetBanks[] = {"ABCDEF", "GHIJKL", "MNOPQR", "STUVWX", "YZ '$:", "=,^<>%"};
constexpr unsigned AlphabetBankCount = std::size(AlphabetBanks);

static_assert(MaxInput == 143, "update InputLimitMessage");
constexpr const char* InputLimitMessage = "Input limit: 143 characters";
constexpr const char* EditorHint = "ENTER commits; EXIT cancels";

bool digit(Event event, char value) { return event.key == Key::Digit && event.character == value; }
// Navigation keys: arrows, or the 8/2/4/6 digit cross outside text entry.
bool up(Event event) { return event.key == Key::Up || digit(event, '8'); }
bool down(Event event) { return event.key == Key::Down || digit(event, '2'); }
bool left(Event event) { return event.key == Key::Left || digit(event, '4'); }
bool right(Event event) { return event.key == Key::Right || digit(event, '6'); }
bool softkey(Event event) { return event.key >= Key::F1 && event.key <= Key::F6; }
unsigned softkey_index(Event event) { return unsigned(event.key) - unsigned(Key::F1); }
}  // namespace

Application::Application(Storage& storage) : storage_(storage) {}

void Application::notify(const char* value) { TextWriter(status).text(value); }

bool Application::start() {
    const auto result = storage_.load(workbook, view);
    saved_revision_ = workbook.revision();
    move(0, 0);
    if (result == LoadResult::Loaded) notify(storage_.error()[0] ? storage_.error() : "Workbook opened");
    else if (result == LoadResult::Empty) notify("NEW: ENTER/EDIT to enter a cell");
    else notify(storage_.error());
    return result != LoadResult::Failed;
}

bool Application::feedback(bool ok) {
    notify(ok ? "READY" : workbook.error());
    return ok;
}

bool Application::save() {
    if (storage_.save(workbook, view)) {
        saved_revision_ = workbook.revision();
        notify("SAVED /SHEETS47");
        return true;
    }
    notify(storage_.error());
    return false;
}

bool Application::suspend() { return !dirty() || save(); }

bool Application::prepare_setup() {
    shifted = false;
    const bool continue_unsaved = setup_without_save_;
    setup_without_save_ = false;
    if (mode == Mode::Confirm) {
        notify("Answer YES or CANCEL before SETUP");
        return false;
    }
    if (mode == Mode::Reference || mode == Mode::Functions || editing()) {
        notify("Finish or cancel the edit before SETUP");
        return false;
    }
    if (dirty() && !continue_unsaved && !save()) {
        confirm(Pending::Setup, "Save failed. SETUP can reset; continue unsaved?");
        return false;
    }
    return true;
}

void Application::resumed() {
    if (dirty()) notify("UNSAVED: FILE > SAVE to retry");
}

Cell Application::formula_cell() const {
    const bool own_cell = mode == Mode::Editor || mode == Mode::Functions ||
                          (mode == Mode::Alphabet && alphabet_return_ == Mode::Editor);
    return own_cell ? edit_cell_ : view.active;
}

void Application::move(int dx, int dy) {
    view.active.col = uint8_t(std::clamp(int(view.active.col) + dx, 0, int(MaxCols) - 1));
    view.active.row = uint16_t(std::clamp(int(view.active.row) + dy, 0, int(MaxRows) - 1));
    if (view.active.row < view.top) view.top = view.active.row;
    if (view.active.row >= view.top + VisibleRows) view.top = uint16_t(view.active.row - (VisibleRows - 1));
    if (view.active.col < view.left) view.left = view.active.col;
    if (view.active.col >= view.left + VisibleColumns) view.left = uint8_t(view.active.col - (VisibleColumns - 1));
}

void Application::begin_edit(bool formula) {
    selecting = false;  // Editing ends a range selection, as COPY and FILLDN do.
    edit_cell_ = view.active;
    editor = formula ? "=" : workbook.input(view.active);
    edit_cursor = editor.size();
    mode = Mode::Editor;
    notify(EditorHint);
}

bool Application::fits(size_t length) {
    if (editor.size() + length <= MaxInput) return true;
    notify(InputLimitMessage);
    return false;
}

bool Application::append(std::string_view text) {
    if (!fits(text.size())) return false;
    editor.insert(edit_cursor, text);
    edit_cursor += text.size();
    return true;
}

bool Application::append(char character) { return append(std::string_view(&character, 1)); }

void Application::erase_before_cursor() {
    if (edit_cursor) editor.erase(--edit_cursor, 1);
}

void Application::confirm(Pending pending, const char* message) {
    pending_ = pending;
    prompt_ = message;
    mode = Mode::Confirm;
    notify(message);
}

void Application::return_to_editor() {
    mode = Mode::Editor;
    notify(EditorHint);
}

void Application::execute(Pending pending) {
    switch (pending) {
    case Pending::New:
        if (feedback(workbook.replace({}))) {
            view = {};
            notify("NEW WORKSHEET - unsaved");
        }
        break;
    case Pending::Demo:
        if (feedback(workbook.demo())) {
            view = {};
            view.active = {1, 3};
            notify("DEMO: edit B2 to change totals");
        }
        break;
    case Pending::Open: {
        const auto result = storage_.load(workbook, view);
        if (result == LoadResult::Loaded) {
            saved_revision_ = workbook.revision();
            notify(storage_.error()[0] ? storage_.error() : "Workbook opened");
            move(0, 0);
        } else {
            notify(result == LoadResult::Empty ? "No saved workbook" : storage_.error());
        }
        break;
    }
    case Pending::Clear:
        feedback(workbook.clear(selection()));
        break;
    case Pending::DeleteRow:
        feedback(workbook.erase_row(view.active.row));
        break;
    case Pending::Setup:
        setup_request_ = true;
        setup_without_save_ = true;
        break;
    case Pending::None:
        break;
    }
    selecting = false;
    menu = Menu::Worksheet;
}

std::array<std::string_view, 6> Application::softkeys() const {
    if (mode == Mode::Alphabet) {
        std::array<std::string_view, 6> labels{};
        const auto bank = AlphabetBanks[alphabet_bank];
        for (size_t i = 0; i < labels.size(); ++i) labels[i] = bank[i] == ' ' ? "SPACE" : bank.substr(i, 1);
        return labels;
    }
    if (mode == Mode::Confirm) return {pending_ == Pending::Setup ? "CONTINUE" : "YES", "", "", "", "", "CANCEL"};
    if (mode == Mode::Help || mode == Mode::Info) return {"", "", "", "", "", "BACK"};
    if (mode == Mode::Functions) return {function_category < 0 ? "OPEN" : "INSERT", "", "", "", "", "BACK"};
    if (mode == Mode::Reference) return {"INSERT", ":", "$", "", "", "BACK"};
    if (mode == Mode::GoTo) return {"ABC", "", "", "", "", "CANCEL"};
    if (editing()) return {"ABC", "REF", "FUNC", shifted ? "," : "(", shifted ? "\"" : ")", "CANCEL"};
    if (menu == Menu::Range) return {"COPY", "PASTE", "FILLDN", "FORMAT", "CLEAR", "BACK"};
    if (menu == Menu::File) return {"SAVE", "OPEN", "NEW", "DEMO", "SETUP", "BACK"};
    if (const auto* page = menu_page(menu)) {
        std::array<std::string_view, 6> labels{};
        for (size_t i = 0; i < labels.size(); ++i) labels[i] = page->items[i].label;
        return labels;
    }
    return {"EDIT", "RANGE", "FORM", "FORMAT", "FILE", ">>"};
}

void Application::menu_action(MenuAction action) {
    switch (action) {
    case MenuAction::GoTo:
        editor.clear();
        edit_cursor = 0;
        mode = Mode::GoTo;
        notify("Enter address, e.g. A12; ENTER");
        break;
    case MenuAction::InsertRow:
        feedback(workbook.insert_row(view.active.row));
        break;
    case MenuAction::DeleteRow:
        confirm(Pending::DeleteRow, "Delete this row and shift cells up?");
        break;
    case MenuAction::Help:
        mode = Mode::Help;
        break;
    case MenuAction::Info:
        mode = Mode::Info;
        break;
    case MenuAction::History:
        menu = Menu::History;
        break;
    case MenuAction::Undo:
    case MenuAction::Redo: {
        const bool undo = action == MenuAction::Undo;
        if (undo ? workbook.undo() : workbook.redo()) {
            selecting = false;
            move(0, 0);
            notify(undo ? "UNDONE" : "REDONE");
        } else {
            notify(workbook.error());
        }
        break;
    }
    case MenuAction::Back:
        if (const auto* page = menu_page(menu)) menu = page->parent;
        break;
    case MenuAction::None:
        break;
    }
}

void Application::handle_confirm(Event event) {
    if (event.key == Key::F1) {
        const auto action = pending_;
        pending_ = Pending::None;
        mode = Mode::Worksheet;
        execute(action);
    } else if (event.key == Key::Exit || event.key == Key::F6) {
        pending_ = Pending::None;
        mode = Mode::Worksheet;
        notify("Cancelled");
    }
}

void Application::handle_alphabet(Event event) {
    if (up(event)) alphabet_bank = (alphabet_bank + AlphabetBankCount - 1) % AlphabetBankCount;
    else if (down(event)) alphabet_bank = (alphabet_bank + 1) % AlphabetBankCount;
    else if (softkey(event)) append(AlphabetBanks[alphabet_bank][softkey_index(event)]);
    else if (event.key == Key::Enter || event.key == Key::Exit) mode = alphabet_return_;
    else if (event.key == Key::Backspace) erase_before_cursor();
}

void Application::handle_functions(Event event) {
    const bool categories = function_category < 0;
    unsigned& index = categories ? function_category_index : function_index;
    const unsigned count = categories ? FunctionCategoryCount : function_count(FunctionCategory(function_category));
    if (up(event)) {
        index = (index + count - 1) % count;
    } else if (down(event)) {
        index = (index + 1) % count;
    } else if (event.key == Key::Enter || event.key == Key::F1 || (event.key == Key::Right && categories)) {
        if (categories) {
            function_category = int(function_category_index);
            function_index = 0;
            return;
        }
        const auto& fn = category_function(FunctionCategory(function_category), function_index);
        const std::string_view name(fn.name);
        const std::string_view call = std::string_view(fn.signature).ends_with("()") ? "()" : "(";
        // Keep the picker and draft intact if the insertion cannot fit.
        if (!fits(name.size() + call.size())) return;
        // Allocate for the whole token before either insertion changes the draft.
        editor.reserve(editor.size() + name.size() + call.size());
        append(name);
        append(call);
        mode = Mode::Editor;
        notify(fn.signature);
    } else if (event.key == Key::Exit || event.key == Key::F6 || event.key == Key::Left) {
        if (categories) return_to_editor();
        else function_category = -1;
    }
}

void Application::handle_reference(Event event) {
    if (event.key == Key::Enter || event.key == Key::F1) {
        // On overflow stay in REF; the limit message is shown.
        if (append(address(view.active))) return_to_editor();
    } else if (event.key == Key::F2) {
        append(':');
    } else if (event.key == Key::F3) {
        append('$');
    } else if (event.key == Key::Exit || event.key == Key::F6) {
        return_to_editor();
    } else if (up(event)) {
        move(0, -1);
    } else if (down(event)) {
        move(0, 1);
    } else if (left(event)) {
        move(-1, 0);
    } else if (right(event)) {
        move(1, 0);
    }
}

void Application::commit_edit() {
    if (mode == Mode::GoTo) {
        Cell target;
        if (!parse_address(editor, target)) {
            notify("Enter an address A1 to Z256");
            return;
        }
        view.active = target;
        move(0, 0);
        mode = Mode::Worksheet;
        menu = Menu::Worksheet;
        notify("READY");
    } else if (feedback(workbook.set(edit_cell_, editor))) {
        mode = Mode::Worksheet;
        view.active = edit_cell_;
        move(0, 0);
    }
}

// Editor and GO TO share text entry; only the cell editor offers REF, FUNC,
// parentheses and the shifted comma/quote.
void Application::handle_editor(Event event, bool shifted_event) {
    const bool cell_editor = mode == Mode::Editor;
    switch (event.key) {
    case Key::Exit:
    case Key::F6:
        if (cell_editor) {
            view.active = edit_cell_;
            move(0, 0);
        } else {
            menu = Menu::Worksheet;  // Same menu as after a successful GO TO.
        }
        mode = Mode::Worksheet;
        notify("Edit cancelled");
        return;
    case Key::Enter:
        commit_edit();
        return;
    case Key::Backspace:
        erase_before_cursor();
        return;
    case Key::Left:
        if (edit_cursor) --edit_cursor;
        return;
    case Key::Right:
        if (edit_cursor < editor.size()) ++edit_cursor;
        return;
    case Key::F1:
        alphabet_return_ = mode;
        mode = Mode::Alphabet;
        return;
    case Key::Character:
    case Key::Digit:
        append(event.character);
        return;
    case Key::Add:
        append('+');
        return;
    case Key::Subtract:
    case Key::Sign:
        append('-');
        return;
    case Key::Multiply:
        append('*');
        return;
    case Key::Divide:
        append('/');
        return;
    case Key::Dot:
        append('.');
        return;
    case Key::Exponent:
        append('E');
        return;
    default:
        break;
    }
    if (!cell_editor) return;
    if (event.key == Key::F2) {
        if (editor.empty()) append('=');
        mode = Mode::Reference;
        notify("Move to cell; ENTER inserts reference");
    } else if (event.key == Key::F3) {
        if (editor.empty()) append('=');
        function_category = -1;
        mode = Mode::Functions;
    } else if (event.key == Key::F4) {
        append(shifted_event ? ',' : '(');
    } else if (event.key == Key::F5) {
        append(shifted_event ? '"' : ')');
    }
}

// Applies the format after the active cell's one to the selection (the active
// cell alone outside RANGE): General, Fixed2, Scientific, then General again.
void Application::cycle_format() {
    const auto next = Format((unsigned(workbook.format(view.active)) + 1) % FormatCount);
    feedback(workbook.set_format(selection(), next));
}

void Application::worksheet_softkey(unsigned f) {
    switch (f) {
    case 0:
        begin_edit();
        break;
    case 1:
        selecting = true;
        anchor = view.active;
        menu = Menu::Range;
        notify("Move to extend selection");
        break;
    case 2:
        begin_edit(true);
        break;
    case 3:
        cycle_format();
        break;
    case 4:
        menu = Menu::File;
        break;
    default:
        menu = Menu::More;
        break;
    }
}

void Application::range_softkey(unsigned f) {
    switch (f) {
    case 0: {
        const auto area = selection();
        if (feedback(workbook.capture(area, clipboard_))) {
            copied_ = area;
            has_clipboard_ = true;
            selecting = false;
            notify("Copied; move then RANGE > PASTE");
        }
        break;
    }
    case 1:
        if (has_clipboard_) feedback(workbook.paste(clipboard_, copied_, view.active));
        else notify("Clipboard empty");
        selecting = false;
        break;
    case 2:
        feedback(workbook.fill_down(selection()));
        selecting = false;
        break;
    case 3:
        // The selection stays, so repeated presses keep cycling the whole range.
        cycle_format();
        break;
    case 4:
        confirm(Pending::Clear, "Clear selected cells? YES / CANCEL");
        break;
    default:
        menu = Menu::Worksheet;
        selecting = false;
        break;
    }
}

void Application::file_softkey(unsigned f) {
    switch (f) {
    case 0:
        save();
        break;
    case 1:
        if (dirty()) confirm(Pending::Open, "Discard unsaved edits and open?");
        else execute(Pending::Open);
        break;
    case 2:
        if (dirty()) confirm(Pending::New, "Discard unsaved edits and create new?");
        else execute(Pending::New);
        break;
    case 3:
        if (dirty()) confirm(Pending::Demo, "Replace unsaved sheet with demo?");
        else execute(Pending::Demo);
        break;
    case 4:
        setup_request_ = true;
        break;
    default:
        menu = Menu::Worksheet;
        break;
    }
}

bool Application::handle_worksheet(Event event) {
    if (up(event) || down(event) || left(event) || right(event)) {
        move(left(event) ? -1 : right(event) ? 1 : 0, up(event) ? -1 : down(event) ? 1 : 0);
        notify("READY");
    } else if (event.key == Key::Enter || digit(event, '5')) {
        begin_edit();
    } else if (event.key == Key::Exit) {
        selecting = false;
        menu = Menu::Worksheet;
        notify("READY");
    } else if (softkey(event)) {
        const unsigned f = softkey_index(event);
        if (menu == Menu::Worksheet) worksheet_softkey(f);
        else if (menu == Menu::Range) range_softkey(f);
        else if (menu == Menu::File) file_softkey(f);
        else if (const auto* page = menu_page(menu)) menu_action(page->items[f].action);
    } else {
        return false;
    }
    return true;
}

bool Application::handle(Event event) {
    try {
        if (event.key == Key::None) return false;
        if (event.key == Key::Shift) {
            shifted = !shifted;
            return true;
        }
        const bool shifted_event = shifted;
        shifted = false;
        // An open question is answered first, so no other key (an unmapped
        // key, SETUP) can act or change the screen behind the dialog.
        if (mode == Mode::Confirm) {
            handle_confirm(event);
            return true;
        }
        if (event.key == Key::Unmapped) {
            notify("Key has no worksheet action; FILE > SETUP");
            return true;
        }
        if (event.key == Key::Setup || (shifted_event && digit(event, '0'))) {
            setup_request_ = true;
            return true;
        }
        switch (mode) {
        case Mode::Help:
        case Mode::Info:
            if (event.key == Key::Exit || event.key == Key::Enter || event.key == Key::F6) mode = Mode::Worksheet;
            return true;
        case Mode::Alphabet:
            handle_alphabet(event);
            return true;
        case Mode::Functions:
            handle_functions(event);
            return true;
        case Mode::Reference:
            handle_reference(event);
            return true;
        case Mode::Editor:
        case Mode::GoTo:
            handle_editor(event, shifted_event);
            return true;
        case Mode::Worksheet:
        case Mode::Confirm:
            break;
        }
        // A key without a worksheet action still cleared a visible SHIFT latch.
        return handle_worksheet(event) || shifted_event;
    } catch (const std::bad_alloc&) {
        notify("Memory full; cancel edit or save workbook");
        return true;
    }
}
}  // namespace sheets47
