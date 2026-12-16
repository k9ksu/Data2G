#include "tnc/tnc.hpp"

#include <cctype>
#include <string>
#include <string_view>
#include <vector>

namespace data2g::tnc {

namespace {

// tnc.py's _words: a SETHARDWARE text payload's words, split on NUL/HT/LF/CR/space only, upper-cased
std::vector<std::string> words_of(std::span<const std::uint8_t> payload) {
    std::vector<std::string> words;
    std::string w;
    for (const std::uint8_t b : payload) {
        if (b == 0x00 || b == 0x09 || b == 0x0A || b == 0x0D || b == 0x20) {
            if (!w.empty()) words.push_back(w), w.clear();
        } else {
            w += static_cast<char>(std::toupper(b));
        }
    }
    if (!w.empty()) words.push_back(w);
    return words;
}

// bytes.fromhex for upper-cased words without spaces: nullopt for odd or non-hex digits
std::optional<Bytes> from_hex(const std::string& s) {
    if (s.size() % 2) return std::nullopt;
    auto nib = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    Bytes out;
    for (std::size_t i = 0; i < s.size(); i += 2) {
        const int hi = nib(s[i]), lo = nib(s[i + 1]);
        if (hi < 0 || lo < 0) return std::nullopt;
        out.push_back(static_cast<std::uint8_t>(hi << 4 | lo));
    }
    return out;
}

// tnc.py's _on_off: "`word` ON" / "`word` OFF" -> true / false; nullopt for anything else
std::optional<bool> on_off(std::span<const std::uint8_t> payload, std::string_view word) {
    // the payload splits on NUL/HT/LF/CR/space only, so the 0x1c-0x1f file separators poison a token instead of separating it
    std::vector<std::string> words;
    std::string w;
    for (const std::uint8_t b : payload) {
        if (b == 0x00 || b == 0x09 || b == 0x0A || b == 0x0D || b == 0x20) {
            if (!w.empty()) words.push_back(w), w.clear();
        } else {
            w += static_cast<char>(std::toupper(b));
        }
    }
    if (!w.empty()) words.push_back(w);
    if (words.size() != 2 || words[0] != word) return std::nullopt;
    if (words[1] == "ON") return true;
    if (words[1] == "OFF") return false;
    return std::nullopt;
}

}  // namespace

std::optional<bool> refs_command(std::span<const std::uint8_t> payload) { return on_off(payload, "REFS"); }

std::optional<bool> rxmode_command(std::span<const std::uint8_t> payload) { return on_off(payload, "RXMODE"); }

std::optional<bool> appdata_command(std::span<const std::uint8_t> payload) { return on_off(payload, "APPDATA"); }

std::optional<bool> rxfrom_command(std::span<const std::uint8_t> payload) { return on_off(payload, "RXFROM"); }

std::optional<AppCommand> app_command(std::span<const std::uint8_t> payload) {
    const auto w = words_of(payload);
    if (w == std::vector<std::string>{"APP", "CLEAR"}) return AppCommand{KISS_APP_CLEAR, std::nullopt, {}};
    if (w.empty() || (w[0] != "APP" && w[0] != "FILL")) return std::nullopt;
    int kind = w[0] == "FILL" ? KISS_FILL : KISS_APP;
    std::size_t i = 1;
    if (kind == KISS_APP && i < w.size() && w[i] == "FILL") kind = KISS_APP_FILL, ++i;
    std::optional<Bytes> tag;
    if (i < w.size() && w[i] == "TAG") {
        if (i + 1 >= w.size() || w[i + 1].size() != 4) return std::nullopt;
        tag = from_hex(w[i + 1]);
        if (!tag) return std::nullopt;
        i += 2;
    }
    if (i + 1 != w.size()) return std::nullopt;
    auto data = from_hex(w[i]);
    if (!data || data->empty() || data->size() > (kind == KISS_FILL ? KISS_FILL_MAX : KISS_APP_MAX)) return std::nullopt;
    return AppCommand{kind, tag, std::move(*data)};
}

Bytes kiss_encode(std::span<const std::uint8_t> data, int port, int cmd) {
    Bytes out{FEND};
    for (int i = -1; i < static_cast<int>(data.size()); ++i) {
        const std::uint8_t b = i < 0 ? static_cast<std::uint8_t>(port << 4 | cmd) : data[static_cast<std::size_t>(i)];
        if (b == FESC) out.insert(out.end(), {FESC, TFESC});
        else if (b == FEND) out.insert(out.end(), {FESC, TFEND});
        else out.push_back(b);
    }
    out.push_back(FEND);
    return out;
}

std::vector<std::pair<int, Bytes>> KissDecoder::feed(std::span<const std::uint8_t> data) {
    std::vector<std::pair<int, Bytes>> out;
    for (const std::uint8_t b : data) {
        if (b == FEND) {
            if (!buf_.empty() && !skip_) out.emplace_back(buf_[0], Bytes(buf_.begin() + 1, buf_.end()));
            buf_.clear();
            esc_ = skip_ = false;
        } else if (skip_) {
        } else if (buf_.size() >= KISS_MAX_FRAME) {  // no FEND in sight
            buf_.clear();
            skip_ = true;
        } else if (esc_) {
            buf_.push_back(b == TFEND ? FEND : b == TFESC ? FESC : b);
            esc_ = false;
        } else if (b == FESC) {
            esc_ = true;
        } else {
            buf_.push_back(b);
        }
    }
    return out;
}

}  // namespace data2g::tnc
