// SPDX-License-Identifier: GPL-3.0-only
// The movies of a PlayStation disc: reads a disc image and decodes single frames of its STR movies; and reads its
// other files, or a Saturn disc's (voices.cpp).
//
// A PlayStation movie is a file whose sectors carry, in turn, pieces of pictures and sound. A picture is
// 16 by 16 dot macroblocks, each six 8 by 8 blocks (two of colour, four of brightness), each block a DC
// value and run/level pairs in MPEG-1's variable-length code, quantised by one scale for the frame; every
// picture stands alone. Written from the formats' public descriptions (the "PlayStation STR" and "MDEC"
// documentation, and ISO 11172-2 for the code table); no code from an emulator or a decoder is used.
//
// Its sound is in sectors of their own among the pictures' (CD-ROM XA's ADPCM): each sector 18 groups of 128 bytes,
// a group 8 units of 28 samples of 4 bits (the left side's and the right's in turn), each unit with its own shift
// and one of four filters that predict a sample from the two before it.
#pragma once

#include <cstdint>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace mm8 {

class PsxDisc {
public:
    // `path`: the disc image's .cue, the .bin of its first track, an .mds or .mdf (Alcohol 120%), an .iso, or a
    // folder that holds them. False when that is not a disc image whose volume names `system` ("PLAYSTATION",
    // or "SEGA SEGASATURN") of raw 2352-byte sectors, 2448-byte ones (with their subchannel, as an .mdf may
    // have them) or 2048-byte ones (an .iso: no movies).
    bool Open(const std::filesystem::path &path, const char *system = "PLAYSTATION");
    bool IsOpen() const {
        return m_image.is_open();
    }
    // The image file that was opened (UTF-8)
    const std::string &Path() const {
        return m_path;
    }

    // One frame of a movie. `file`: its path on the disc ("MOVIE/ROCK8_0.STR"); `number`: the frame's number
    // in the file, from 1. Gives `width` by `height` dots, each 0x00BBGGRR. False: no such file or frame, or
    // data that is not a picture this decodes (then `pixels` is not to be used).
    bool Frame(const std::string &file, uint32_t number, std::vector<uint32_t> &pixels, int &width, int &height);

    // A whole file (of mode 2 form 1 sectors, as all but the movies are), by its path on the disc
    // ("SOUND/PBGM00.PAC"); false: no such file
    bool ReadFile(const std::string &file, std::vector<uint8_t> &data);
    // One sector's 2048 bytes of data, by its number from the start of the track (the system area is 0 to 15)
    bool ReadSector(uint32_t sector, std::vector<uint8_t> &data) {
        return Data(sector, 2048, data);
    }
    // Where a file starts (its first sector's number) and its size in bytes
    bool Locate(const std::string &file, uint32_t &sector, uint32_t &size) {
        File found;
        if (!Find(file, found)) {
            return false;
        }
        sector = found.sector;
        size = found.size;
        return true;
    }

    // How many frames a movie has (the number of its last one); 0: no such file, or not a movie
    uint32_t Frames(const std::string &file);

    // A movie's sound, a sector at a time. `next`: the file's sector to look from (0 at first), moved past the
    // sector of sound found at or after it, whose samples (37800 a second, stereo) are added to `left` and
    // `right`; `history`: the decoder's last two samples of each side (zeros at first). False: no more sound, or
    // sound that is not of that rate, or not stereo, or not of 4 bits a sample.
    bool Sound(const std::string &file, uint32_t &next, int history[2][2], std::vector<int16_t> &left, std::vector<int16_t> &right);

    // Decodes one picture's data (as its sectors hold it, put together). For Frame, and for checking the
    // decoder over a whole movie.
    static bool Decode(const std::vector<uint8_t> &data, int width, int height, std::vector<uint32_t> &pixels);

private:
    struct File {
        uint32_t sector = 0, sectors = 0, size = 0;
        // Where a frame was last found: the frame's number and the sector after its last piece
        uint32_t lastNumber = 0, lastEnd = 0;
    };

    bool Sector(uint32_t number, uint8_t *raw);
    bool Data(uint32_t sector, uint32_t size, std::vector<uint8_t> &out);
    bool Find(const std::string &file, File &found);
    File &Known(const std::string &file);
    bool Pieces(File &file, uint32_t number, uint32_t from, uint32_t to, std::vector<uint8_t> &data, int &width, int &height,
                bool &past);

    std::ifstream m_image;
    std::string m_path;
    uint32_t m_sectors = 0;
    uint32_t m_stride = 2352, m_data = 24; // bytes from one sector to the next, and to its data in it
    std::map<std::string, File> m_files;
};

} // namespace mm8
