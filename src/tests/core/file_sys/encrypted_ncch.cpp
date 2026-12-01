// Licensed under GPLv3 or any later version.
// Refer to the LICENSE.txt file included.

#include <algorithm>
#include <array>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <cryptopp/aes.h>
#include <cryptopp/modes.h>
#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#endif
#include "common/file_util.h"
#include "core/file_sys/ncch_container.h"
#include "core/loader/loader.h"

namespace {

constexpr u64 program_id = 0x0004000000000100;
constexpr std::size_t block_size = 0x200;
constexpr std::size_t exefs_offset = 0xA00;
constexpr std::size_t romfs_offset = 0x1000;
constexpr std::size_t romfs_data_offset = 0x1000;
constexpr std::size_t romfs_data_size = 0x6000;
constexpr std::size_t ncch_size = romfs_offset + romfs_data_offset + romfs_data_size;
constexpr std::array<u8, 4> code{1, 2, 3, 4};
constexpr std::array<u8, 4> icon{5, 6, 7, 8};

u8 RomFSByte(std::size_t offset) {
    return static_cast<u8>((offset * 7 + offset / 251) & 0xFF);
}

void EncryptSection(u8* data, std::size_t size, u8 section) {
    const std::array<u8, 16> key{};
    std::array<u8, 16> ctr{};
    ctr[0] = 1;
    ctr[8] = section;
    CryptoPP::CTR_Mode<CryptoPP::AES>::Encryption encrypt(key.data(), key.size(), ctr.data());
    encrypt.ProcessData(data, data, size);
}

struct TestImage {
    explicit TestImage(bool cartridge)
        : path(std::filesystem::temp_directory_path() /
               ("azahar_encrypted_ncch_" + std::to_string(getpid()) +
                (cartridge ? ".3ds" : ".app"))) {
        const std::size_t partition_offset = cartridge ? 0x4000 : 0;
        std::vector<u8> bytes(partition_offset + ncch_size);
        if (cartridge) {
            NCSD_Header ncsd{};
            ncsd.magic = FileUtil::MakeMagic('N', 'C', 'S', 'D');
            ncsd.partitions[0].offset = static_cast<u32>(partition_offset / block_size);
            ncsd.partitions[0].size = ncch_size / block_size;
            std::memcpy(bytes.data(), &ncsd, sizeof(ncsd));
        }

        auto* ncch_data = bytes.data() + partition_offset;
        NCCH_Header ncch{};
        ncch.magic = FileUtil::MakeMagic('N', 'C', 'C', 'H');
        ncch.program_id = program_id;
        ncch.content_size = ncch_size / block_size;
        ncch.partition_id[7] = 1;
        ncch.version = 2;
        ncch.extended_header_size = 0x400;
        ncch.exefs_offset = exefs_offset / block_size;
        ncch.exefs_size = (romfs_offset - exefs_offset) / block_size;
        ncch.romfs_offset = romfs_offset / block_size;
        ncch.romfs_size = (ncch_size - romfs_offset) / block_size;
        ncch.fixed_key.Assign(1);
        ncch.is_executable.Assign(1);
        std::memcpy(ncch_data, &ncch, sizeof(ncch));

        ExHeader_Header exheader{};
        exheader.system_info.jump_id = program_id;
        exheader.arm11_system_local_caps.program_id = program_id;
        std::memcpy(ncch_data + sizeof(ncch), &exheader, sizeof(exheader));
        EncryptSection(ncch_data + sizeof(ncch), sizeof(exheader), 1);

        ExeFs_Header exefs{};
        std::memcpy(exefs.section[0].name, ".code", 5);
        exefs.section[0].size = static_cast<u32>(code.size());
        std::memcpy(exefs.section[1].name, "icon", 4);
        exefs.section[1].offset = block_size;
        exefs.section[1].size = static_cast<u32>(icon.size());
        auto* exefs_data = ncch_data + exefs_offset;
        std::memcpy(exefs_data, &exefs, sizeof(exefs));
        std::copy(code.begin(), code.end(), exefs_data + sizeof(exefs));
        std::copy(icon.begin(), icon.end(), exefs_data + sizeof(exefs) + block_size);
        EncryptSection(exefs_data, romfs_offset - exefs_offset, 2);

        auto* romfs_data = ncch_data + romfs_offset;
        for (std::size_t i = 0; i < romfs_data_size; ++i) {
            romfs_data[romfs_data_offset + i] = RomFSByte(i);
        }
        EncryptSection(romfs_data, romfs_data_offset + romfs_data_size, 3);

        std::ofstream output(path, std::ios::binary);
        output.write(reinterpret_cast<const char*>(bytes.data()), bytes.size());
        REQUIRE(output.good());
    }

    ~TestImage() {
        std::error_code error;
        std::filesystem::remove(path, error);
    }

    std::filesystem::path path;
};

} // namespace

TEST_CASE("Encrypted NCCH playback reads .app and .3ds sections", "[encrypted_ncch]") {
    const bool cartridge = GENERATE(false, true);
    const TestImage image(cartridge);
    FileSys::NCCHContainer ncch(image.path.string());

    REQUIRE(ncch.Load() == Loader::ResultStatus::Success);
    CHECK(ncch.IsNCSD() == cartridge);
    CHECK(ncch.exheader_header.system_info.jump_id == program_id);

    std::vector<u8> section;
    REQUIRE(ncch.LoadSectionExeFS(".code", section) == Loader::ResultStatus::Success);
    CHECK(std::ranges::equal(section, code));
    REQUIRE(ncch.LoadSectionExeFS("icon", section) == Loader::ResultStatus::Success);
    CHECK(std::ranges::equal(section, icon));

    std::shared_ptr<FileSys::RomFSReader> romfs;
    REQUIRE(ncch.ReadRomFS(romfs, false) == Loader::ResultStatus::Success);
    for (const auto length : {0x40, 0x3000}) {
        constexpr std::size_t offset = 0x2023;
        std::vector<u8> data(length);
        REQUIRE(romfs->ReadFile(offset, data.size(), data.data()) == data.size());
        for (std::size_t i = 0; i < data.size(); ++i) {
            if (data[i] != RomFSByte(offset + i)) {
                FAIL("Incorrect RomFS byte at " << offset + i);
            }
        }
    }
}
