// SPDX-License-Identifier: GPL-3.0-only
// The movies of a PlayStation disc (psx_movie.h).
#include "psx_movie.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>

namespace mm8 {

namespace {

    constexpr uint32_t kRawSector = 2352;
    constexpr uint32_t kSectorData = 24; // a mode 2 sector's data: after the sync, the header and the subheader
    constexpr uint32_t kPieceHeader = 32;
    constexpr uint32_t kPieceData = 2016;

    uint16_t Le16(const uint8_t *p) {
        return static_cast<uint16_t>(p[0] | (p[1] << 8));
    }
    uint32_t Le32(const uint8_t *p) {
        return static_cast<uint32_t>(p[0]) | (static_cast<uint32_t>(p[1]) << 8) | (static_cast<uint32_t>(p[2]) << 16) |
               (static_cast<uint32_t>(p[3]) << 24);
    }

    std::string Upper(std::string text) {
        for (char &c : text) {
            c = static_cast<char>(toupper(static_cast<unsigned char>(c)));
        }
        return text;
    }

    // --- The run/level code (ISO 11172-2, table B.5c), without the sign bit that follows each ---

    struct Code {
        const char *bits;
        uint8_t run, level;
    };
    constexpr Code kCodes[] = {
        {"11", 0, 1}, {"011", 1, 1}, {"0100", 0, 2}, {"0101", 2, 1}, {"00101", 0, 3}, {"00111", 3, 1}, {"00110", 4, 1},
        {"000110", 1, 2}, {"000111", 5, 1}, {"000101", 6, 1}, {"000100", 7, 1}, {"0000110", 0, 4}, {"0000100", 2, 2},
        {"0000111", 8, 1}, {"0000101", 9, 1}, {"00100110", 0, 5}, {"00100001", 0, 6}, {"00100101", 1, 3}, {"00100100", 3, 2},
        {"00100111", 10, 1}, {"00100011", 11, 1}, {"00100010", 12, 1}, {"00100000", 13, 1}, {"0000001010", 0, 7},
        {"0000001100", 1, 4}, {"0000001011", 2, 3}, {"0000001111", 4, 2}, {"0000001001", 5, 2}, {"0000001110", 14, 1},
        {"0000001101", 15, 1}, {"0000001000", 16, 1}, {"000000011101", 0, 8}, {"000000011000", 0, 9}, {"000000010011", 0, 10},
        {"000000010000", 0, 11}, {"000000011011", 1, 5}, {"000000010100", 2, 4}, {"000000011100", 3, 3}, {"000000010010", 4, 3},
        {"000000011110", 6, 2}, {"000000010101", 7, 2}, {"000000010001", 8, 2}, {"000000011111", 17, 1}, {"000000011010", 18, 1},
        {"000000011001", 19, 1}, {"000000010111", 20, 1}, {"000000010110", 21, 1}, {"0000000011010", 0, 12},
        {"0000000011001", 0, 13}, {"0000000011000", 0, 14}, {"0000000010111", 0, 15}, {"0000000010110", 1, 6},
        {"0000000010101", 1, 7}, {"0000000010100", 2, 5}, {"0000000010011", 3, 4}, {"0000000010010", 5, 3},
        {"0000000010001", 9, 2}, {"0000000010000", 10, 2}, {"0000000011111", 22, 1}, {"0000000011110", 23, 1},
        {"0000000011101", 24, 1}, {"0000000011100", 25, 1}, {"0000000011011", 26, 1}, {"00000000011111", 0, 16},
        {"00000000011110", 0, 17}, {"00000000011101", 0, 18}, {"00000000011100", 0, 19}, {"00000000011011", 0, 20},
        {"00000000011010", 0, 21}, {"00000000011001", 0, 22}, {"00000000011000", 0, 23}, {"00000000010111", 0, 24},
        {"00000000010110", 0, 25}, {"00000000010101", 0, 26}, {"00000000010100", 0, 27}, {"00000000010011", 0, 28},
        {"00000000010010", 0, 29}, {"00000000010001", 0, 30}, {"00000000010000", 0, 31}, {"000000000011000", 0, 32},
        {"000000000010111", 0, 33}, {"000000000010110", 0, 34}, {"000000000010101", 0, 35}, {"000000000010100", 0, 36},
        {"000000000010011", 0, 37}, {"000000000010010", 0, 38}, {"000000000010001", 0, 39}, {"000000000010000", 0, 40},
        {"000000000011111", 1, 8}, {"000000000011110", 1, 9}, {"000000000011101", 1, 10}, {"000000000011100", 1, 11},
        {"000000000011011", 1, 12}, {"000000000011010", 1, 13}, {"000000000011001", 1, 14}, {"0000000000010011", 1, 15},
        {"0000000000010010", 1, 16}, {"0000000000010001", 1, 17}, {"0000000000010000", 1, 18}, {"0000000000010100", 6, 3},
        {"0000000000011010", 11, 2}, {"0000000000011001", 12, 2}, {"0000000000011000", 13, 2}, {"0000000000010111", 14, 2},
        {"0000000000010110", 15, 2}, {"0000000000010101", 16, 2}, {"0000000000011111", 27, 1}, {"0000000000011110", 28, 1},
        {"0000000000011101", 29, 1}, {"0000000000011100", 30, 1}, {"0000000000011011", 31, 1},
    };

