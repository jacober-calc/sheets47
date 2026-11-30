// Original Sheets47 code, MIT license. Original compact 5x7 glyph definitions.
#include "renderer.hpp"
#include "util/text.hpp"
#include <algorithm>
#include <cstring>

namespace sheets47 {
namespace {
struct Glyph {
    char c;
    uint8_t columns[5];  // Bit n of each column is glyph row n (top first).
};
constexpr Glyph Glyphs[] = {
    {' ', {0, 0, 0, 0, 0}},          {'!', {0, 0, 95, 0, 0}},         {'"', {0, 7, 0, 7, 0}},
    {'#', {20, 127, 20, 127, 20}},   {'$', {36, 42, 127, 42, 18}},    {'%', {35, 19, 8, 100, 98}},
    {'&', {54, 73, 85, 34, 80}},     {'\'', {0, 0, 7, 0, 0}},         {'(', {0, 28, 34, 65, 0}},
    {')', {0, 65, 34, 28, 0}},       {'*', {20, 8, 62, 8, 20}},       {'+', {8, 8, 62, 8, 8}},
    {',', {0, 80, 48, 0, 0}},        {'-', {8, 8, 8, 8, 8}},          {'.', {0, 96, 96, 0, 0}},
    {'/', {32, 16, 8, 4, 2}},        {'0', {62, 81, 73, 69, 62}},     {'1', {0, 66, 127, 64, 0}},
    {'2', {66, 97, 81, 73, 70}},     {'3', {33, 65, 69, 75, 49}},     {'4', {24, 20, 18, 127, 16}},
    {'5', {39, 69, 69, 69, 57}},     {'6', {60, 74, 73, 73, 48}},     {'7', {1, 113, 9, 5, 3}},
    {'8', {54, 73, 73, 73, 54}},     {'9', {6, 73, 73, 41, 30}},      {':', {0, 54, 54, 0, 0}},
    {';', {0, 86, 54, 0, 0}},        {'<', {8, 20, 34, 65, 0}},       {'=', {20, 20, 20, 20, 20}},
    {'>', {0, 65, 34, 20, 8}},       {'?', {2, 1, 81, 9, 6}},         {'@', {50, 73, 121, 65, 62}},
    {'A', {126, 17, 17, 17, 126}},   {'B', {127, 73, 73, 73, 54}},    {'C', {62, 65, 65, 65, 34}},
    {'D', {127, 65, 65, 34, 28}},    {'E', {127, 73, 73, 73, 65}},    {'F', {127, 9, 9, 9, 1}},
    {'G', {62, 65, 73, 73, 122}},    {'H', {127, 8, 8, 8, 127}},      {'I', {0, 65, 127, 65, 0}},
    {'J', {32, 64, 65, 63, 1}},      {'K', {127, 8, 20, 34, 65}},     {'L', {127, 64, 64, 64, 64}},
    {'M', {127, 2, 12, 2, 127}},     {'N', {127, 4, 8, 16, 127}},     {'O', {62, 65, 65, 65, 62}},
    {'P', {127, 9, 9, 9, 6}},        {'Q', {62, 65, 81, 33, 94}},     {'R', {127, 9, 25, 41, 70}},
    {'S', {38, 73, 73, 73, 50}},     {'T', {1, 1, 127, 1, 1}},        {'U', {63, 64, 64, 64, 63}},
    {'V', {31, 32, 64, 32, 31}},     {'W', {63, 64, 56, 64, 63}},     {'X', {99, 20, 8, 20, 99}},
    {'Y', {7, 8, 112, 8, 7}},        {'Z', {97, 81, 73, 69, 67}},     {'[', {0, 127, 65, 65, 0}},
    {'\\', {2, 4, 8, 16, 32}},       {']', {0, 65, 65, 127, 0}},      {'^', {4, 2, 1, 2, 4}},
    {'_', {64, 64, 64, 64, 64}},     {'|', {0, 0, 127, 0, 0}},        {'~', {8, 4, 8, 16, 8}},
};
constexpr char FirstPrintable = ' ', LastPrintable = '~';

// Direct lookup from printable ASCII to a glyph; anything without one draws '?'.
constexpr auto GlyphIndex = [] {
    std::array<uint8_t, LastPrintable - FirstPrintable + 1> index{};
    uint8_t fallback = 0;
    for (unsigned i = 0; i < std::size(Glyphs); ++i)
        if (Glyphs[i].c == '?') fallback = uint8_t(i);
    index.fill(fallback);
    for (unsigned i = 0; i < std::size(Glyphs); ++i) index[Glyphs[i].c - FirstPrintable] = uint8_t(i);
    return index;
}();

const uint8_t* glyph(char c) {
    if (c >= 'a' && c <= 'z') c = char(c - 'a' + 'A');  // Lowercase uses uppercase glyphs.
    const auto& g = c >= FirstPrintable && c <= LastPrintable ? Glyphs[GlyphIndex[c - FirstPrintable]]
                                                              : Glyphs[GlyphIndex['?' - FirstPrintable]];
    return g.columns;
}

// Screen layout (pixels). The grid shows VisibleColumns columns between these
// vertical edges: row numbers, then four cells.
constexpr int Edges[] = {0, 28, 152, 222, 304, 390};
constexpr int TitleHeight = 19, SourceY = 25, HeadingTop = 46, GridTop = 64, RowHeight = 21;
constexpr int GridBottom = GridTop + int(VisibleRows) * RowHeight;  // 190
constexpr int PanelTop = 46, PanelHeight = 145;                     // Editor/function/help panels.
constexpr int StatusY = 192, StatusSplit = 44, SoftkeyY = 210, SoftkeyWidth = 62, SoftkeyPitch = 66;
constexpr int EditorColumns = 31, EditorRows = 5;
static_assert(EditorColumns * EditorRows >= int(MaxInput) + 1, "editor panel holds the draft and cursor");

constexpr const char* HelpLines[] = {
    "NAV: 8/2/4/6 MOVE; ENTER EDIT",   "EDIT: F1 ABC; F2 REF; F3 FUNC", "ABC: UP/DN BANK; F1-F6 LETTERS",
    "FORM: =; REF INSERTS A1 ADDRESS", "RANGE: MOVE; COPY, FILLDN, FORMAT", "FILE: SAVE / OPEN / NEW / DEMO",
    "MORE: >> THEN >> UNDO / REDO",    "SHIFT+0 SETUP; SHIFT+EXIT OFF",
};
}  // namespace

void Canvas::pixel(int x, int y, bool black) {
    if (x < 0 || x >= ScreenWidth || y < 0 || y >= ScreenHeight) return;
    auto& byte = pixels[size_t(y) * ScreenStride + unsigned(x) / 8];
    const auto mask = uint8_t(0x80u >> (x % 8));
    if (black) byte |= mask;
    else byte &= uint8_t(~mask);
}

void Canvas::rect(int x, int y, int w, int h, bool black) {
    const int x0 = std::max(0, x), x1 = std::min(ScreenWidth, x + w);
    const int y0 = std::max(0, y), y1 = std::min(ScreenHeight, y + h);
    for (int row = y0; row < y1; ++row) {
        int px = x0;
        for (; px < x1 && (px % 8); ++px) pixel(px, row, black);  // Leading partial byte.
        if (const int bytes = (x1 - px) / 8; bytes > 0) {          // Whole bytes at once.
            std::memset(pixels.data() + size_t(row) * ScreenStride + unsigned(px) / 8, black ? 0xFF : 0, size_t(bytes));
            px += bytes * 8;
        }
        for (; px < x1; ++px) pixel(px, row, black);  // Trailing partial byte.
    }
}

void Canvas::outline(int x, int y, int w, int h, int weight) {
    rect(x, y, w, weight);
    rect(x, y + h - weight, w, weight);
    rect(x, y, weight, h);
    rect(x + w - weight, y, weight, h);
}

void Canvas::text(int x, int y, std::string_view text, int sx, int sy, bool inverted, int max_width) {
    const int limit = std::min(ScreenWidth, x + max_width);
    for (char c : text) {
        if (x + 5 * sx > limit) break;
        const auto* g = glyph(c);
        for (int col = 0; col < 5; ++col)
            for (int row = 0; row < 7; ++row)
                if (g[col] & (1u << row)) rect(x + col * sx, y + row * sy, sx, sy, !inverted);
        x += 6 * sx;
    }
}

void Renderer::worksheet(const Application& app) {
    auto& c = canvas;
    // Title bar: program name, menu page title and the unsaved marker.
    c.rect(0, 0, ScreenWidth, TitleHeight);
    c.text(4, 2, "SHEETS47", 2, 2, true, 120);
    const auto* page = menu_page(app.menu);
    const std::string_view title = page ? page->title : "WORKBOOK";
    c.text(226, 3, title, 1, 2, true, 168);
    if (app.dirty()) c.text(226 + 6 * int(title.size()), 3, " *", 1, 2, true, 168 - 6 * int(title.size()));

    // Formula bar: cell address and its stored source (the draft while picking a reference).
    const Cell cell = app.formula_cell();
    c.outline(1, 22, 47, 20);
    c.text(5, SourceY, address(cell), 1, 2, false, 42);
    c.text(57, SourceY, app.mode == Mode::Reference ? std::string_view(app.editor) : app.workbook.source(cell), 1, 2,
           false, 337);
    c.rect(0, 45, ScreenWidth, 1);

    // Column headings.
    for (unsigned i = 0; i < VisibleColumns; ++i) {
        const unsigned column = app.view.left + i;
        if (column >= MaxCols) continue;
        const bool active = column == app.view.active.col;
        if (active) c.rect(Edges[i + 1] + 1, HeadingTop, Edges[i + 2] - Edges[i + 1] - 1, 17);
        const char letter = char('A' + column);
        c.text((Edges[i + 1] + Edges[i + 2]) / 2 - 3, 48, std::string_view(&letter, 1), 1, 2, active);
    }
    c.rect(0, GridTop - 1, Edges[5] + 1, 1);

    // Rows: number, then cells with right-aligned numbers and abbreviated long text.
    const Area selected = app.selection();
    for (unsigned i = 0; i < VisibleRows; ++i) {
        const unsigned row = app.view.top + i;
        if (row >= MaxRows) continue;
        const int top = GridTop + int(i) * RowHeight;
        const bool active = row == app.view.active.row;
        if (active) c.rect(0, top, Edges[1], RowHeight);
        char number[6];
        TextWriter(number).number(row + 1);
        c.text(2, top + 3, number, 1, 2, active, 26);
        for (unsigned j = 0; j < VisibleColumns; ++j) {
            const unsigned col = app.view.left + j;
            if (col >= MaxCols) continue;
            const Cell value{uint16_t(row), uint8_t(col)};
            if (app.selecting && row >= selected.first.row && row <= selected.last.row && col >= selected.first.col &&
                col <= selected.last.col)
                for (int yy = top + 3; yy < top + 19; yy += 4)
                    for (int xx = Edges[j + 1] + 3; xx < Edges[j + 2] - 2; xx += 4) c.pixel(xx, yy);
            auto content = app.workbook.display(value);
            const int width = Edges[j + 2] - Edges[j + 1] - 8;
            const int scale = content.size() * 12 <= size_t(width) ? 2 : 1;
            if (content.size() * 6 > size_t(width)) {
                content.resize(unsigned(width) / 6);
                if (content.size() > 2) content.replace(content.size() - 2, 2, "..");
            }
            int x = Edges[j + 1] + 4;
            if (app.workbook.numeric(value)) x = Edges[j + 2] - 4 - int(content.size()) * 6 * scale;
            c.text(x, top + 3, content, scale, 2, false, width);
        }
        c.rect(0, top + RowHeight - 1, Edges[5] + 1, 1);
    }
    for (int edge : Edges) c.rect(edge, HeadingTop, 1, GridBottom - HeadingTop);

    // Selection outline, clipped to the visible window (it always contains the active cell).
    if (app.selecting) {
        const int left = std::max(int(selected.first.col), int(app.view.left)) - int(app.view.left);
        const int right = std::min(int(selected.last.col), int(app.view.left + VisibleColumns - 1)) - int(app.view.left);
        const int top = std::max(int(selected.first.row), int(app.view.top)) - int(app.view.top);
        const int bottom = std::min(int(selected.last.row), int(app.view.top + VisibleRows - 1)) - int(app.view.top);
        c.outline(Edges[left + 1], GridTop + top * RowHeight, Edges[right + 2] - Edges[left + 1] + 1,
                  (bottom - top + 1) * RowHeight, 2);
    }
    // Active cell frame with its corner handle.
    const unsigned active_col = app.view.active.col - app.view.left, active_row = app.view.active.row - app.view.top;
    if (active_col < VisibleColumns && active_row < VisibleRows) {
        const int x = Edges[active_col + 1], y = GridTop + int(active_row) * RowHeight;
        c.outline(x, y, Edges[active_col + 2] - x + 1, RowHeight, 2);
        c.rect(Edges[active_col + 2] - 3, y + 17, 4, 4);
    }
    // Vertical scroll bar and its thumb.
    c.rect(392, GridTop, 1, GridBottom - GridTop);
    c.rect(395, GridTop + int(app.view.top) * 100 / int(MaxRows - VisibleRows), 3, 24);

    // Status text: one line at full width beside the horizontal scroll bar, then the rest.
    const std::string_view status(app.status);
    c.text(3, StatusY, status.substr(0, StatusSplit), 1, 1, false, 266);
    if (status.size() > StatusSplit) c.text(3, 200, status.substr(StatusSplit), 1, 1, false, 390);
    // Horizontal scroll bar with arrowheads.
    constexpr unsigned MaxLeft = MaxCols - VisibleColumns;
    c.rect(280, 196, 109, 1);
    c.rect(280 + int(std::min(unsigned(app.view.left), MaxLeft) * 90 / MaxLeft), 194, 17, 5);
    c.rect(276, 195, 1, 3);
    c.pixel(275, 196);
    c.rect(393, 195, 1, 3);
    c.pixel(394, 196);
}

void Renderer::overlay(const Application& app) {
    auto& c = canvas;
    if (app.mode == Mode::Editor || app.mode == Mode::Alphabet || app.mode == Mode::GoTo) {
        c.rect(0, PanelTop, ScreenWidth, PanelHeight, false);
        c.outline(1, PanelTop + 1, ScreenWidth - 2, PanelHeight - 3);
        if (app.mode == Mode::GoTo) c.text(8, 53, "GO TO CELL", 1, 2);
        else if (app.mode == Mode::Alphabet) c.text(8, 53, "LETTERS: UP/DN BANK; ENTER BACK", 1, 2);
        else c.text(8, 53, "EDIT " + address(app.edit_origin()), 1, 2);
        // The draft wraps at EditorColumns, with '_' drawn at the cursor position.
        const std::string_view draft(app.editor);
        const size_t cursor = std::min(app.edit_cursor, draft.size()), length = draft.size() + 1;
        for (unsigned row = 0; row < EditorRows; ++row) {
            char line[EditorColumns];
            size_t count = 0;
            for (size_t k = size_t(row) * EditorColumns; k < length && count < EditorColumns; ++k)
                line[count++] = k < cursor ? draft[k] : k == cursor ? '_' : draft[k - 1];
            c.text(8, 75 + int(row) * 18, std::string_view(line, count), 2, 2, false, 384);
        }
        c.text(8, 169, app.mode == Mode::Alphabet ? "F1-F6 INSERT; BSP ERASES" : "ENTER SAVE CELL / EXIT CANCEL", 1,
               2, false, 384);
    } else if (app.mode == Mode::Functions) {
        c.rect(0, PanelTop, ScreenWidth, PanelHeight, false);
        const bool categories = app.function_category < 0;
        const unsigned index = categories ? app.function_category_index : app.function_index;
        const auto category = FunctionCategory(categories ? 0 : app.function_category);
        const unsigned count = categories ? FunctionCategoryCount : function_count(category);
        constexpr std::string_view heading = "FUNCTIONS";
        constexpr std::string_view separator = " > ";
        c.text(5, 48, heading, 1, 2, false, 390);
        if (!categories) {
            const int x = 5 + 6 * int(heading.size());
            c.text(x, 48, separator, 1, 2, false, 390 - (x - 5));
            const int name_x = x + 6 * int(separator.size());
            c.text(name_x, 48, FunctionCategories[app.function_category], 1, 2, false, 390 - (name_x - 5));
        }
        char position[32];
        TextWriter(position).number(index + 1).text("/").number(count).text("  UP/DN");
        c.text(284, 64, position, 1, 1, false, 110);
        const unsigned first = (index / 5) * 5;
        for (unsigned row = 0; row < 5 && first + row < count; ++row) {
            const unsigned i = first + row;
            const int y = 68 + int(row) * 18;
            const bool selected = i == index;
            if (selected) c.rect(4, y - 1, 266, 16);
            c.text(7, y, categories ? FunctionCategories[i] : category_function(category, i).name, 1, 2, selected, 260);
        }
        if (categories) {
            c.text(5, 164, "ENTER OPENS / BACK RETURNS TO EDIT", 1, 2, false, 390);
        } else {
            const auto& fn = category_function(category, index);
            c.text(5, 162, fn.signature, 1, 1, false, 390);
            c.text(5, 176, fn.hint, 1, 1, false, 390);
        }
    } else if (app.mode == Mode::Help) {
        c.rect(0, PanelTop, ScreenWidth, PanelHeight, false);
        for (unsigned i = 0; i < std::size(HelpLines); ++i) c.text(5, 49 + int(i) * 17, HelpLines[i], 1, 2, false, 390);
    } else if (app.mode == Mode::Info) {
        c.rect(0, PanelTop, ScreenWidth, PanelHeight, false);
        char version[40], history[64];
        TextWriter(version).text("SHEETS47 ").text(Version).text(" / SPREADER");
        TextWriter(history)
            .text("UNDO ")
            .number(static_cast<long long>(app.workbook.undo_count()))
            .text(" / REDO ")
            .number(static_cast<long long>(app.workbook.redo_count()))
            .text(" / HISTORY ")
            .number(static_cast<long long>(app.workbook.history_bytes() / 1024))
            .text("K");
        c.text(5, 50, version, 1, 2);
        c.text(5, 73, "A1:Z256 / 256 POPULATED CELLS", 1, 2);
        c.text(5, 96, "SAVE: /SHEETS47", 1, 2);
        c.text(5, 119, app.memory_info, 1, 2);
        c.text(5, 142, "IDLE: SLEEP / CHANGED ROWS ONLY", 1, 2);
        c.text(5, 165, history, 1, 2);
    } else if (app.mode == Mode::Confirm) {
        c.rect(20, 80, 360, 90, false);
        c.outline(20, 80, 360, 90, 2);
        c.text(30, 92, "CONFIRM", 2, 2);
        const std::string_view message(app.prompt());
        c.text(30, 117, message.substr(0, 54), 1, 2, false, 340);
        c.text(30, 139, message.size() > 54 ? message.substr(54) : "F1 YES / F6 CANCEL", 1, 2, false, 340);
    }
}

void Renderer::draw(const Application& app) {
    canvas.clear();
    worksheet(app);
    overlay(app);
    auto& c = canvas;
    if (app.shifted) c.text(362, 25, "SHIFT", 1, 1);
    const auto keys = app.softkeys();
    for (int i = 0; i < 6; ++i) {
        const int x = 2 + i * SoftkeyPitch;
        c.rect(x, SoftkeyY, SoftkeyWidth, 28);
        c.text(x + (SoftkeyWidth - int(keys[i].size()) * 6) / 2, 217, keys[i], 1, 2, true, SoftkeyWidth);
    }
}

unsigned Renderer::present(DisplayPort& display, bool force) {
    std::array<bool, ScreenHeight> changed{};
    unsigned count = 0;
    for (unsigned row = 0; row < unsigned(ScreenHeight); ++row) {
        const auto* current = canvas.pixels.data() + row * ScreenStride;
        auto* old = previous_.data() + row * ScreenStride;
        if (force || !valid_ || std::memcmp(current, old, ScreenStride) != 0) {
            display.row(row, current);
            std::memcpy(old, current, ScreenStride);
            changed[row] = true;
            ++count;
        }
    }
    // Refresh each run of consecutive changed rows with one LCD transfer.
    for (unsigned first = 0; first < unsigned(ScreenHeight);) {
        if (!changed[first]) {
            ++first;
            continue;
        }
        unsigned last = first + 1;
        while (last < unsigned(ScreenHeight) && changed[last]) ++last;
        display.refresh(first, last - first);
        first = last;
    }
    valid_ = true;
    return count;
}
}  // namespace sheets47
