// These tests must still run in builds that define NDEBUG.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include <cassert>
#include "section_move.hpp"
#include <string>

static std::string apply_move(const std::string& text, const ini_move::Plan& plan) {
    assert(plan.replacement.size() == plan.last - plan.first);
    return text.substr(0, plan.first) + plan.replacement + text.substr(plan.last);
}

static std::string move(const std::string& text, std::size_t caret, int direction) {
    ini_move::Plan plan;
    std::string error;
    assert(ini_move::plan_move(text, caret, direction, plan, error));
    return apply_move(text, plan);
}

static void check_final_swap(const std::string& separator) {
    const std::string prefix = "\xEF\xBB\xBF[P]\n";
    const std::string left = "[A]\n; note\nx=1";
    const std::string right = "[B]\r\ny=22";
    const auto original = prefix + left + separator + right;
    const auto expected = prefix + right + separator + left;
    for (const int direction : {-1, 1}) {
        // Move up from EOF, or down from a blank line in the separator.
        const std::size_t first_eol_size = separator.compare(0, 2, "\r\n") == 0 ? 2 : 1;
        const auto caret = direction < 0 ? original.size()
                                         : prefix.size() + left.size() + first_eol_size;
        ini_move::Plan plan;
        std::string error;
        assert(ini_move::plan_move(original, caret, direction, plan, error));
        const auto result = apply_move(original, plan);
        assert(result == expected);
        assert(plan.caret == (direction < 0 ? prefix.size() + right.size() : result.size()));
        for (const auto old_header : ini_move::section_starts(original)) {
            const auto new_header = ini_move::remap_header(plan, old_header);
            assert(original.substr(old_header, 3) == result.substr(new_header, 3));
        }
        assert(move(result, plan.caret, -direction) == original);
    }
}

static void check_boundaries() {
    ini_move::Plan plan;
    std::string error;
    const std::string bom = "\xEF\xBB\xBF";
    const std::string pair = "[A]\n[B]";
    assert(!ini_move::plan_move("", 0, 1, plan, error));
    assert(!ini_move::plan_move(pair, pair.size() + 1, -1, plan, error));
    assert(!ini_move::plan_move(pair, 0, 0, plan, error));
    assert(!ini_move::plan_move("[single]", 1, 1, plan, error));
    assert(!ini_move::plan_move(bom + "; preamble\n" + pair, 0, 1, plan, error));
    assert(!error.empty());
    assert(ini_move::plan_move(bom + pair, 0, 1, plan, error));
    assert(error.empty());
    assert(apply_move(bom + pair, plan) == bom + "[B]\n[A]");
    assert(plan.first == bom.size() && plan.caret == bom.size() + 4);

    const std::string prelude = "; [fake]\n[]\n[bad]suffix\n[missing\nkey=[value]\n";
    const std::string left = "\t[同名] ; note\n键=值\n \t\n";
    const std::string right = "  [同名]\t# note\nother=2\n";
    const auto original = prelude + left + right;
    assert(!ini_move::plan_move(original, prelude.size() - 1, 1, plan, error));
    assert(ini_move::plan_move(original, original.find("值"), 1, plan, error));
    const auto result = apply_move(original, plan);
    assert(result == prelude + right + left && plan.caret == result.find("值"));
    assert(plan.headers.size() == 2);
    assert(ini_move::remap_header(plan, prelude.size()) == prelude.size() + right.size());
    assert(ini_move::remap_header(plan, prelude.size() + left.size()) == prelude.size());
}

// Check every byte position, including separators and EOF. A reverse move
// from the resulting caret must restore the exact original bytes.
static void check_round_trips() {
    for (const std::string first : {"\n", "\r", "\r\n", "\n\n"}) {
        for (const std::string second : {"\n", "\r", "\r\n", "\r\n\n\r"}) {
            for (const std::string end : {"", "\n", "\r", "\r\n", "\n\n"}) {
                const std::string a = "[A]\nx=1" + first;
                const std::string b = "[B]\r\n; comment" + second;
                const auto text = a + b + "[C]" + end;
                for (std::size_t caret = 0; caret <= text.size(); ++caret) {
                    const int index = caret < a.size() ? 0 : caret < a.size() + b.size() ? 1 : 2;
                    for (const int dir : {-1, 1}) {
                        ini_move::Plan plan;
                        std::string error;
                        const bool ok = ini_move::plan_move(text, caret, dir, plan, error);
                        assert(ok == (index + dir >= 0 && index + dir < 3));
                        if (!ok) continue;
                        const auto result = apply_move(text, plan);
                        assert(plan.headers == ini_move::section_starts(text));
                        const auto starts = ini_move::section_starts(result);
                        assert(starts.size() == 3);
                        const auto target = static_cast<std::size_t>(index + dir);
                        assert(result[starts[target] + 1] == 'A' + index);
                        assert(plan.caret >= starts[target] && plan.caret <= result.size());
                        assert(target == 2 || plan.caret < starts[target + 1]);
                        assert(move(result, plan.caret, -dir) == text);
                    }
                }
            }
        }
    }
}

