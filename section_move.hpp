#pragma once

#include <algorithm>
#include <cstddef>
#include <string>
#include <vector>

namespace ini_move {

struct Plan {
    // Original header offsets, reused when capturing folds for the whole file.
    std::vector<std::size_t> headers;
    std::size_t first = 0;
    std::size_t middle = 0;
    std::size_t last = 0;
    std::size_t new_middle = 0;
    std::string replacement;
    std::size_t caret = 0;
};

inline std::size_t remap_header(const Plan& plan, std::size_t old_offset) {
    if (old_offset == plan.first) return plan.new_middle;
    if (old_offset == plan.middle) return plan.first;
    return old_offset;
}

inline bool has_utf8_bom(const std::string& text) {
    return text.compare(0, 3, "\xEF\xBB\xBF", 3) == 0;
}

inline bool is_header(const std::string& text, std::size_t first, std::size_t last) {
    std::size_t p = first;
    while (p < last && (text[p] == ' ' || text[p] == '\t')) ++p;
    if (p == last || text[p++] != '[') return false;
    const auto name_start = p;
    while (p < last && text[p] != ']') ++p;
    if (p == last || p == name_start) return false;
    ++p;
    while (p < last && (text[p] == ' ' || text[p] == '\t')) ++p;
    return p == last || text[p] == ';' || text[p] == '#';
}

inline std::vector<std::size_t> section_starts(const std::string& text) {
    std::vector<std::size_t> starts;
    std::size_t line_start = 0;
    while (line_start < text.size()) {
        auto line_end = text.find_first_of("\r\n", line_start);
        if (line_end == std::string::npos) line_end = text.size();
        auto header_start = line_start;
        if (line_start == 0 && has_utf8_bom(text)) {
            header_start = 3; // A UTF-8 BOM must remain at the file start.
        }
        if (is_header(text, header_start, line_end)) starts.push_back(header_start);
        if (line_end == text.size()) break;
        line_start = line_end + (text[line_end] == '\r' &&
                line_end + 1 < text.size() && text[line_end + 1] == '\n' ? 2 : 1);
    }
    return starts;
}

// Returns one adjacent swap in UTF-8 byte offsets. It never reparses or rewrites
// Key/Value lines, so comments, spacing, and mixed line endings remain intact.
inline bool plan_move(const std::string& text, std::size_t caret,
                      int direction, Plan& plan, std::string& error) {
    error.clear();
    if (caret > text.size() || (direction != -1 && direction != 1)) {
        error = "光标位置或移动方向无效";
        return false;
    }
    if (text.find('\0') != std::string::npos) {
        error = "文档包含 NUL 字节，已取消移动";
        return false;
    }
    plan.headers = section_starts(text);
    const auto& starts = plan.headers;
    // Home on the first header can be byte zero if the editor keeps a BOM.
    if (caret == 0 && has_utf8_bom(text)) caret = 3;
    const auto upper = std::upper_bound(starts.begin(), starts.end(), caret);
    if (upper == starts.begin()) {
        error = "请将光标放在 Section 标题或段内";
        return false;
    }
    const auto current = static_cast<std::size_t>(upper - starts.begin() - 1);
    if (direction < 0 && current == 0) {
        error = "已是第一个 Section，无法上移";
        return false;
    }
    if (direction > 0 && current + 1 == starts.size()) {
        error = "已是最后一个 Section，无法下移";
        return false;
    }

    const auto left_index = direction < 0 ? current - 1 : current;
    const auto first = starts[left_index];
    const auto middle = starts[left_index + 1];
    const auto last = left_index + 2 < starts.size() ? starts[left_index + 2] : text.size();

    // With no newline at EOF, keep the entire run of line breaks between
    // Sections. Transferring just one would leave a newline at the new EOF
    // if the first block ended with empty lines.
    auto left_end = middle;
    if (text[last - 1] != '\r' && text[last - 1] != '\n') {
        while (left_end > first &&
               (text[left_end - 1] == '\r' || text[left_end - 1] == '\n')) {
            --left_end;
        }
    }

    plan.first = first;
    plan.middle = middle;
    plan.last = last;
    plan.replacement.clear();
    plan.replacement.reserve(last - first);
    plan.replacement.append(text, middle, last - middle);
    plan.replacement.append(text, left_end, middle - left_end);
    plan.new_middle = first + plan.replacement.size();
    plan.replacement.append(text, first, left_end - first);
    plan.caret = direction < 0
        ? first + (caret - middle)
        : plan.new_middle + std::min(caret - first, left_end - first);
    // An EOF caret after a trailing newline would land on the next Section's
    // header after an upward swap. Keep it before that newline instead.
    if (direction < 0 && caret == text.size() && !text.empty() &&
        (text.back() == '\r' || text.back() == '\n')) {
        const std::size_t eol_size = text.size() >= 2 &&
            text.compare(text.size() - 2, 2, "\r\n") == 0 ? 2 : 1;
        plan.caret -= eol_size;
    }
    return true;
}

} // namespace ini_move
