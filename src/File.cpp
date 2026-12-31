// #include "../Zip/zip.h"
#include "../ThirdParty/libzip/zip.h"
#include <string>
#include "Memory.hpp"
#include "CrimsonConfig.hpp"

// UNSTUPIFY(Disclaimer: by 5%)... POOOF
#include "File.hpp"
#include "Internal.hpp"
#include "Config.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonPacRoutes.hpp"
#include "CrimsonLiveModels.hpp"

#include "Core/Macros.h"


#include "Core/DebugSwitch.hpp"

bool IsArchive(byte8* addr) {
    if (!addr) {
        return false;
    }

    constexpr byte8 signature1[] = {'P', 'A', 'C'};
    constexpr byte8 signature2[] = {'P', 'N', 'S', 'T'};

    if (SignatureMatch(addr, signature1) || SignatureMatch(addr, signature2)) {
        return true;
    }

    return false;
}

void AdjustPointers(byte8* archive) {
    if constexpr (debug) {
        LogFunction();

        Log("archive %.16llX", archive);
    }

    if (!archive) {
        return;
    }

    if (!IsArchive(archive)) {
        Log("IsArchive failed.");

        func_1B9FA0(archive);

        return;
    }

    auto& archiveMetadata = *reinterpret_cast<ArchiveMetadata*>(archive);

    old_for_all(uint32, fileIndex, archiveMetadata.fileCount) {
        auto& fileOff = archiveMetadata.fileOffs[fileIndex];

        if constexpr (debug) {
            Log("fileOff %X", fileOff);
        }

        if (!fileOff) {
            continue;
        }

        auto file = (archive + fileOff);

        if constexpr (debug) {
            Log("%.4u %.16llX", fileIndex, file);
        }

        func_1B9FA0(file);
    }
}

// @Todo: Add LoadFileFromZip.
// filename, dest = 0

bool ExtractFile(const char* name) {
    if constexpr (debug) {
        LogFunction();

        Log("name %s", name);
    }

    char path[128];
    zip* archive             = 0;
    zip_error result         = {};
    zip_file* file           = 0;
    zip_stat_t stats         = {};
    constexpr uint64 maxSize = (128 * 1024 * 1024);
    byte8* addr              = 0;

    snprintf(path, sizeof(path), "data\\dmc3\\dmc3-0.nbz");

    archive = zip_open(path, 0, &result.zip_err);
    if (!archive) {
        Log("zip_open failed. %d %s", result.zip_err, name);

        return false;
    }

    snprintf(path, sizeof(path), "GData.afs/%s", name);

    file = zip_fopen(archive, path, 0);
    if (!file) {
        Log("zip_fopen failed. %d %s", result.zip_err, name);

        zip_close(archive);

        return false;
    }

    zip_stat_init(&stats);
    zip_stat(archive, path, 0, &stats);

    if (stats.size > maxSize) {
        Log("File is too big.");

        zip_fclose(file);
        zip_close(archive);

        return false;
    }

    addr = Alloc(stats.size);
    if (!addr) {
        Log("Alloc failed.");

        zip_fclose(file);
        zip_close(archive);

        return false;
    }

    zip_fread(file, addr, stats.size);

    zip_fclose(file);
    zip_close(archive);

    snprintf(path, sizeof(path), "data\\dmc3\\GData.afs\\%s", name);

    if (!SaveFile(path, addr, stats.size)) {
        Log("SaveFile failed.");

        Free(addr);

        return false;
    }

    Free(addr);

    return true;
}

// @Todo: Add GetFileSize(uint32 fileIndex).

byte8* FileManager::Metadata::operator[](uint32 fileIndex) {

    if constexpr (debug) {
        LogFunction();

        Log("fileIndex %u", fileIndex);
    }


    if (!addr || (size == 0) || (alignedSize == 0) || !IsArchive(addr)) {
        if constexpr (debug) {
            Log("IsArchive failed.");

            HoboBreak();
        }

        return 0;
    }

    auto& archiveMetadata = *reinterpret_cast<ArchiveMetadata*>(addr);

    if (fileIndex >= archiveMetadata.fileCount) {
        Log("Out of range. %u %u", fileIndex, archiveMetadata.fileCount);

        return 0;
    }

    auto& fileOff = archiveMetadata.fileOffs[fileIndex];

    return (addr + fileOff);
}

FileManager::Metadata::operator byte8*() {
    if constexpr (debug) {
        LogFunction();

        Log("addr %.16llX", addr);
    }

    return addr;
}

