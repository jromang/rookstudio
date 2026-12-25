#pragma once

// A document for a word processor (#221, mockup M34, board 4), made of the same blocks as its pages (publish_doc.hpp):
// a Word file (.docx: Office Open XML in a zip, its styles named so that changing one changes the whole game, its
// diagrams as pictures with their position as their other text); the same content to paste in a document already open,
// as RTF and as HTML; and plain text, without tags or codes, for a message. Nothing is sent.

#include <string>

#include "publish_doc.hpp"

namespace fcg::publish {

[[nodiscard]] std::string docxBytes(const Document& document);
[[nodiscard]] std::string rtfText(const Document& document);
// A fragment with its styles written on it, its pictures inside.
[[nodiscard]] std::string pastedHtml(const Document& document);
// The comments between parentheses, a line a block; no diagram.
[[nodiscard]] std::string plainText(const Document& document);

// A zip of files, each deflated: what a .docx is.
[[nodiscard]] std::string zipBytes(const std::vector<std::pair<std::string, std::string>>& files);

}  // namespace fcg::publish