    // What the next 16 bits of the stream start with: a code's length (0: none), run and level
    struct Lookup {
        uint8_t length = 0, run = 0, level = 0;
    };
    const std::array<Lookup, 65536> &Codes() {
        static const std::array<Lookup, 65536> *table = [] {
            auto *t = new std::array<Lookup, 65536>();
            for (const Code &code : kCodes) {
                const auto length = static_cast<unsigned>(strlen(code.bits));
                unsigned value = 0;
                for (unsigned i = 0; i < length; i++) {
                    value = (value << 1) | static_cast<unsigned>(code.bits[i] - '0');
                }
                const unsigned first = value << (16 - length), count = 1u << (16 - length);
                for (unsigned i = 0; i < count; i++) {
                    (*t)[first + i] = {static_cast<uint8_t>(length), code.run, code.level};
                }
            }
            return t;
        }();
        return *table;
    }

    // The order a block's values come in, and what each is multiplied by (the PlayStation's table)
    constexpr uint8_t kZigZag[64] = {0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
                                     41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
                                     30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63};
    constexpr uint8_t kQuant[64] = {2,  16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34,
                                    34, 38, 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32,
                                    35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83};

    // The stream: 16-bit words, low byte first, read from each word's top bit
    class Bits {
    public:
        Bits(const uint8_t *data, size_t size)
            : m_data(data), m_bits(size / 2 * 16) {}
        // The next 16 bits (zeros past the end)
        unsigned Peek() const {
            return (Word(m_at >> 4) << 16 | Word((m_at >> 4) + 1)) >> (16 - (m_at & 15)) & 0xFFFF;
        }
        void Skip(unsigned count) {
            m_at += count;
        }
        unsigned Take(unsigned count) {
            const unsigned value = Peek() >> (16 - count);
            m_at += count;
            return value;
        }
        bool Past() const {
            return m_at > m_bits;
        }

    private:
        uint32_t Word(size_t index) const {
            return index * 2 + 1 < m_bits / 8 ? static_cast<uint32_t>(m_data[index * 2] | (m_data[index * 2 + 1] << 8)) : 0;
        }
        const uint8_t *m_data;
        size_t m_bits, m_at = 0;
    };

    int Signed10(unsigned value) {
        return static_cast<int>(value & 0x1FF) - static_cast<int>(value & 0x200);
    }