byte8* FileManager::Push(const char* name, bool skipArchive, const char* preferredDirectory, bool* preferredLoaded) {
    if constexpr (debug) {
        LogFunction();

        Log("name %s", name);
        Log("skipArchive %u", skipArchive);
    }

    if (preferredLoaded) {
        *preferredLoaded = false;
    }

    if (!dataAddr || (dataSize == 0) || !metadataAddr || (metadataSize == 0) || !name) {
        return 0;
    }

    char path[128];
    HANDLE file = 0;
    uint64 size = 0;
    byte8* dest = 0;

    auto loadFromOpenFile = [&](HANDLE& handle, const char* openPath, bool requirePacSignature) -> bool {
        size = GetFileSize(handle);
        if (size == 0) {
            Log("File is empty. %s", openPath);

            if (!CloseFile(handle)) {
                Log("CloseFile failed.");
            }

            handle = 0;
            return false;
        }

        dest = Next(size);
        if (!dest) {
            Log("Next failed. %s", openPath);

            if (!CloseFile(handle)) {
                Log("CloseFile failed.");
            }

            handle = 0;
            return false;
        }

        if (!LoadFile(handle, size, dest, 0)) {
            Log("LoadFile failed. %s", openPath);

            if (!CloseFile(handle)) {
                Log("CloseFile failed.");
            }

            handle = 0;
            return false;
        }

        if (requirePacSignature) {
            const bool pac = (size >= 3) && dest[0] == 'P' && dest[1] == 'A' && dest[2] == 'C';
            const bool pnst = (size >= 4) && dest[0] == 'P' && dest[1] == 'N' && dest[2] == 'S' && dest[3] == 'T';
            if (!pac && !pnst) {
                Log("Invalid PAC signature. %s", openPath);

                if (!CloseFile(handle)) {
                    Log("CloseFile failed.");
                }

                handle = 0;
                return false;
            }
        }

        if (!CloseFile(handle)) {
            Log("CloseFile failed.");
        }

        handle = 0;
        return true;
    };

    bool loaded = false;

    if (preferredDirectory && preferredDirectory[0]) {
        const std::string preferredPath = std::string(preferredDirectory) + "\\" + name;

        file = OpenFile(preferredPath.c_str(), FileFlags_Read);
        if (file == reinterpret_cast<HANDLE>(INVALID_HANDLE_VALUE)) {
            Log("OpenFile failed. %s", preferredPath.c_str());
        } else {
            loaded = loadFromOpenFile(file, preferredPath.c_str(), true);
            if (loaded && preferredLoaded) {
                *preferredLoaded = true;
            }
        }
    }

    if (!loaded) {
        snprintf(path, sizeof(path), "data\\dmc3\\GData.afs\\%s", name);

        file = OpenFile(path, FileFlags_Read);
        if (file == reinterpret_cast<HANDLE>(INVALID_HANDLE_VALUE)) {
            Log("OpenFile failed. %s", path);

            if (skipArchive) {
                return 0;
            }

            if (!ExtractFile(name)) {
                Log("ExtractFile failed. %s", name);

                return 0;
            }

            file = OpenFile(path, FileFlags_Read);
            if (file == reinterpret_cast<HANDLE>(INVALID_HANDLE_VALUE)) {
                Log("OpenFile failed. %s", path);

                return 0;
            }
        }

        loaded = loadFromOpenFile(file, path, false);
    }

    if (!loaded) {
        return 0;
    }

    auto& metadata = reinterpret_cast<Metadata*>(metadataAddr)[count];

    metadata.addr = dest;
    metadata.size = size;

    auto lastPos = pos;

    pos += size;

    Align<uint64>(pos, 0x800);

    metadata.alignedSize = (pos - lastPos);

    if constexpr (debug) {
        Log("addr        %llX", metadata.addr);
        Log("size        %llX", metadata.size);
        Log("alignedSize %llX", metadata.alignedSize);
    }

    count++;

    return dest;
}

