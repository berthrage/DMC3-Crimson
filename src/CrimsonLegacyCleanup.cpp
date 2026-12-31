#include "CrimsonLegacyCleanup.hpp"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "Core/Core.hpp"
#include "CrimsonFileHandling.hpp"
#include "CrimsonLegacyGDataTable.hpp"
#include "CrimsonSha256.hpp"

namespace fs = std::filesystem;

namespace CrimsonLegacyCleanup {

namespace {

using CrimsonLegacyGDataTable::Entry;

constexpr const wchar_t* BACKUP_ROOT = L"Crimson\\backups\\legacy-gdata";

std::wstring Widen(const char* text) {
	std::wstring out;
	for (const char* c = text; *c; ++c) {
		out.push_back(static_cast<wchar_t>(static_cast<unsigned char>(*c)));
	}
	return out;
}

bool NarrowAscii(const std::wstring& text, std::string& out) {
	out.clear();
	out.reserve(text.size());
	for (wchar_t c : text) {
		if (c > 0x7f) {
			return false;
		}
		out.push_back(static_cast<char>(c));
	}
	return true;
}

std::string LowerAscii(const std::string& text) {
	std::string out = text;
	for (char& c : out) {
		if (c >= 'A' && c <= 'Z') {
			c = static_cast<char>(c - 'A' + 'a');
		}
	}
	return out;
}

std::wstring Timestamp() {
	SYSTEMTIME st{};
	GetLocalTime(&st);
	char stamp[16];
	snprintf(stamp, sizeof(stamp), "%04u%02u%02u-%02u%02u%02u",
		static_cast<unsigned>(st.wYear), static_cast<unsigned>(st.wMonth), static_cast<unsigned>(st.wDay),
		static_cast<unsigned>(st.wHour), static_cast<unsigned>(st.wMinute), static_cast<unsigned>(st.wSecond));
	return Widen(stamp);
}

bool HashFile(const fs::path& path, uint64_t& size, uint8_t out[32]) {
	std::error_code error;
	size = fs::file_size(path, error);
	if (error) {
		return false;
	}
	std::ifstream file(path, std::ios::binary);
	if (!file) {
		return false;
	}
	std::vector<uint8_t> data(static_cast<size_t>(size));
	if (size != 0) {
		file.read(reinterpret_cast<char*>(data.data()), static_cast<std::streamsize>(data.size()));
		if (!file || static_cast<uint64_t>(file.gcount()) != size) {
			return false;
		}
	}
	CrimsonSha256::Hash(data.data(), data.size(), out);
	return true;
}

bool VerifyMove(const fs::path& source, const fs::path& destination, uint64_t size) {
	std::error_code error;
	if (fs::exists(source, error) || error) {
		return false;
	}
	const uint64_t movedSize = fs::file_size(destination, error);
	return !error && movedSize == size;
}

bool MoveToBackup(const fs::path& source, const fs::path& destination, uint64_t size, const uint8_t hash[32], DWORD& error) {
	error = 0;
	if (MoveFileExW(source.c_str(), destination.c_str(), 0)) {
		if (VerifyMove(source, destination, size)) {
			return true;
		}
		error = ERROR_INTERNAL_ERROR;
		MoveFileExW(destination.c_str(), source.c_str(), 0);
		return false;
	}

	error = GetLastError();
	if (error != ERROR_NOT_SAME_DEVICE) {
		return false;
	}

	std::error_code checkError;
	if (fs::exists(destination, checkError) || checkError) {
		return false;
	}

	std::error_code copyError;
	if (!fs::copy_file(source, destination, fs::copy_options::none, copyError)) {
		error = copyError ? static_cast<DWORD>(copyError.value()) : ERROR_ACCESS_DENIED;
		std::error_code removeError;
		fs::remove(destination, removeError);
		return false;
	}

	uint64_t copiedSize = 0;
	uint8_t copiedHash[32];
	const bool copyMatches = HashFile(destination, copiedSize, copiedHash) &&
		copiedSize == size && std::memcmp(copiedHash, hash, 32) == 0;
	if (!copyMatches) {
		error = ERROR_CRC;
		std::error_code removeError;
		fs::remove(destination, removeError);
		return false;
	}

	std::error_code deleteError;
	if (!fs::remove(source, deleteError) || deleteError) {
		error = deleteError ? static_cast<DWORD>(deleteError.value()) : ERROR_ACCESS_DENIED;
		std::error_code removeError;
		fs::remove(destination, removeError);
		return false;
	}

	if (!VerifyMove(source, destination, size)) {
		error = ERROR_INTERNAL_ERROR;
		return false;
	}
	return true;
}

void Scan() {
	std::error_code error;
	const fs::path root(Widen(Paths::gameMods));
	if (!fs::is_directory(root, error) || error) {
		return;
	}

	const Entry* const entriesBegin = std::begin(CrimsonLegacyGDataTable::entries);
	const Entry* const entriesEnd = std::end(CrimsonLegacyGDataTable::entries);

	int moved = 0;
	int left = 0;
	int failed = 0;

	const std::wstring stamp = Timestamp();
	fs::path backupFolder;
	bool backupReady = false;

	auto process = [&](const fs::directory_entry& entry) {
		std::error_code entryError;
		if (!entry.is_regular_file(entryError) || entryError) {
			return;
		}

		const fs::path path = entry.path();
		const std::wstring filename = path.filename().wstring();

		std::string displayName;
		if (!NarrowAscii(filename, displayName)) {
			return;
		}
		const std::string name = LowerAscii(displayName);

		// TitleScreen copies these into the loose folder every launch.
		if (name == "crimsontitle_id900.pac" || name == "classictitle_id900.pac") {
			return;
		}

		const Entry* first = std::lower_bound(entriesBegin, entriesEnd, name,
			[](const Entry& entryValue, const std::string& value) { return std::strcmp(entryValue.name, value.c_str()) < 0; });
		if (first == entriesEnd || std::strcmp(first->name, name.c_str()) != 0) {
			return;
		}
		const Entry* last = first;
		while (last != entriesEnd && std::strcmp(last->name, name.c_str()) == 0) {
			++last;
		}

		const uint64_t size = fs::file_size(path, entryError);
		if (entryError) {
			Log("Legacy cleanup: couldn't read %s, leaving it", displayName.c_str());
			++failed;
			return;
		}

		bool sizeKnown = false;
		for (const Entry* entryPtr = first; entryPtr != last; ++entryPtr) {
			if (entryPtr->size == size) {
				sizeKnown = true;
				break;
			}
		}

		bool matched = false;
		uint8_t hash[32] = {};
		if (sizeKnown) {
			uint64_t hashedSize = 0;
			if (!HashFile(path, hashedSize, hash) || hashedSize != size) {
				Log("Legacy cleanup: couldn't read %s, leaving it", displayName.c_str());
				++failed;
				return;
			}
			for (const Entry* entryPtr = first; entryPtr != last; ++entryPtr) {
				if (entryPtr->size == size && std::memcmp(entryPtr->sha256, hash, 32) == 0) {
					matched = true;
					break;
				}
			}
		}

		if (!matched) {
			Log("Legacy cleanup: %s doesn't match a known Crimson copy, leaving it", displayName.c_str());
			++left;
			return;
		}

		if (!backupReady) {
			backupFolder = fs::path(BACKUP_ROOT) / stamp;
			std::error_code dirError;
			fs::create_directories(backupFolder, dirError);
			if (dirError) {
				std::string folderName;
				NarrowAscii(backupFolder.wstring(), folderName);
				Log("Legacy cleanup: couldn't create %s (%s), leaving %s", folderName.c_str(), dirError.message().c_str(), displayName.c_str());
				++failed;
				return;
			}
			backupReady = true;
		}

		const fs::path destination = backupFolder / path.filename();
		DWORD moveError = 0;
		if (!MoveToBackup(path, destination, size, hash, moveError)) {
			Log("Legacy cleanup: couldn't move %s (%lu), leaving it", displayName.c_str(), static_cast<unsigned long>(moveError));
			++failed;
			return;
		}

		++moved;
		std::string destinationName;
		NarrowAscii(destination.wstring(), destinationName);
		Log("Legacy cleanup: moved %s to %s", displayName.c_str(), destinationName.c_str());
	};

	fs::directory_iterator it(root, error);
	if (error) {
		Log("Legacy cleanup: couldn't scan %s (%s)", Paths::gameMods, error.message().c_str());
		return;
	}
	const fs::directory_iterator end;
	while (it != end) {
		process(*it);
		it.increment(error);
		if (error) {
			Log("Legacy cleanup: couldn't finish scanning %s (%s)", Paths::gameMods, error.message().c_str());
			break;
		}
	}

	Log("Legacy cleanup: %d moved, %d left, %d failed", moved, left, failed);
}

} // namespace

void Run() {
	try {
		Scan();
	} catch (...) {
		Log("Legacy cleanup: stopped after an unexpected error");
	}
}

} // namespace CrimsonLegacyCleanup