    // One block: its values from the stream, then the inverse cosine transform. False: not a block.
    bool Block(Bits &bits, int scale, float *out) {
        static const std::array<Lookup, 65536> &codes = Codes();
        static const auto cosines = [] {
            std::array<std::array<float, 8>, 8> c{};
            for (int x = 0; x < 8; x++) {
                for (int u = 0; u < 8; u++) {
                    c[x][u] = static_cast<float>((u == 0 ? std::sqrt(0.5) : 1.0) * 0.5 * std::cos((2 * x + 1) * u * 3.14159265358979323846 / 16));
                }
            }
            return c;
        }();
        float values[64] = {};
        values[0] = static_cast<float>(Signed10(bits.Take(10)) * kQuant[0]);
        bool flat = true;
        for (int at = 0;;) {
            const unsigned next = bits.Peek();
            int run, level;
            if ((next >> 14) == 2) { // "10": the block's end
                bits.Skip(2);
                break;
            }
            if ((next >> 10) == 1) { // "000001": a run and a level written out
                bits.Skip(6);
                run = static_cast<int>(bits.Take(6));
                level = Signed10(bits.Take(10));
            } else {
                const Lookup &code = codes[next];
                if (code.length == 0) {
                    return false;
                }
                bits.Skip(code.length);
                run = code.run;
                level = bits.Take(1) ? -code.level : code.level;
            }
            at += run + 1;
            if (at > 63 || bits.Past()) {
                return false;
            }
            const int value = level * kQuant[kZigZag[at]] * scale;
            values[kZigZag[at]] = static_cast<float>(value >= 0 ? (value + 4) / 8 : -((4 - value) / 8));
            flat = false;
        }
        if (flat) {
            std::fill(out, out + 64, values[0] * 0.125f);
            return true;
        }
        float rows[64];
        for (int v = 0; v < 8; v++) {
            const float *row = values + v * 8;
            for (int x = 0; x < 8; x++) {
                const auto &c = cosines[x];
                rows[v * 8 + x] = c[0] * row[0] + c[1] * row[1] + c[2] * row[2] + c[3] * row[3] + c[4] * row[4] + c[5] * row[5] +
                                  c[6] * row[6] + c[7] * row[7];
            }
        }
        for (int x = 0; x < 8; x++) {
            for (int y = 0; y < 8; y++) {
                const auto &c = cosines[y];
                out[y * 8 + x] = c[0] * rows[x] + c[1] * rows[8 + x] + c[2] * rows[16 + x] + c[3] * rows[24 + x] + c[4] * rows[32 + x] +
                                 c[5] * rows[40 + x] + c[6] * rows[48 + x] + c[7] * rows[56 + x];
            }
        }
        return true;
    }