byte8* FileManager::Push(byte8* addr, uint64 size) {
    if constexpr (debug) {
        LogFunction();

        Log("addr %llX", addr);
        Log("size %llu", size);
    }

    if (!dataAddr || (dataSize == 0) || !metadataAddr || (metadataSize == 0) || !addr || (size == 0)) {
        return 0;
    }

    byte8* dest = 0;

    dest = Next(size);
    if (!dest) {
        return 0;
    }

    CopyMemory(dest, addr, size);

    auto& metadata = reinterpret_cast<Metadata*>(metadataAddr)[count];

    metadata.addr = dest;
    metadata.size = size;

    auto lastPos = pos;

    pos += size;

    Align<uint64>(pos, 0x800);

    metadata.alignedSize = (pos - lastPos);

    if constexpr (debug) {
        Log("addr        %llX", metadata.addr);
        Log("size        %llX", metadata.size);
        Log("alignedSize %llX", metadata.alignedSize);
    }

    count++;

    return dest;
}

FileManager::Metadata& FileManager::operator[](uint64 index) {
    return reinterpret_cast<Metadata*>(metadataAddr)[index];
}

FileManager File_staticFiles;
FileManager File_dynamicFiles;

FileDataTypeData fileDataTypeData[CACHE_FILE_COUNT] = {};

byte8* demo_pl000_00_3 = 0;
byte8* vergil_pl021_00_3 = 0;
byte8* newRisingStar_pl021_00_4 = 0;
byte8* newYamatoHighTime_pl021_00_5 = 0;
byte8* newBaseDanteAnims_pl000_00_0 = 0;
byte8* newTauntDanteAnims1_pl000_00_2 = 0;
byte8* newTauntDanteAnims2_pl000_00_2 = 0;
byte8* newTauntVergilAnims2_pl021_00_2 = 0;
byte8* newTauntVergilAnims1_pl021_00_2 = 0;
byte8* newBaseVergilAnims_pl021_00_0 = 0;
byte8* newStyleSwitching01_pl000_00_4 = 0;
byte8* newStyleSwitching02_pl000_00_4 = 0;
byte8* newJudgementCut_pl021_00_3 = 0;
byte8* newJudgementCutAir_pl021_00_3 = 0;
byte8* newJudgementCutAirJF_pl021_00_3 = 0;
byte8* newDrivePart1_pl000_00_3 = 0;
byte8* newDrivePart2_pl000_00_3 = 0;
byte8* newDrivePart3_pl000_00_3 = 0;
byte8* newDarkslayerAerialCleave_pl000_00_3 = 0;
byte8* newBackslide_pl000_00_19 = 0;
byte8* newCrimsonHUD1_0_id_100 = 0;
byte8* newCrimsonHUD1_0_id_100V = 0;
byte8* newAirTauntRose_pl000_00_4 = 0;
byte8* newVAirTaunt_pl021_00_3 = 0;

void File_UpdateFileData(FileData& fileData, uint16 cacheFileIndex) {
    SetMemory(&fileData, 0, sizeof(fileData));

    fileData.status       = FILE_DATA_STATUS::IN_USE;
    fileData.typeDataAddr = &fileDataTypeData[cacheFileIndex];
    fileData.file         = File_staticFiles[cacheFileIndex];
}

void File_UpdateFileData(uint16 fileDataIndex, uint16 cacheFileIndex) {
    auto& fileData = reinterpret_cast<FileData*>(appBaseAddr + 0xC99D30)[fileDataIndex];
    /*
    dmc3.exe+1AECAD - 48 8D 0D 7CB0AE00 - lea rcx,[dmc3.exe+C99D30]
    dmc3.exe+1AECBA - E8 31A10000       - call dmc3.exe+1B8DF0
    */

    File_UpdateFileData(fileData, cacheFileIndex);
}

FileData enemyFileData[ENEMY_FILE_DATA_COUNT]        = {};
FileDataMetadata enemyFileDataMetadata[ENEMY::COUNT] = {};

