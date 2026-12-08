#pragma once

// The assistant's comments in a game's notes (mockups M5, board 3, and M11, board 5): in a slot of their own
// (MoveNotes::assistant), beside the comment the move may have already, the user's, Lichess's analysis or a game's
// annotator's, which they never change (#60). Written as a comment of its own, marked [%rs assistant]; another program
// reads two comments. Corrected by the user, a comment becomes theirs: it joins the move's other comment.

#include <algorithm>
#include <string>
#include <string_view>
#include <vector>

#include <study/comment_langs.hpp>
#include <study/game_tree.hpp>

namespace fcg {

[[nodiscard]] inline bool byAssistant(const MoveNotes& notes) {
    return !notes.assistant.empty() || !notes.assistant_langs.empty();
}

// The assistant's comment corrected into `text`: the user's from then on, after the comment the move had (whose text
// stays as it was), the assistant's slot emptied. Nothing when `text` is still the assistant's. One marked with its
// language (#190) is corrected in it and stays in it: the user's untagged text when it is the interface's language
// (`ui_lang`) and the user's comment has none marked, else the user's text in that language.
inline void correctAssistant(MoveNotes& notes, const std::string& text, const std::string& lang = {},
                             std::string_view ui_lang = {}) {
    if (lang.empty()) {
        if (text == notes.assistant) return;
        notes.assistant.clear();
        if (text.empty()) return;
        if (!notes.after.empty()) notes.after += ' ';
        notes.after += text;
        return;
    }
    auto& langs   = notes.assistant_langs;
    const auto it = std::find_if(langs.begin(), langs.end(), [&](const LangText& l) { return l.lang == lang; });
    if (it != langs.end() && it->text == text) return;
    if (it != langs.end()) langs.erase(it);
    if (text.empty()) return;
    if (study::sameLanguage(lang, ui_lang) && notes.after_langs.empty()) {
        if (!notes.after.empty()) notes.after += ' ';
        notes.after += text;
    } else {
        study::addLangText(notes.after_langs, lang, text);
    }
}

// A comment asked of the assistant: on the move leading to position `ply` of `line`, `fen` the position after it.
struct AssistantTarget {
    int line = -1, ply = 0;
    std::string fen;  // the move is still the game's when it leads there
};

// The assistant's comments put on their moves, `texts[i]` on `targets[i]`: on a move that still leads where it did,
// beside the comment it may have, which stays as it is (#60), unless the assistant has one there already, or the text
// is empty. Marked with `lang`, the language they were written in (#190), when given. Returns the texts put.
std::vector<std::string> placeAssistantComments(GameTree& tree, bool chess960,
                                                const std::vector<AssistantTarget>& targets,
                                                const std::vector<std::string>& texts, const std::string& lang = {});

}  // namespace fcg