int main() {
    check_boundaries();
    check_round_trips();
    const std::string crlf = "[A]\r\nx=1\r\n[B]\r\ny=2\r\n";
    const std::string exchanged = "[B]\r\ny=2\r\n[A]\r\nx=1\r\n";
    assert(move(crlf, crlf.find("[B]"), -1) == exchanged);
    assert(move(crlf, crlf.find("[A]"), 1) == exchanged);
    assert(move("[A]\r\nx=1\r\n[B]\r\ny=2", 1, 1) ==
           "[B]\r\ny=2\r\n[A]\r\nx=1");
    assert(move("\xEF\xBB\xBF[A]\nx=1\n[B]\ny=2\n", 4, 1) ==
           "\xEF\xBB\xBF[B]\ny=2\n[A]\nx=1\n");
    assert(move("; pre\n[A]\n; note\nx=1\n[B] # c\ny=2\n", 12, 1) ==
           "; pre\n[B] # c\ny=2\n[A]\n; note\nx=1\n");
    assert(move("[中文]\rkey=值\r[B]\rkey=2\r", 1, 1) ==
           "[B]\rkey=2\r[中文]\rkey=值\r");

    ini_move::Plan plan;
    std::string error;
    assert(ini_move::plan_move(crlf, crlf.find("y=2") + 1, -1, plan, error));
    assert(plan.caret == exchanged.find("y=2") + 1);
    assert(ini_move::plan_move(crlf, crlf.find("x=1") + 1, 1, plan, error));
    assert(plan.caret == exchanged.find("x=1") + 1);
    const std::string four = "[A]\r\nx=1\r\n[B]\r\ny=22\r\n[C]\r\nz=333\r\n[D]\r\nw=4444";
    std::string reordered = four;
    for (int step = 0; step < 3; ++step) {
        assert(ini_move::plan_move(reordered, reordered.find("[D]"), -1, plan, error));
        const auto next = apply_move(reordered, plan);
        for (const auto old_header : ini_move::section_starts(reordered)) {
            const auto new_header = ini_move::remap_header(plan, old_header);
            assert(reordered.substr(old_header, 3) == next.substr(new_header, 3));
        }
        reordered = next;
    }
    assert(reordered.find("[D]") == 0);
    assert(!ini_move::plan_move(crlf, 1, -1, plan, error));
    assert(!ini_move::plan_move(crlf, crlf.find("[B]"), 1, plan, error));
    const std::string binary("[A]\n\0[B]\n", 9);
    assert(!ini_move::plan_move(binary, 1, 1, plan, error));

    // A caret at EOF must keep targeting the moved last Section, including
    // when the file ends in a newline. Otherwise the second move undoes the first.
    for (const auto& eol : {std::string("\n"), std::string("\r\n"),
                            std::string("\r")}) {
        const auto blank = eol + eol;
        assert(move("[A]" + blank + "[B]", 0, 1) == "[B]" + blank + "[A]");
        check_final_swap(blank);
        check_final_swap(blank + eol);
        // A file with a final newline still moves blank lines with their Section.
        assert(move("[A]" + blank + "[B]" + eol, 0, 1) == "[B]" + eol + "[A]" + blank);
        for (const bool trailing_eol : {false, true}) {
            const std::string original = "[A]" + eol + "a=1" + eol +
                "[B]" + eol + "b=2" + eol + "[C]" + eol + "c=3" +
                (trailing_eol ? eol : "");
            std::string current = original;
            std::size_t caret = current.size();
            for (int step = 0; step < 2; ++step) {
                assert(ini_move::plan_move(current, caret, -1, plan, error));
                current = apply_move(current, plan);
                caret = plan.caret;
                const auto c_start = current.find("[C]");
                const auto next_header = current.find('[', c_start + 1);
                assert(caret >= c_start && caret < next_header);
            }
            assert(current.find("[C]") == 0);
            assert(current != original);
        }
    }
    check_final_swap("\r\n\n\r");
}
