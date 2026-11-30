// Original Sheets47 code, MIT license. Pinned Spreader patches are documented.
#include "workbook.hpp"
#include "functions.hpp"
#include "number_format.hpp"
#include "util/text.hpp"
#include <spreader/coerce.h>
#include <spreader/sheet.h>
#include <algorithm>
#include <cstring>
#include <stdexcept>

namespace sheets47 {
static_assert(MaxRows == 256 && MaxCols == 26 && MaxNesting == 12 && MaxCells == 256,
              "user-facing limit messages below quote these values");

namespace {
using Spreader::Sheet;
using Spreader::String;

// The 0.1.0 formula grammar is ASCII; these checks never consult a locale.
constexpr bool is_digit(char c) { return c >= '0' && c <= '9'; }
constexpr bool is_alpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
constexpr bool is_alnum(char c) { return is_digit(c) || is_alpha(c); }
constexpr char to_upper(char c) { return c >= 'a' && c <= 'z' ? char(c - 'a' + 'A') : c; }

Spreader::Point point(Cell c) { return {c.col, c.row}; }
bool valid(Cell c) { return c.col < MaxCols && c.row < MaxRows; }
bool valid(Area area) {
    return valid(area.first) && valid(area.last) && area.first.row <= area.last.row &&
           area.first.col <= area.last.col;
}
unsigned width(Area a) { return unsigned(a.last.col - a.first.col) + 1; }
unsigned height(Area a) { return unsigned(a.last.row - a.first.row) + 1; }
Area area_at(Cell origin, unsigned columns, unsigned rows) {
    return {origin, {uint16_t(origin.row + rows - 1), uint8_t(origin.col + columns - 1)}};
}
bool contains(Area a, Cell c) {
    return c.row >= a.first.row && c.row <= a.last.row && c.col >= a.first.col && c.col <= a.last.col;
}
bool overlaps(Area a, Area b) {
    return a.first.row <= b.last.row && a.last.row >= b.first.row && a.first.col <= b.last.col &&
           a.last.col >= b.first.col;
}
bool ascii_text(std::string_view text) {
    return std::all_of(text.begin(), text.end(), [](char c) { return c >= 32 && c <= 126; });
}
bool equals_upper(std::string_view raw, std::string_view upper) {
    return raw.size() == upper.size() &&
           std::equal(raw.begin(), raw.end(), upper.begin(), [](char a, char b) { return to_upper(a) == b; });
}
bool known_function(std::string_view raw) {
    return std::any_of(std::begin(Functions), std::end(Functions),
                       [raw](const FunctionSpec& fn) { return equals_upper(raw, fn.name); });
}

size_t source_bytes(const std::vector<Record>& records) {
    size_t bytes = records.capacity() * sizeof(Record);
    for (const auto& record : records) bytes += record.input.capacity() + 1;
    return bytes;
}

std::string ascii(const String& value, const char* prefix = "") {
    std::string out(prefix);
    out.reserve(out.size() + value.storage_size());
    for (char32_t c : String::utf32_view(value)) out += c >= 32 && c <= 126 ? char(c) : '?';
    return out;
}

// Skips a decimal literal (digits, optional fraction, optional exponent with
// at least one digit), as the engine's lexer does. Returns the index after it,
// or start+1 when only a lone '.' is present.
size_t skip_number(std::string_view s, size_t start) {
    size_t i = start;
    bool digits = false;
    while (i < s.size() && is_digit(s[i])) ++i, digits = true;
    if (i < s.size() && s[i] == '.') {
        ++i;
        while (i < s.size() && is_digit(s[i])) ++i, digits = true;
    }
    if (!digits) return start + 1;
    if (i < s.size() && (s[i] == 'e' || s[i] == 'E')) {
        size_t exponent = i + 1;
        if (exponent < s.size() && (s[exponent] == '+' || s[exponent] == '-')) ++exponent;
        if (exponent < s.size() && is_digit(s[exponent])) {
            i = exponent;
            while (i < s.size() && is_digit(s[i])) ++i;
        }
    }
    return i;
}

// Pre-screen for formulas: only catalog functions, single-letter columns with
// rows 1..256, bounded parentheses and known error literals. Spreader still
// parses and evaluates the formula; this only enforces the 0.1.0 limits.
bool allowed_formula(std::string_view input) {
    static constexpr std::string_view errors[] = {"#DIV/0!", "#N/A", "#NAME?", "#NULL!", "#NUM!",
                                                  "#REF!", "#VALUE!", "#SPILL!", "#GETTING_DATA"};
    unsigned nesting = 0;
    bool reference = false;
    const size_t n = input.size();
    for (size_t i = 1; i < n;) {
        const char c = input[i];
        if (c == '#') {
            const auto* error = std::find_if(std::begin(errors), std::end(errors),
                                             [&](std::string_view e) { return input.substr(i).starts_with(e); });
            if (error == std::end(errors)) return false;
            i += error->size();
            reference = *error == "#REF!";
        } else if (c == ':') {
            if (!reference) return false;
            size_t next = i + 1;
            while (next < n && input[next] == ' ') ++next;
            if (next < n && input[next] == '$') ++next;
            if (next >= n || !is_alpha(input[next])) return false;
            ++i;
            reference = false;
        } else if (c == '"') {
            reference = false;
            ++i;
            while (i < n) {
                if (input[i++] != '"') continue;
                if (i < n && input[i] == '"') ++i;  // Escaped quote inside text.
                else break;
            }
        } else if (is_digit(c) || c == '.') {
            reference = false;
            i = skip_number(input, i);
        } else if (c == '$' || is_alpha(c)) {
            if (c == '$') ++i;
            const size_t start = i;
            while (i < n && (is_alnum(input[i]) || input[i] == '.')) ++i;
            const std::string_view token = input.substr(start, i - start);
            size_t next = i;
            while (next < n && input[next] == ' ') ++next;
            if (next < n && input[next] == '(') {
                if (!known_function(token)) return false;
            } else if (!equals_upper(token, "TRUE") && !equals_upper(token, "FALSE")) {
                // A cell reference: one column letter, optional $, rows 1..256.
                // Function identifiers may contain digits and dots.
                if (i < n && input[i] == '$') ++i;
                std::string_view row = token.empty() ? token : token.substr(1);
                if (token.size() == 1) {
                    const size_t digits = i;
                    while (i < n && is_digit(input[i])) ++i;
                    row = input.substr(digits, i - digits);
                }
                if (token.empty() || !is_alpha(token[0]) || row.empty()) return false;
                unsigned value = 0;
                for (char digit : row) {
                    if (!is_digit(digit)) return false;
                    value = value * 10 + unsigned(digit - '0');
                    if (value > MaxRows) return false;
                }
                if (!value) return false;
                reference = true;
            }
        } else {
            if (c != ' ') reference = false;
            if (c == '(' && ++nesting > MaxNesting) return false;
            if (c == ')' && nesting) --nesting;
            if (std::strchr(" +-*/^&%=<>:,()", c) == nullptr) return false;
            ++i;
        }
    }
    return true;
}

void validate(const Record& r) {
    if (!valid(r.cell) || unsigned(r.format) >= FormatCount || r.input.size() > MaxInput)
        throw std::runtime_error("Cell, format or input exceeds limits");
    if (!ascii_text(r.input)) throw std::runtime_error("ASCII text only in version 0.1.0");
    if (!r.input.empty() && r.input.front() == '=' && !allowed_formula(r.input))
        throw std::runtime_error("Use A1:Z256 and supported functions; nesting max 12");
}

void set_engine(Sheet& sheet, const Record& r) {
    if (r.input.empty()) return;
    const char* text = r.input.c_str();
    if (text[0] == '=') {
        sheet.setFormulaCell(point(r.cell), String(text + 1));
    } else if (text[0] == '\'') {
        sheet.setValueCell(point(r.cell), String(text + 1));
    } else {
        // Spreader's own text-to-number rule: optional sign, decimal digits,
        // fraction, exponent and surrounding spaces. Hex, inf and nan stay text.
        String value(text);
        if (auto number = Spreader::coerceTo<Spreader::Number>(value)) sheet.setValueCell(point(r.cell), *number);
        else sheet.setValueCell(point(r.cell), value);
    }
}

std::string cell_source(const Sheet& sheet, Cell c) {
    if (auto formula = sheet.getFormulaInfo(point(c))) return ascii(formula->text, "=");
    if (sheet.isSpillCell(point(c))) return {};  // Persist the owning formula only.
    auto value = sheet.getValue(point(c));
    return applyVisitor(
        [](const auto& v) -> std::string {
            using T = std::decay_t<decltype(v)>;
            if constexpr (std::is_same_v<T, Spreader::Scalar::Blank>) return {};
            else if constexpr (std::is_same_v<T, String>) return ascii(v, "'");
            else if constexpr (std::is_same_v<T, Spreader::Number>) return ascii(v.toString());
            else if constexpr (std::is_same_v<T, bool>) return v ? "=TRUE" : "=FALSE";
            else return ascii(toString(v), "'");
        },
        value);
}

// Refuses an edit of part of a calculated result range unless the owning
// formula cell is itself inside the edited area.
void require_complete_results(const Sheet& sheet, const std::vector<Record>& sources, Area area) {
    for (const auto& record : sources) {
        if (contains(area, record.cell) || record.input.empty() || record.input.front() != '=') continue;
        auto formula = sheet.getFormulaInfo(point(record.cell));
        if (!formula || formula->extent == Spreader::Size{1, 1}) continue;
        if (overlaps(area, area_at(record.cell, formula->extent.width, formula->extent.height)))
            throw std::runtime_error("Include the formula cell for this result range");
    }
}

void require_bounds(const Sheet& sheet) {
    if (sheet.size().width > MaxCols || sheet.size().height > MaxRows || sheet.nonNullCellCount() > MaxCells)
        throw std::runtime_error("Calculated output exceeds worksheet limits");
}

struct DemoCell {
    uint16_t row;
    uint8_t col;
    Format format;
    const char* input;
};
constexpr DemoCell DemoCells[] = {
    {0, 0, Format::General, "Item"},     {0, 1, Format::General, "Qty"},
    {0, 2, Format::General, "Price"},    {0, 3, Format::General, "Total"},
    {1, 0, Format::General, "Bolts"},    {1, 1, Format::General, "3"},
    {1, 2, Format::Fixed2, "2.5"},       {1, 3, Format::Fixed2, "=B2*C2"},
    {2, 0, Format::General, "Washers"},  {2, 1, Format::General, "4"},
    {2, 2, Format::Fixed2, "0.75"},      {2, 3, Format::Fixed2, "=B3*C3"},
    {3, 0, Format::General, "Brackets"}, {3, 1, Format::General, "2"},
    {3, 2, Format::Fixed2, "4"},         {3, 3, Format::Fixed2, "=B4*C4"},
    {5, 0, Format::General, "TOTAL"},    {5, 3, Format::Fixed2, "=SUM(D2:D4)"},
};
}  // namespace

bool acceptable(Cell cell, Format format, std::string_view input) noexcept {
    return valid(cell) && unsigned(format) < FormatCount && input.size() <= MaxInput && ascii_text(input) &&
           (input.empty() || input.front() != '=' || allowed_formula(input));
}

struct Workbook::Impl {
    Sheet sheet;
    std::vector<Record> sources;