    uint32_t Byte(float value) {
        return value <= 0.0f ? 0u : value >= 255.0f ? 255u : static_cast<uint32_t>(value + 0.5f);
    }

} // namespace

bool PsxDisc::Decode(const std::vector<uint8_t> &data, int width, int height, std::vector<uint32_t> &pixels) {
    // The frame's header: how much there is, 0x3800, the scale, and which form of the stream (2: this one)
    if (data.size() < 8 || width <= 0 || height <= 0 || width > 640 || height > 480 || Le16(&data[2]) != 0x3800 || Le16(&data[6]) != 2) {
        return false;
    }
    const int scale = Le16(&data[4]);
    Bits bits(data.data() + 8, data.size() - 8);
    const int across = (width + 15) / 16, down = (height + 15) / 16;
    pixels.assign(static_cast<size_t>(width) * height, 0);
    float red[64], blue[64], light[4][64];
    // Macroblocks go down each column, the columns from the left
    for (int mx = 0; mx < across; mx++) {
        for (int my = 0; my < down; my++) {
            if (!Block(bits, scale, red) || !Block(bits, scale, blue) || !Block(bits, scale, light[0]) || !Block(bits, scale, light[1]) ||
                !Block(bits, scale, light[2]) || !Block(bits, scale, light[3]) || bits.Past()) {
                return false;
            }
            for (int y = 0; y < 16; y++) {
                const int py = my * 16 + y;
                if (py >= height) {
                    break;
                }
                for (int x = 0; x < 16; x++) {
                    const int px = mx * 16 + x;
                    if (px >= width) {
                        break;
                    }
                    const float l = light[(y >> 3) * 2 + (x >> 3)][(y & 7) * 8 + (x & 7)] + 128.0f;
                    const float r = red[(y >> 1) * 8 + (x >> 1)], b = blue[(y >> 1) * 8 + (x >> 1)];
                    pixels[static_cast<size_t>(py) * width + px] =
                        Byte(l + 1.402f * r) | (Byte(l - 0.3437f * b - 0.7143f * r) << 8) | (Byte(l + 1.772f * b) << 16);
                }
            }
        }
    }
    return true;
}

bool PsxDisc::Sector(uint32_t number, uint8_t *raw) {
    if (number >= m_sectors) {
        return false;
    }
    m_image.clear();
    if (m_stride == 2048) {
        return false; // (an .iso has no raw sectors: no movies)
    }
    m_image.seekg(static_cast<std::streamoff>(number) * m_stride);
    m_image.read(reinterpret_cast<char *>(raw), kRawSector);
    return m_image.gcount() == kRawSector;
}

bool PsxDisc::Data(uint32_t sector, uint32_t size, std::vector<uint8_t> &out) {
    uint8_t raw[kRawSector];
    out.clear();
    while (out.size() < size) {
        if (m_stride == 2048) { // (an .iso: the data alone)
            if (sector >= m_sectors) {
                return false;
            }
            m_image.clear();
            m_image.seekg(static_cast<std::streamoff>(sector++) * 2048);
            m_image.read(reinterpret_cast<char *>(raw), 2048);
            if (m_image.gcount() != 2048) {
                return false;
            }
            out.insert(out.end(), raw, raw + 2048);
            continue;
        }
        if (!Sector(sector++, raw)) {
            return false;
        }
        out.insert(out.end(), raw + m_data, raw + m_data + 2048);
    }
    out.resize(size);
    return true;
}

bool PsxDisc::Open(const std::filesystem::path &path, const char *system) {
    namespace fs = std::filesystem;
    m_image.close();
    m_files.clear();
    std::error_code error;
    fs::path image(path);
    // A folder: its .cue, or else its largest image (the first track)
    if (fs::is_directory(image, error)) {
        fs::path cue, largest;
        uintmax_t size = 0;
        for (const auto &entry : fs::directory_iterator(image, error)) {
            const std::string extension = Upper(entry.path().extension().string());
            if (extension == ".CUE" && cue.empty()) {
                cue = entry.path();
            } else if ((extension == ".BIN" || extension == ".IMG" || extension == ".MDF" || extension == ".ISO") &&
                       entry.file_size(error) > size) {
                size = entry.file_size(error);
                largest = entry.path();
            }
        }
        image = !cue.empty() ? cue : largest;
    }
    // A .cue: the file of its first track
    if (Upper(image.extension().string()) == ".CUE") {
        std::ifstream cue(image);
        std::string line;
        fs::path first;
        while (std::getline(cue, line)) {
            const size_t file = Upper(line).find("FILE"), open = line.find('"'), close = line.rfind('"');
            if (file != std::string::npos && open != std::string::npos && close > open) {
                first = image.parent_path() / line.substr(open + 1, close - open - 1);
                break;
            }
        }
        image = first;
    }
    // An .mds: its .mdf, which has the sectors
    if (Upper(image.extension().string()) == ".MDS") {
        image.replace_extension(".mdf");
    }
    if (image.empty()) {
        return false;
    }
    m_image.open(image, std::ios::binary);
    if (!m_image) {
        return false;
    }
    // The volume descriptor, in sector 16: of raw sectors (mode 1 or mode 2, with or without a subchannel after
    // each) or of their data alone
    static const uint8_t sync[12] = {0, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0};
    const uintmax_t bytes = fs::file_size(image, error);
    bool found = false;
    for (const uint32_t stride : {2352u, 2448u, 2048u}) {
        m_stride = stride;
        m_sectors = static_cast<uint32_t>(bytes / stride);
        uint8_t raw[kRawSector];
        if (stride != 2048) {
            if (!Sector(16, raw) || memcmp(raw, sync, 12) != 0 || (raw[15] != 1 && raw[15] != 2)) {
                continue;
            }
            m_data = raw[15] == 1 ? 16 : 24;
        } else {
            m_data = 0;
        }
        std::vector<uint8_t> volume;
        if (Data(16, 2048, volume) && memcmp(&volume[1], "CD001", 5) == 0 &&
            memcmp(&volume[8], system, strlen(system)) == 0) {
            found = true;
            break;
        }
    }
    if (!found) {
        m_image.close();
        return false;
    }
    const std::u8string name = image.u8string();
    m_path.assign(name.begin(), name.end());
    return true;
}

bool PsxDisc::Find(const std::string &file, File &found) {
    std::vector<uint8_t> data;
    if (!Data(16, 2048, data)) {
        return false;
    }
    // From the root directory, one name of the path at a time
    uint32_t sector = Le32(&data[156 + 2]), size = Le32(&data[156 + 10]);
    size_t from = 0;
    while (from < file.size()) {
        const size_t slash = file.find('/', from);
        const std::string part = Upper(file.substr(from, slash == std::string::npos ? std::string::npos : slash - from));
        from = slash == std::string::npos ? file.size() : slash + 1;
        if (size > (1u << 20) || !Data(sector, size, data)) {
            return false;
        }
        bool have = false;
        for (size_t at = 0; at + 34 <= data.size();) {
            const size_t length = data[at];
            if (length == 0) { // (records do not cross sectors)
                at = (at / 2048 + 1) * 2048;
                continue;
            }
            if (at + length > data.size() || at + 33u + data[at + 32] > data.size()) {
                return false;
            }
            std::string name(reinterpret_cast<const char *>(&data[at + 33]), data[at + 32]);
            name = Upper(name.substr(0, name.find(';')));
            if (name == part) {
                sector = Le32(&data[at + 2]);
                size = Le32(&data[at + 10]);
                have = true;
                break;
            }
            at += length;
        }
        if (!have) {
            return false;
        }
    }
    found.sector = sector;
    found.sectors = (size + 2047) / 2048;
    found.size = size;
    return true;
}

bool PsxDisc::ReadFile(const std::string &file, std::vector<uint8_t> &data) {
    File found;
    return Find(file, found) && found.size <= (16u << 20) && Data(found.sector, found.size, data);
}

// Gathers a frame's pieces from the sectors `from` to `to` of a file. `past`: a later frame's piece came first.
bool PsxDisc::Pieces(File &file, uint32_t number, uint32_t from, uint32_t to, std::vector<uint8_t> &data, int &width, int &height,
                     bool &past) {
    uint8_t raw[kRawSector];
    uint32_t have = 0, count = 0;
    past = false;
    for (uint32_t s = from; s < to; s++) {
        if (!Sector(file.sector + s, raw)) {
            return false;
        }
        const uint8_t *d = raw + kSectorData;
        if (Le32(d) != 0x80010160) { // (a sector of sound, or of nothing)
            continue;
        }
        const uint32_t frame = Le32(d + 8);
        if (frame != number) {
            if (frame > number) { // (the frame is before `from`, or not all of it is after)
                past = true;
                return false;
            }
            continue;
        }
        const uint32_t piece = Le16(d + 4);
        if (count == 0) {
            count = Le16(d + 6);
            if (count == 0 || count > 64) {
                return false;
            }
            width = Le16(d + 16);
            height = Le16(d + 18);
            data.assign(static_cast<size_t>(count) * kPieceData, 0);
        }
        if (piece < count) {
            memcpy(&data[static_cast<size_t>(piece) * kPieceData], d + kPieceHeader, kPieceData);
            have++;
        }
        if (have == count) {
            file.lastNumber = number;
            file.lastEnd = s + 1;
            return true;
        }
    }
    return false;
}

// A file of the disc, looked up once (no sectors: there is none of that name)
PsxDisc::File &PsxDisc::Known(const std::string &name) {
    auto it = m_files.find(name);
    if (it == m_files.end()) {
        File found;
        if (!Find(name, found)) {
            found = {};
        }
        it = m_files.emplace(name, found).first;
    }
    return it->second;
}

uint32_t PsxDisc::Frames(const std::string &name) {
    if (!IsOpen()) {
        return 0;
    }
    // The greatest number among the pictures' pieces in the file's last sectors
    const File &file = Known(name);
    uint8_t raw[kRawSector];
    uint32_t last = 0;
    for (uint32_t s = file.sectors > 64 ? file.sectors - 64 : 0; s < file.sectors; s++) {
        if (Sector(file.sector + s, raw) && Le32(raw + kSectorData) == 0x80010160) {
            last = std::max(last, Le32(raw + kSectorData + 8));
        }
    }
    return last;
}

bool PsxDisc::Sound(const std::string &name, uint32_t &next, int history[2][2], std::vector<int16_t> &left,
                    std::vector<int16_t> &right) {
    if (!IsOpen()) {
        return false;
    }
    const File &file = Known(name);
    uint8_t raw[kRawSector];
    for (; next < file.sectors; next++) {
        if (!Sector(file.sector + next, raw)) {
            return false;
        }
        // The subheader: its file and channel, what the sector holds (4: sound) and how the sound is coded (bit
        // 0: stereo, 2: half the rate, 4: 8 bits)
        const uint8_t submode = raw[18], coding = raw[19];
        if (!(submode & 0x04) || Le32(raw + kSectorData) == 0x80010160) {
            continue;
        }
        if ((coding & 0x15) != 0x01) {
            return false;
        }
        next++;
        static const int kFilters[4][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}};
        for (int g = 0; g < 18; g++) {
            const uint8_t *group = raw + kSectorData + 128 * g;
            for (int unit = 0; unit < 8; unit++) {
                const uint8_t parameters = group[4 + unit];
                const int shift = (parameters & 15) > 12 ? 9 : parameters & 15, filter = (parameters >> 4) & 3;
                int *h = history[unit & 1];
                std::vector<int16_t> &out = (unit & 1) ? right : left;
                for (int i = 0; i < 28; i++) {
                    int nibble = (group[16 + 4 * i + unit / 2] >> ((unit & 1) * 4)) & 15;
                    nibble = nibble > 7 ? nibble - 16 : nibble;
                    int v = ((nibble * 4096) >> shift) + ((h[0] * kFilters[filter][0] + h[1] * kFilters[filter][1] + 32) >> 6);
                    v = std::clamp(v, -32768, 32767);
                    h[1] = h[0];
                    h[0] = v;
                    out.push_back(static_cast<int16_t>(v));
                }
            }
        }
        return true;
    }
    return false;
}

bool PsxDisc::Frame(const std::string &name, uint32_t number, std::vector<uint32_t> &pixels, int &width, int &height) {
    if (!IsOpen() || number == 0) {
        return false;
    }
    File &file = Known(name);
    if (file.sectors == 0) {
        return false;
    }
    // A frame is about ten sectors (150 a second, 15 frames a second), and frames follow one another: from where
    // the frame before ended, or from a little before where this one should be; further back if that was past it.
    std::vector<uint8_t> data;
    bool past = false;
    uint32_t from = file.lastNumber + 1 == number ? file.lastEnd : (number - 1) * 10 > 40 ? (number - 1) * 10 - 40 : 0;
    for (int tries = 0; tries < 6; tries++) {
        from = std::min(from, file.sectors);
        if (Pieces(file, number, from, std::min(from + 160, file.sectors), data, width, height, past)) {
            return Decode(data, width, height, pixels);
        }
        if (past && from > 0) {
            from = from > 240 ? from - 240 : 0;
        } else if (!past && from + 160 < file.sectors) {
            from += 150;
        } else {
            break;
        }
    }
    return false;
}

} // namespace mm8
