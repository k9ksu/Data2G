// data2g/tnc.py's KISS byte codec: frames to and from a KISS client's byte
// stream. The TCP server is the app's (app/tcp_servers.hpp); what the
// frames carry over the air is kisslink/.
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <utility>
#include <vector>

namespace data2g::tnc {

using Bytes = std::vector<std::uint8_t>;

inline constexpr std::uint8_t FEND = 0xC0, FESC = 0xDB, TFEND = 0xDC, TFESC = 0xDD;
inline constexpr std::size_t KISS_MAX_FRAME = 1u << 16;  // a longer frame is junk (a client that never sends FEND)

inline constexpr int KISS_DATA = 0x00, KISS_ACKMODE = 0x0C;  // KISS commands (low nibble; the port is the high one)
inline constexpr int KISS_SETHARDWARE = 0x06;
// Data2G's extensions ride SETHARDWARE with a subcommand byte first (docs/broadcast.md §5;
// 0x20-0x7E is the text range, MODE, REFS and RXMODE): REF, host to app, a heard burst's
// reference; RXMODE, host to app, the mode of the burst whose frames follow.
inline constexpr std::uint8_t KISS_SUB_REF = 0x11;
inline constexpr std::uint8_t KISS_SUB_RXMODE = 0x12;
// APP, host to app: a heard burst's app bytes (T_APP) on its group's port (docs/broadcast.md §3a)
inline constexpr std::uint8_t KISS_SUB_APP = 0x13;
// RXFROM, host to app: "RXFROM [call]", the sender of the burst whose frames follow, on its group's port (§5)
inline constexpr std::uint8_t KISS_SUB_RXFROM = 0x14;
// app_command's kinds, as kisslink's queue kinds (APP, APP_FILL, FILL), and APP CLEAR
inline constexpr int KISS_APP = 16, KISS_APP_FILL = 17, KISS_FILL = 18, KISS_APP_CLEAR = 19;
inline constexpr std::size_t KISS_APP_MAX = 255, KISS_FILL_MAX = 256;  // app item bytes; a filler is a frame

// tnc.py's is_data: command 0, or VARA's 1 and 2 (TXDELAY and P carry one byte; issue #283)
inline bool kiss_is_data(int cmd, std::size_t payload_size) {
    return (cmd & 0x0F) == KISS_DATA || (((cmd & 0x0F) == 1 || (cmd & 0x0F) == 2) && payload_size > 1);
}

// tnc.refs_command: SETHARDWARE "REFS ON" / "REFS OFF" -> true / false; nullopt for anything else.
// The payload splits on NUL/HT/LF/CR/space only; tokens upper-cased; exactly two count.
std::optional<bool> refs_command(std::span<const std::uint8_t> payload);
// tnc.rxmode_command: the same for "RXMODE ON" / "RXMODE OFF" (docs/broadcast.md §5).
std::optional<bool> rxmode_command(std::span<const std::uint8_t> payload);
// tnc.appdata_command: the same for "APPDATA ON" / "APPDATA OFF" (docs/broadcast.md §3a).
std::optional<bool> appdata_command(std::span<const std::uint8_t> payload);
// tnc.rxfrom_command: the same for "RXFROM ON" / "RXFROM OFF" (docs/broadcast.md §5).
std::optional<bool> rxfrom_command(std::span<const std::uint8_t> payload);
struct AppCommand {
    int kind;                 // KISS_APP, KISS_APP_FILL, KISS_FILL or KISS_APP_CLEAR
    std::optional<Bytes> tag;  // TAG tttt: 2 bytes, acked as ACKMODE's
    Bytes data;
    bool operator==(const AppCommand&) const = default;
};
// tnc.app_command: SETHARDWARE "APP [FILL] [TAG tttt] hex", "FILL [TAG tttt] hex" or "APP CLEAR";
// nullopt for anything else, odd or non-hex digits, or an item empty or too long.
std::optional<AppCommand> app_command(std::span<const std::uint8_t> payload);
// A KISS frame: a data frame (command 0) for `data` on `port` by default.
Bytes kiss_encode(std::span<const std::uint8_t> data, int port = 0, int cmd = KISS_DATA);

// Bytes in, whole frames (command byte, data) out, across reads.
class KissDecoder {
public:
    std::vector<std::pair<int, Bytes>> feed(std::span<const std::uint8_t> data);

private:
    Bytes buf_;
    bool esc_ = false, skip_ = false;  // skip_: over-long frame, discarding to the next FEND
};

}  // namespace data2g::tnc