    explicit Impl(std::vector<Record> data) : sources(std::move(data)) {
        if (sources.size() > MaxCells) throw std::runtime_error("Limit: 256 populated cells");
        std::sort(sources.begin(), sources.end(), [](const Record& a, const Record& b) {
            return unsigned(a.cell.row) * MaxCols + a.cell.col < unsigned(b.cell.row) * MaxCols + b.cell.col;
        });
        sheet.suspendRecalc();
        for (size_t i = 0; i < sources.size(); ++i) {
            const auto& r = sources[i];
            validate(r);
            if (i && sources[i - 1].cell == r.cell) throw std::runtime_error("Duplicate cell in workbook");
            set_engine(sheet, r);
        }
        sheet.resumeRecalc();
        require_bounds(sheet);
    }
};

Area Area::between(Cell a, Cell b) {
    return {{std::min(a.row, b.row), std::min(a.col, b.col)}, {std::max(a.row, b.row), std::max(a.col, b.col)}};
}

std::string address(Cell c) { return std::string(1, char('A' + c.col)) + std::to_string(c.row + 1); }

bool parse_address(std::string_view value, Cell& cell) {
    if (value.size() < 2 || value.size() > 4) return false;
    const char col = to_upper(value[0]);
    if (col < 'A' || col > 'Z') return false;
    unsigned row = 0;
    for (char digit : value.substr(1)) {
        if (!is_digit(digit)) return false;
        row = row * 10 + unsigned(digit - '0');
    }
    if (!row || row > MaxRows) return false;
    cell = {uint16_t(row - 1), uint8_t(col - 'A')};
    return true;
}

Workbook::Workbook() : impl_(std::make_unique<Impl>(std::vector<Record>{})) {}
Workbook::~Workbook() = default;

bool Workbook::fail(const char* message, bool memory_failure) {
    memory_failure_ = memory_failure;
    TextWriter(error_).text(message);
    return false;
}

// Translates the exception in flight into the error text (one handler per
// operation instead of a pair of typed catch clauses at every call site).
bool Workbook::fail_current(const char* memory_message) {
    try {
        throw;
    } catch (const std::bad_alloc&) {
        return fail(memory_message, true);
    } catch (const std::exception& e) {
        return fail(e.what());
    }
}

size_t Workbook::history_bytes() const {
    size_t bytes = 0;
    for (size_t i = 0; i < history_size_; ++i) bytes += source_bytes(history_[i].sources);
    return bytes;
}

void Workbook::clear_history() noexcept {
    for (auto& entry : history_) entry = HistoryEntry{};
    history_size_ = history_cursor_ = 0;
}

void Workbook::evict_oldest() noexcept {
    for (size_t i = 1; i < history_size_; ++i) history_[i - 1] = std::move(history_[i]);
    history_[--history_size_] = HistoryEntry{};
    --history_cursor_;
}

bool Workbook::publish(std::unique_ptr<Impl> candidate, bool reset_history) {
    if (!reset_history && candidate->sources == impl_->sources) {
        error_[0] = 0;
        return true;
    }
    const size_t cost = source_bytes(impl_->sources);
    if (source_bytes(candidate->sources) > HistoryBudget || (!reset_history && cost > HistoryBudget))
        return fail("Edit exceeds undo memory budget; worksheet unchanged");
    // Everything that can allocate or calculate has succeeded. From here on,
    // source vectors and revisions move without allocation; failure cannot
    // discard a redo branch or evict an undo entry before the edit succeeds.
    if (reset_history) {
        clear_history();
    } else {
        while (history_size_ > history_cursor_) history_[--history_size_] = HistoryEntry{};
        while (history_size_ && (history_size_ == HistorySteps || history_bytes() + cost > HistoryBudget))
            evict_oldest();
        auto& entry = history_[history_size_++];
        entry.sources.swap(impl_->sources);
        entry.revision = revision_;
        history_cursor_ = history_size_;
    }
    impl_.swap(candidate);
    revision_ = ++next_revision_;
    error_[0] = 0;
    ++generation_;
    return true;
}

bool Workbook::commit(std::vector<Record> data, bool reset_history) {
    if (!reset_history && data == impl_->sources) {
        error_[0] = 0;
        return true;
    }
    return publish(std::make_unique<Impl>(std::move(data)), reset_history);
}

bool Workbook::restore_history(bool forward) {
    try {
        if (forward ? history_cursor_ == history_size_ : history_cursor_ == 0)
            return fail(forward ? "Nothing to redo" : "Nothing to undo");
        size_t index = forward ? history_cursor_ : history_cursor_ - 1;
        auto candidate = std::make_unique<Impl>(history_[index].sources);
        const size_t cost = source_bytes(impl_->sources);
        if (cost > HistoryBudget) return fail("Undo/redo exceeds history budget; worksheet unchanged");
        // Retain the immediate opposite action even if a larger current state
        // needs space: evict distant history only after reconstruction succeeds.
        while (history_bytes() - source_bytes(history_[index].sources) + cost > HistoryBudget) {
            if (index) {
                evict_oldest();
                --index;
            } else {
                history_[--history_size_] = HistoryEntry{};
            }
        }
        auto& entry = history_[index];
        entry.sources.swap(impl_->sources);
        std::swap(revision_, entry.revision);
        impl_.swap(candidate);
        if (forward) ++history_cursor_;
        else --history_cursor_;
        ++generation_;
        error_[0] = 0;
        return true;
    } catch (...) {
        return fail_current("Memory full; history and worksheet unchanged");
    }
}

bool Workbook::undo() { return restore_history(false); }
bool Workbook::redo() { return restore_history(true); }

bool Workbook::replace(const std::vector<Record>& data) {
    try {
        return commit(data, true);
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

bool Workbook::set(Cell cell, const std::string& input) {
    try {
        if (!valid(cell)) return fail("Cell outside A1:Z256");
        if (impl_->sheet.isSpillCell(point(cell))) return fail("Edit the formula at the start of this result range");
        if (source(cell) == input) {
            error_[0] = 0;
            return true;
        }
        auto data = impl_->sources;
        auto it = std::find_if(data.begin(), data.end(), [cell](const Record& r) { return r.cell == cell; });
        if (it != data.end()) {
            if (input.empty()) data.erase(it);
            else it->input = input;
        } else if (!input.empty()) {
            data.push_back({cell, Format::General, input});
        }
        return commit(std::move(data));
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

bool Workbook::clear(Area area) {
    try {
        if (!valid(area)) return fail("Range outside A1:Z256 or reversed");
        require_complete_results(impl_->sheet, impl_->sources, area);
        auto data = impl_->sources;
        std::erase_if(data, [area](const Record& r) { return contains(area, r.cell); });
        return commit(std::move(data));
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

bool Workbook::set_format(Area area, Format f) {
    try {
        if (!valid(area) || unsigned(f) >= FormatCount) return fail("Invalid range or format");
        auto data = impl_->sources;
        for (auto& r : data)
            if (contains(area, r.cell)) r.format = f;
        return commit(std::move(data));
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

// Copy, fill, insert and delete run on a candidate Spreader sheet so that the
// engine rewrites references; the source records are then rebuilt from it.
bool Workbook::structural(Area area, Cell destination, Transform transform) {
    try {
        if (!valid(area) || !valid(destination)) return fail("Range outside A1:Z256 or reversed");
        const bool copying = transform == Transform::Copy || transform == Transform::FillDown;
        if (copying) require_complete_results(impl_->sheet, impl_->sources, area);
        auto candidate = std::make_unique<Impl>(impl_->sources);
        auto& sheet = candidate->sheet;
        const unsigned columns = width(area), rows = height(area);
        switch (transform) {
        case Transform::Copy:
            if (destination.col + columns > MaxCols || destination.row + rows > MaxRows)
                return fail("Paste exceeds A1:Z256");
            require_complete_results(impl_->sheet, impl_->sources, area_at(destination, columns, rows));
            sheet.copyCells({point(area.first), {columns, rows}}, point(destination));
            break;
        case Transform::FillDown:
            for (unsigned col = area.first.col; col <= area.last.col; ++col) {
                const Cell top{area.first.row, uint8_t(col)};
                sheet.copyCell(point(top), {point(top), {1, rows}});
            }
            break;
        case Transform::InsertRow:
            for (const auto& r : impl_->sources)
                if (r.cell.row == MaxRows - 1) return fail("Last row occupied; insert would lose data");
            sheet.insertRows(destination.row, 1);
            break;
        case Transform::DeleteRow:
            sheet.deleteRows(destination.row, 1);
            break;
        }
        if (sheet.size().width > MaxCols || sheet.size().height > MaxRows || sheet.nonNullCellCount() > MaxCells)
            return fail("Edit exceeds worksheet limits");
        // Every populated cell lies inside the grid's used size, so only that
        // rectangle is scanned rather than all of A1:Z256.
        const unsigned used_rows = sheet.size().height, used_cols = sheet.size().width;
        std::vector<Record> data;
        for (unsigned row = 0; row < used_rows; ++row) {
            for (unsigned col = 0; col < used_cols; ++col) {
                const Cell c{uint16_t(row), uint8_t(col)};
                auto source = cell_source(sheet, c);
                if (source.empty()) continue;
                // The cell's format comes from the source cell it was moved or copied from.
                Cell origin = c;
                if (transform == Transform::FillDown && contains(area, c)) {
                    origin.row = area.first.row;
                } else if (transform == Transform::InsertRow && row >= destination.row) {
                    if (row == destination.row) continue;
                    --origin.row;
                } else if (transform == Transform::DeleteRow && row >= destination.row) {
                    ++origin.row;
                } else if (transform == Transform::Copy && contains(area_at(destination, columns, rows), c)) {
                    origin = {uint16_t(area.first.row + row - destination.row),
                              uint8_t(area.first.col + col - destination.col)};
                }
                // A structural edit may deliberately create #REF!; the rebuilt
                // formula must remain editable and reloadable, so validation accepts it.
                data.push_back({c, format(origin), std::move(source)});
            }
        }
        candidate->sources = std::move(data);
        for (const auto& r : candidate->sources) validate(r);
        return publish(std::move(candidate));
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

bool Workbook::copy(Area area, Cell destination) { return structural(area, destination, Transform::Copy); }
bool Workbook::fill_down(Area area) { return structural(area, area.first, Transform::FillDown); }

bool Workbook::insert_row(unsigned row) {
    if (row >= MaxRows) return fail("Row outside limits");
    return structural({}, {uint16_t(row), 0}, Transform::InsertRow);
}

bool Workbook::erase_row(unsigned row) {
    if (row >= MaxRows) return fail("Row outside limits");
    return structural({}, {uint16_t(row), 0}, Transform::DeleteRow);
}

bool Workbook::capture(Area area, std::vector<Record>& captured) {
    try {
        if (!valid(area)) return fail("Range outside A1:Z256 or reversed");
        require_complete_results(impl_->sheet, impl_->sources, area);
        std::vector<Record> candidate;
        for (const auto& record : impl_->sources)
            if (contains(area, record.cell)) candidate.push_back(record);
        captured.swap(candidate);
        error_[0] = 0;
        return true;
    } catch (...) {
        return fail_current("Memory full; previous clipboard retained");
    }
}

bool Workbook::paste(const std::vector<Record>& captured, Area area, Cell destination) {
    try {
        if (!valid(area)) return fail("Range outside A1:Z256 or reversed");
        const unsigned columns = width(area), rows = height(area);
        if (!valid(destination) || destination.col + columns > MaxCols || destination.row + rows > MaxRows)
            return fail("Paste exceeds A1:Z256");
        const Area target = area_at(destination, columns, rows);
        require_complete_results(impl_->sheet, impl_->sources, target);
        Impl clipboard(captured);
        require_complete_results(clipboard.sheet, clipboard.sources, area);
        clipboard.sheet.copyCells({point(area.first), {columns, rows}}, point(destination));
        auto data = impl_->sources;
        std::erase_if(data, [target](const Record& r) { return contains(target, r.cell); });
        for (unsigned y = 0; y < rows; ++y) {
            for (unsigned x = 0; x < columns; ++x) {
                const Cell cell{uint16_t(destination.row + y), uint8_t(destination.col + x)};
                auto source = cell_source(clipboard.sheet, cell);
                if (source.empty()) continue;
                const Cell origin{uint16_t(area.first.row + y), uint8_t(area.first.col + x)};
                Format fmt = Format::General;
                for (const auto& r : captured)
                    if (r.cell == origin) fmt = r.format;
                data.push_back({cell, fmt, std::move(source)});
            }
        }
        return commit(std::move(data));
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}

const Record* Workbook::find(Cell c) const {
    for (const auto& r : impl_->sources)
        if (r.cell == c) return &r;
    return nullptr;
}

std::string Workbook::input(Cell c) const { return std::string(source(c)); }

std::string_view Workbook::source(Cell c) const {
    const auto* r = find(c);
    return r ? std::string_view(r->input) : std::string_view();
}

Format Workbook::format(Cell c) const {
    const auto* r = find(c);
    return r ? r->format : Format::General;
}

const std::vector<Record>& Workbook::records() const { return impl_->sources; }

bool Workbook::numeric(Cell c) const {
    if (!valid(c)) return false;
    auto v = impl_->sheet.getValue(point(c));
    return get<Spreader::Number>(&v) != nullptr;
}

std::string Workbook::display(Cell c) const {
    try {
        if (!valid(c)) return "#REF!";
        auto value = impl_->sheet.getValue(point(c));
        return applyVisitor(
            [this, c](const auto& v) -> std::string {
                using T = std::decay_t<decltype(v)>;
                if constexpr (std::is_same_v<T, Spreader::Scalar::Blank>) {
                    return {};
                } else if constexpr (std::is_same_v<T, Spreader::Number>) {
                    auto shortest = ascii(v.toString());
                    const auto f = format(c);
                    if (f == Format::Fixed2) return format_fixed2(shortest);
                    if (f == Format::Scientific) return format_scientific(shortest);
                    return shortest;
                } else if constexpr (std::is_same_v<T, String>) {
                    return ascii(v);
                } else if constexpr (std::is_same_v<T, bool>) {
                    return v ? "TRUE" : "FALSE";
                } else {
                    return ascii(toString(v));
                }
            },
            value);
    } catch (const std::bad_alloc&) {
        return "#MEM!";
    }
}

bool Workbook::demo() {
    try {
        std::vector<Record> data;
        data.reserve(std::size(DemoCells));
        for (const auto& cell : DemoCells) data.push_back({{cell.row, cell.col}, cell.format, cell.input});
        return replace(data);
    } catch (...) {
        return fail_current("Memory full; worksheet unchanged");
    }
}
}  // namespace sheets47