bool File_Init() {
    LogFunction();

    CreateDirectoryA("data\\dmc3\\GData.afs", 0);

    {
        auto dest = (Memory_main + MEMORY_SIZE_MAIN);

        auto Function = [&](byte8*& addr, uint64& size, uint64 size2) {
            addr = dest;
            size = size2;

            dest += size2;
        };

        // Startup switch (DEBUG menu > MEMLIMIT INCREASE): old 128 MB / 64 MB file sizes.
        constexpr uint64 LEGACY_STATIC_FILES_SIZE  = (128 * 1024 * 1024);
        constexpr uint64 LEGACY_DYNAMIC_FILES_SIZE = (64 * 1024 * 1024);
        bool legacy                                = decltype(activeCrimsonConfig.Memlimit)::available && activeCrimsonConfig.Memlimit.legacyFileMemory;
        Log("File memory: %s", legacy ? "legacy sizes" : "increased sizes");

        // Everything stays inside Memory_main: the engine needs file buffers in 32-bit addressable memory.
        Function(File_staticFiles.metadataAddr, File_staticFiles.metadataSize, MEMORY_SIZE_STATIC_FILES_METADATA);
        Function(File_dynamicFiles.metadataAddr, File_dynamicFiles.metadataSize, MEMORY_SIZE_DYNAMIC_FILES_METADATA);
        Function(File_staticFiles.dataAddr, File_staticFiles.dataSize, legacy ? LEGACY_STATIC_FILES_SIZE : MEMORY_SIZE_STATIC_FILES);
        Function(File_dynamicFiles.dataAddr, File_dynamicFiles.dataSize, legacy ? LEGACY_DYNAMIC_FILES_SIZE : MEMORY_SIZE_DYNAMIC_FILES);

        if ((dest - Memory_main) > MEMORY_SIZE_ALL) {
            Log("File memory does not fit in Memory_main.");
            return false;
        }

        Log("File_staticFiles.dataAddr      %.16llX", File_staticFiles.dataAddr);
        Log("File_dynamicFiles.dataAddr     %.16llX", File_dynamicFiles.dataAddr);

        if constexpr (debug) {
            Log("File_staticFiles.dataAddr      %.16llX", File_staticFiles.dataAddr);
            Log("File_staticFiles.metadataAddr  %.16llX", File_staticFiles.metadataAddr);
            Log("File_dynamicFiles.dataAddr     %.16llX", File_dynamicFiles.dataAddr);
            Log("File_dynamicFiles.metadataAddr %.16llX", File_dynamicFiles.metadataAddr);
        }
    }

    old_for_all(uint16, cacheFileIndex, CACHE_FILE_COUNT) {
        auto& cacheFileHelper = cacheFileHelpers[cacheFileIndex];

        if constexpr (debug) {
            Log("%.4u %s", cacheFileIndex, cacheFileHelper.filename);
        }

        const std::string preferredDirectory = CrimsonPacRoutes::GetCachePreloadDirectory(cacheFileHelper.filename);
        bool preferredLoaded = false;
        auto file = File_staticFiles.Push(cacheFileHelper.filename, false,
            preferredDirectory.empty() ? 0 : preferredDirectory.c_str(), &preferredLoaded);
        if (!preferredDirectory.empty()) {
            if (preferredLoaded) {
                const std::string source = preferredDirectory + "\\" + cacheFileHelper.filename;
                Log("Pac routes: %s cache loaded %s from %s",
                    CrimsonPacRoutes::GetStatus(CrimsonPacRoutes::CUTSCENE_MODELS).name,
                    cacheFileHelper.filename, source.c_str());
            } else {
                CrimsonPacRoutes::ReportCacheFallback(cacheFileHelper.filename);
            }
        }
        if (!file) {
            Log("File_PushFile failed. %s", cacheFileHelper.filename);

            return false;
        }

        AdjustPointers(file);

        fileDataTypeData[cacheFileIndex].typeName = cacheFileHelper.typeName;
    }

    old_for_all(uint16, cacheFileIndex, CACHE_FILE_COUNT) {
        const char* name = cacheFileHelpers[cacheFileIndex].filename;
        if (!CrimsonPacRoutes::IsPlayerCacheName(name)) {
            continue;
        }
        const std::string altDirectory = CrimsonPacRoutes::GetLiveCacheAltDirectory(name);
        if (altDirectory.empty()) {
            continue;
        }
        bool altLoaded = false;
        auto alt = File_staticFiles.Push(name, false, altDirectory.c_str(), &altLoaded);
        if (alt && altLoaded) {
            AdjustPointers(alt);
            CrimsonLiveModels::RegisterCachePair(cacheFileIndex, File_staticFiles[cacheFileIndex],
                File_staticFiles[File_staticFiles.count - 1]);
            const std::string source = altDirectory + "\\" + name;
            Log("Pac routes: %s live copy loaded %s from %s",
                CrimsonPacRoutes::GetStatus(CrimsonPacRoutes::CUTSCENE_MODELS).name, name, source.c_str());
        } else {
            if (!alt) {
                Log("Pac routes: live copy push failed for %s, keeping stock", name);
            }
            CrimsonPacRoutes::ReportCacheFallback(name);
        }
    }

    CrimsonLiveModels::ApplyStartupState(activeCrimsonConfig.PacRoutes.cutsceneModels);

    // Enemy File Data
    {
        constexpr uint16 cacheFileIndices[] = {
            em000,
            em006,
            em007,
            em008,
            em010,
            em011,
            em012,
            em013,
            em014,
            em016,
            em017,
            em021,
            em023,
            em025,
            em026,
            em027,
            em028,
            em029,
            em030,
            em031,
            em032,
            em034,
            em035,
            em037,
        };

        static_assert(countof(cacheFileIndices) == ENEMY_FILE_DATA_COUNT);

        old_for_all(uint8, fileDataIndex, ENEMY_FILE_DATA_COUNT) {
            auto& fileData = enemyFileData[fileDataIndex];

            auto& cacheFileIndex = cacheFileIndices[fileDataIndex];

            File_UpdateFileData(fileData, cacheFileIndex);
        }
    }

    // Enemy File Data Metadata
    {
        struct Helper {
            uint8 fileDataIndex;
            uint32 fileSetIndex;
        };

        constexpr Helper helpers[] = {
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Pride
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Pride
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Pride
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Pride
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Gluttony
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Gluttony
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Gluttony
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Gluttony
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Lust
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Lust
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Lust
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Lust
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Sloth
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Sloth
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Sloth
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Sloth
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Wrath
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Wrath
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Wrath
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Wrath
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Greed
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Greed
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Greed
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Greed
            {ENEMY_FILE_DATA_EM006, ENEMY_FILE_SET_EM006},   // Abyss
            {ENEMY_FILE_DATA_EM007, ENEMY_FILE_SET_EM007},   // Envy
            {ENEMY_FILE_DATA_EM008, ENEMY_FILE_SET_EM008},   // Hell Vanguard
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM010, ENEMY_FILE_SET_EM010},   // Arachne
            {ENEMY_FILE_DATA_EM011, ENEMY_FILE_SET_EM011},   // The Fallen
            {ENEMY_FILE_DATA_EM012, ENEMY_FILE_SET_EM012},   // Dullahan
            {ENEMY_FILE_DATA_EM013, ENEMY_FILE_SET_EM013},   // Enigma
            {ENEMY_FILE_DATA_EM014, ENEMY_FILE_SET_EM014},   // Blood-Goyle
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM016, ENEMY_FILE_SET_EM016},   // Soul Eater
            {ENEMY_FILE_DATA_EM017, ENEMY_FILE_SET_EM017},   // Damned Chessmen Pawn
            {ENEMY_FILE_DATA_EM017, ENEMY_FILE_SET_EM017},   // Damned Chessmen Knight
            {ENEMY_FILE_DATA_EM017, ENEMY_FILE_SET_EM017},   // Damned Chessmen Bishop
            {ENEMY_FILE_DATA_EM017, ENEMY_FILE_SET_EM017},   // Damned Chessmen Rook
            {ENEMY_FILE_DATA_EM021, ENEMY_FILE_SET_EM021},   // Damned Chessmen Queen
            {ENEMY_FILE_DATA_EM021, ENEMY_FILE_SET_EM021},   // Damned Chessmen King
            {ENEMY_FILE_DATA_EM023, ENEMY_FILE_SET_EM023},   // Gigapede
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM025, ENEMY_FILE_SET_EM025},   // Cerberus
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM026, ENEMY_FILE_SET_EM026_2}, // Agni & Rudra
            {ENEMY_FILE_DATA_EM026, ENEMY_FILE_SET_EM026_2}, // Agni & Rudra Black
            {ENEMY_FILE_DATA_EM026, ENEMY_FILE_SET_EM026_2}, // Agni & Rudra Red
            {ENEMY_FILE_DATA_EM026, ENEMY_FILE_SET_EM026_2}, // Agni & Rudra Blue
            {ENEMY_FILE_DATA_EM028, ENEMY_FILE_SET_EM028},   // Nevan
            {ENEMY_FILE_DATA_EM029, ENEMY_FILE_SET_EM029},   // Geryon
            {ENEMY_FILE_DATA_EM030, ENEMY_FILE_SET_EM030},   // Beowulf
            {ENEMY_FILE_DATA_EM031, ENEMY_FILE_SET_EM031},   // Doppelganger
            {ENEMY_FILE_DATA_EM032, ENEMY_FILE_SET_EM032},   // Arkham
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM034, ENEMY_FILE_SET_EM034},   // Lady
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM035, ENEMY_FILE_SET_EM035},   // Vergil
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
            {ENEMY_FILE_DATA_EM037, ENEMY_FILE_SET_EM037},   // Jester
            {ENEMY_FILE_DATA_EM000, ENEMY_FILE_SET_EM000},   // Unknown
        };

        static_assert(countof(helpers) == ENEMY::COUNT);

        old_for_all(uint8, index, ENEMY::COUNT) {
            bool lastCondition = (index > 0);
            bool nextCondition = (index < (ENEMY::COUNT - 1));

            uint8 lastIndex = (lastCondition) ? (index - 1) : 0;
            uint8 nextIndex = (nextCondition) ? (index + 1) : 0;

            auto& metadata     = enemyFileDataMetadata[index];
            auto& lastMetadata = enemyFileDataMetadata[lastIndex];
            auto& nextMetadata = enemyFileDataMetadata[nextIndex];

            auto& helper        = helpers[index];
            auto& fileDataIndex = helper.fileDataIndex;
            auto& fileSetIndex  = helper.fileSetIndex;

            metadata.funcAddrs = (appBaseAddr + 0x4E3218);
            /*
            dmc3.exe+23F522 - 48 8D 05 EF3C2A00 - lea rax,[dmc3.exe+4E3218]
            dmc3.exe+23F529 - 48 89 01          - mov [rcx],rax
            */

            metadata.lastAddr     = (lastCondition) ? &lastMetadata : 0;
            metadata.nextAddr     = (nextCondition) ? &nextMetadata : 0;
            metadata.fileDataAddr = &enemyFileData[fileDataIndex];
            metadata.category     = 5;
            metadata.fileSetIndex = fileSetIndex;
        }
    }

    if constexpr (debug) {
        Log("enemyFileData         %.16llX", enemyFileData);
        Log("enemyFileDataMetadata %.16llX", enemyFileDataMetadata);
    }


    // New Animation Files
    [&]() {
        char animationDirectory[128];
        snprintf(animationDirectory, sizeof(animationDirectory), "%s\\crimson-animations", Paths::internalPacs);

        const char* filename = "demo_pl000_00_3.pac";
        
        const char* vergilYamatoFilename = "pl021_00_3.pac";
        const char* newRisingStarYamatoFilename = "newRisingStar_pl021_00_4.pac";
		const char* newYamatoHighTimeFilename = "newYamatoHighTime_pl021_00_5.pac";
		const char* newBaseDanteAnimsFilename = "newBaseDanteAnims_pl000_00_0.pac";
		const char* newBaseVergilAnimsFilename = "newBaseVergilAnims_pl021_00_0.pac";
		const char* newStyleSwitching01Filename = "newStyleSwitching01_pl000_00_4.pac";
		const char* newStyleSwitching02Filename = "newStyleSwitching02_pl000_00_4.pac";
		const char* newJudgementCutFilename = "newJudgementCut_pl021_00_3.pac";
		const char* newJudgementCutAirFilename = "newJudgementCutAir_pl021_00_3.pac";
		const char* newJudgementCutAirJFFilename = "newJudgementCutAirJF_pl021_00_3.pac";
		const char* newDrivePart1Filename = "newDrivePart1_pl000_00_3.pac";
		const char* newDrivePart2Filename = "newDrivePart2_pl000_00_3.pac";
		const char* newDrivePart3Filename = "newDrivePart3_pl000_00_3.pac";
		const char* newDarkslayerAerialCleaveFilename = "newDarkslayerAerialCleave_pl000_00_3.pac";
		const char* newBackslideFilename = "newBackslide_pl000_00_19.pac";
        const char* newTauntDanteAnims1Filename = "newTauntDanteAnims1_pl000_00_2.pac";
        const char* newTauntDanteAnims2Filename = "newTauntDanteAnims2_pl000_00_2.pac";
        const char* newTauntVergilAnims1Filename = "newTauntVergilAnims1_pl021_00_2.pac";
        const char* newTauntVergilAnims2Filename = "newTauntVergilAnims2_pl021_00_2.pac";
		const char* newAirTauntRoseFilename = "newAirTauntRose_pl000_00_4.pac";
		const char* newVAirTauntFilename = "newVAirTaunt_pl021_00_3.pac";
        auto& file = demo_pl000_00_3 = File_staticFiles.Push(filename, false, animationDirectory);
        auto& file2 = vergil_pl021_00_3 = File_staticFiles.Push(vergilYamatoFilename, false, animationDirectory);
        auto& file3 = newRisingStar_pl021_00_4 = File_staticFiles.Push(newRisingStarYamatoFilename, false, animationDirectory);
		auto& file4 = newYamatoHighTime_pl021_00_5 = File_staticFiles.Push(newYamatoHighTimeFilename, false, animationDirectory);
		auto& file5 = newBaseDanteAnims_pl000_00_0 = File_staticFiles.Push(newBaseDanteAnimsFilename, false, animationDirectory);
		auto& file6 = newBaseVergilAnims_pl021_00_0 = File_staticFiles.Push(newBaseVergilAnimsFilename, false, animationDirectory);
		auto& file7 = newStyleSwitching01_pl000_00_4 = File_staticFiles.Push(newStyleSwitching01Filename, false, animationDirectory);
		auto& file8 = newStyleSwitching02_pl000_00_4 = File_staticFiles.Push(newStyleSwitching02Filename, false, animationDirectory);
		auto& file9 = newJudgementCut_pl021_00_3 = File_staticFiles.Push(newJudgementCutFilename, false, animationDirectory);
		auto& file10 = newJudgementCutAir_pl021_00_3 = File_staticFiles.Push(newJudgementCutAirFilename, false, animationDirectory);
		auto& file11 = newJudgementCutAirJF_pl021_00_3 = File_staticFiles.Push(newJudgementCutAirJFFilename, false, animationDirectory);
		auto& file12 = newDrivePart1_pl000_00_3 = File_staticFiles.Push(newDrivePart1Filename, false, animationDirectory);
		auto& file13 = newDrivePart2_pl000_00_3 = File_staticFiles.Push(newDrivePart2Filename, false, animationDirectory);
		auto& file14 = newDrivePart3_pl000_00_3 = File_staticFiles.Push(newDrivePart3Filename, false, animationDirectory);
		auto& file21 = newDarkslayerAerialCleave_pl000_00_3 = File_staticFiles.Push(newDarkslayerAerialCleaveFilename, false, animationDirectory);
		auto& file15 = newBackslide_pl000_00_19 = File_staticFiles.Push(newBackslideFilename, false, animationDirectory);
        auto& file16 = newTauntDanteAnims1_pl000_00_2 = File_staticFiles.Push(newTauntDanteAnims1Filename, false, animationDirectory);
        auto& file17 = newTauntDanteAnims2_pl000_00_2 = File_staticFiles.Push(newTauntDanteAnims2Filename, false, animationDirectory);
        auto& file18 = newTauntVergilAnims1_pl021_00_2 = File_staticFiles.Push(newTauntVergilAnims1Filename, false, animationDirectory);
        auto& file19 = newTauntVergilAnims2_pl021_00_2 = File_staticFiles.Push(newTauntVergilAnims2Filename, false, animationDirectory);
		auto& file20 = newAirTauntRose_pl000_00_4 = File_staticFiles.Push(newAirTauntRoseFilename, false, animationDirectory);
		auto& file22 = newVAirTaunt_pl021_00_3 = File_staticFiles.Push(newVAirTauntFilename, false, animationDirectory);

        // Log load status for every pushed file
        Log("File load: %s — %s", filename,                  file  ? "OK" : "FAILED");
        Log("File load: %s — %s", vergilYamatoFilename,      file2 ? "OK" : "FAILED");
        Log("File load: %s — %s", newRisingStarYamatoFilename,     file3 ? "OK" : "FAILED");
        Log("File load: %s — %s", newYamatoHighTimeFilename,       file4 ? "OK" : "FAILED");
        Log("File load: %s — %s", newBaseDanteAnimsFilename,       file5 ? "OK" : "FAILED");
        Log("File load: %s — %s", newBaseVergilAnimsFilename,      file6 ? "OK" : "FAILED");
        Log("File load: %s — %s", newStyleSwitching01Filename,     file7 ? "OK" : "FAILED");
        Log("File load: %s — %s", newStyleSwitching02Filename,     file8 ? "OK" : "FAILED");
        Log("File load: %s — %s", newJudgementCutFilename,         file9 ? "OK" : "FAILED");
        Log("File load: %s — %s", newJudgementCutAirFilename,      file10 ? "OK" : "FAILED");
        Log("File load: %s — %s", newJudgementCutAirJFFilename,    file11 ? "OK" : "FAILED");
        Log("File load: %s — %s", newDrivePart1Filename,           file12 ? "OK" : "FAILED");
        Log("File load: %s — %s", newDrivePart2Filename,           file13 ? "OK" : "FAILED");
        Log("File load: %s — %s", newDrivePart3Filename,           file14 ? "OK" : "FAILED");
        Log("File load: %s — %s", newDarkslayerAerialCleaveFilename, file21 ? "OK" : "FAILED");
        Log("File load: %s — %s", newBackslideFilename,            file15 ? "OK" : "FAILED");
        Log("File load: %s — %s", newTauntDanteAnims1Filename,     file16 ? "OK" : "FAILED");
        Log("File load: %s — %s", newTauntDanteAnims2Filename,     file17 ? "OK" : "FAILED");
        Log("File load: %s — %s", newTauntVergilAnims1Filename,    file18 ? "OK" : "FAILED");
        Log("File load: %s — %s", newTauntVergilAnims2Filename,    file19 ? "OK" : "FAILED");
		Log("File load: %s — %s", newAirTauntRoseFilename,         file20 ? "OK" : "FAILED");
		Log("File load: %s — %s", newVAirTauntFilename,            file22 ? "OK" : "FAILED");

        // Missing files stay null; the rest still need relocating.
        AdjustPointers(file);
        AdjustPointers(file2);
        AdjustPointers(file3);
        AdjustPointers(file4);
		AdjustPointers(file5);
		AdjustPointers(file6);
		AdjustPointers(file7);
		AdjustPointers(file8);
		AdjustPointers(file9);
		AdjustPointers(file10);
		AdjustPointers(file11);
		AdjustPointers(file12);
		AdjustPointers(file13);
		AdjustPointers(file14);
		AdjustPointers(file21);
		AdjustPointers(file15);
        AdjustPointers(file16);
        AdjustPointers(file17);
        AdjustPointers(file18);
        AdjustPointers(file19);
		AdjustPointers(file20);
		AdjustPointers(file22);
    }();


    constexpr bool enable = true;
    static bool run       = false;

    {
        auto addr             = (appBaseAddr + 0x2FDAC);
        auto jumpAddr         = (appBaseAddr + 0x2FDB1);
        constexpr uint32 size = 5;
        /*
        dmc3.exe+2FDA1 - 8D 56 01             - lea edx,[rsi+01]
        dmc3.exe+2FDA4 - 48 8D 8C 24 60010000 - lea rcx,[rsp+00000160]
        dmc3.exe+2FDAC - E8 7F762F00          - call dmc3.exe+327430
        dmc3.exe+2FDB1 - 48 89 45 08          - mov [rbp+08],rax
        */

        static Function func = {};

        constexpr byte8 sect0[] = {
            0x48, 0xB8, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, // mov rax
            0x8A, 0x00,                                                 // mov al,[rax]
            0x84, 0xC0,                                                 // test al,al
            0x74, 0x17,                                                 // je short
            0x48, 0x8D, 0x8C, 0x24, 0x60, 0x01, 0x00, 0x00,             // lea rcx,[rsp+00000160]
            0xBA, 0x00, 0x00, 0x00, 0x00,                               // mov edx
            0xE8, 0x00, 0x00, 0x00, 0x00,                               // call dmc3.exe+327430
            0x48, 0x85, 0xC0,                                           // test rax,rax
            0x75, 0x10,                                                 // jne short
            0x48, 0x8D, 0x8C, 0x24, 0x60, 0x01, 0x00, 0x00,             // lea rcx,[rsp+00000160]
            0x8D, 0x56, 0x01,                                           // lea edx,[rsi+01]
            0xE8, 0x00, 0x00, 0x00, 0x00,                               // call dmc3.exe+327430
        };

        if (!run) {
            backupHelper.Save(addr, size);
            func = old_CreateFunction(0, jumpAddr, false, true, sizeof(sect0));
            CopyMemory(func.sect0, sect0, sizeof(sect0));
            *reinterpret_cast<bool**>(func.sect0 + 2)         = &activeConfig.enableFileMods;
            *reinterpret_cast<uint32*>(func.sect0 + 0x18 + 1) = FILE_MODE::LOCAL;
            WriteCall((func.sect0 + 0x1D), (appBaseAddr + 0x327430));
            WriteCall((func.sect0 + 0x32), (appBaseAddr + 0x327430));
        }

        if (enable) {
            WriteJump(addr, func.addr, (size - 5));
        } else {
            backupHelper.Restore(addr);
        }
    }

    run = true;

    return true;
}

#ifdef __GARBAGE__
#endif
