// SPDX-License-Identifier: GPL-3.0-only
// The licence agreement and other legal documents. The game puts a whole document into one field and scrolls it
// by a line with the right stick. Here it is read in parts, and a push of the stick goes to the next or previous one.
#include "reader.h"

#include "paths.h"
#include "text.h"

namespace ija {
namespace {

constexpr uint32_t kOpenMs = 400;        // after title, instructions and button help
constexpr uint32_t kPushMs = 250;        // the game scrolls all the time while the stick is held; a pause means a new push
constexpr uint32_t kHeldMs = 900;        // held: one part after the other
constexpr size_t kPart = 500, kLongest = 900;  // letters
const std::string kWindow = "LegalDocViewer.TextWindow", kDocument = kWindow + ".AgreementText.Text";

std::vector<std::wstring> paragraphs(const std::wstring& raw) {
    std::vector<std::wstring> out;
    std::wstring now;
    const auto end = [&] {
        if (const std::wstring text = clean_text(now); has_word(text)) out.push_back(text);
        now.clear();
    };
    for (size_t i = 0; i < raw.size(); ++i) {
        const bool tag = raw[i] == L'<' && (raw.compare(i + 1, 2, L"br") == 0 || raw.compare(i + 1, 2, L"BR") == 0 || raw.compare(i + 1, 2, L"/p") == 0 || raw.compare(i + 1, 2, L"/P") == 0);
        if (raw[i] == L'\n' || raw[i] == L'\r' || tag) end();
        if (raw[i] != L'\n' && raw[i] != L'\r') now += raw[i];
    }
    end();
    return out;
}

}  // namespace

std::vector<std::wstring> document_parts(const std::wstring& raw) {
    std::vector<std::wstring> out;
    std::wstring part;
    const auto end = [&] { if (!part.empty()) out.push_back(part); part.clear(); };
    for (std::wstring text : paragraphs(raw)) {
        if (!part.empty() && part.size() + text.size() > kLongest) end();
        while (text.size() > kLongest) {  // after a sentence, or else after a word
            size_t cut = text.rfind(L". ", kLongest);
            if (cut == std::wstring::npos || cut < kPart / 2) cut = text.rfind(L' ', kLongest);
            cut = cut == std::wstring::npos || !cut ? kLongest : cut + 1;
            out.push_back(text.substr(0, cut));
            text.erase(0, text.find_first_not_of(L' ', cut));
        }
        part += (part.empty() ? L"" : L" ") + text;
        if (part.size() >= kPart) end();
    }
    end();
    return out;
}

void Reader::document_text(const Movie& m, const std::string& path, const std::wstring& raw, uint32_t now) {
    if (m.name != "ui_s_LegalDocumentViewer" || path != kDocument || raw == document_.raw) return;
    document_ = {};
    document_.raw = raw;
    document_.parts = document_parts(raw);
    document_.due = now;
}

void Reader::document_label(const Movie& m, const std::string& clip, const std::string& label, bool changed, uint32_t now) {
    if (m.name != "ui_s_LegalDocumentViewer" || !changed) return;
    if (clip == "LegalDocViewer" && is_shown_label(label)) { document_.at = 0; document_.due = now; }
    if (clip == kWindow) document_.due = now;
}

void Reader::tick_document(const Movie& m, uint32_t now) {
    if (!document_.due || now - document_.due < kOpenMs) return;
    const auto open = m.labels.find("LegalDocViewer");
    if (open == m.labels.end() || !is_shown_label(open->second)) return;  // loaded before it is opened
    document_.due = 0;
    const auto kind = m.labels.find(kWindow);
    if (kind != m.labels.end() && kind->second == "image") return say(L"This document is shown as a picture, so it cannot be read here.", false);
    if (!document_.parts.empty()) say(document_part(), false);
}

std::wstring Reader::document_part() const {
    const std::wstring place = std::to_wstring(document_.at + 1) + L" of " + std::to_wstring(document_.parts.size());
    return (document_.parts.size() > 1 ? L"Part " + place + L". " : std::wstring()) + document_.parts[document_.at];
}

bool Reader::document_scrolled(const Movie& m, const std::string& method, uint32_t now) {
    const bool down = method == "scrollWindowTextDown";
    if (m.name != "ui_s_LegalDocumentViewer" || (!down && method != "scrollWindowTextUp")) return false;
    const bool pushed = !document_.scrolled || now - document_.scrolled > kPushMs;
    document_.scrolled = now;
    if (document_.parts.empty() || (!pushed && now - document_.moved < kHeldMs)) return true;
    document_.moved = now;
    document_.due = 0;
    if (down ? document_.at + 1 >= document_.parts.size() : !document_.at) {
        if (pushed) say(down ? L"End of the document" : L"Start of the document", true);
        return true;
    }
    down ? ++document_.at : --document_.at;
    say(document_part(), true);
    return true;
}

// Reads on to the end by itself; any other speech stops it.
bool Reader::read_document() {
    for (const auto& [id, m] : movies_) {
        const auto open = m.labels.find("LegalDocViewer");
        if (m.name != "ui_s_LegalDocumentViewer" || open == m.labels.end() || !is_shown_label(open->second) || document_.parts.empty()) continue;
        sink_(document_part(), true);
        for (size_t i = document_.at + 1; i < document_.parts.size(); ++i) sink_(document_.parts[i], false);
        return true;
    }
    return false;
}

}  // namespace ija
