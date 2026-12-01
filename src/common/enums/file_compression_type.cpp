#include "duckdb/common/enums/file_compression_type.hpp"
#include "duckdb/common/string_util.hpp"
#include "duckdb/common/exception.hpp"
#include "duckdb/common/exception/binder_exception.hpp"
#include "duckdb/common/path.hpp"

namespace duckdb {

const FileCompressionType FileCompressionType::AUTO_DETECT = FileCompressionType("auto_detect");
const FileCompressionType FileCompressionType::UNCOMPRESSED = FileCompressionType("uncompressed");
const FileCompressionType FileCompressionType::GZIP = FileCompressionType("gzip");
const FileCompressionType FileCompressionType::ZSTD = FileCompressionType("zstd");

// note: the constructors and predicates below use string literals instead of the constants above, as they can run
// during static initialization of globals in other translation units (e.g. FileFlags), before the constants are
// initialized
FileCompressionType::FileCompressionType() : compression("uncompressed") {
}

FileCompressionType::FileCompressionType(string compression_p) : compression(std::move(compression_p)) {
	compression = StringUtil::Lower(compression);
	if (compression == "infer" || compression == "auto") {
		compression = "auto_detect";
	} else if (compression == "none" || compression.empty()) {
		compression = "uncompressed";
	}
}

bool FileCompressionType::operator==(const FileCompressionType &other) const {
	return compression == other.compression;
}

FileCompressionType FileCompressionType::ParseReadOption(const string &value) {
	FileCompressionType type(value);
	if (type.IsCompressed() && type != GZIP && type != ZSTD) {
		throw BinderException("Unsupported file_compression '%s' (expected auto, none, gzip or zstd)", value);
	}
	return type;
}

void FileCompressionType::SetReadOption(const string &value, bool &specified) {
	FileCompressionType type(value);
	if (specified && *this != type) {
		throw BinderException("compression and file_compression must specify the same codec");
	}
	*this = std::move(type);
	specified = true;
}

FileCompressionType FileCompressionType::FromMagic(std::string_view prefix) {
	if (prefix.starts_with("\x1f\x8b")) {
		return GZIP;
	}
	if (prefix.starts_with("\x28\xb5\x2f\xfd") ||
	    (prefix.size() >= MAGIC_SIZE && (static_cast<uint8_t>(prefix[0]) & 0xf0) == 0x50 &&
	     prefix.substr(1, 3) == "\x2a\x4d\x18")) {
		return ZSTD;
	}
	return UNCOMPRESSED;
}

bool FileCompressionType::operator!=(const FileCompressionType &other) const {
	return compression != other.compression;
}

bool FileCompressionType::IsCompressed() const {
	return !IsUncompressed() && !IsAutoDetect();
}

bool FileCompressionType::IsUncompressed() const {
	return compression == "uncompressed";
}

bool FileCompressionType::IsAutoDetect() const {
	return compression == "auto_detect";
}

const string &FileCompressionType::ToString() const {
	return compression;
}

string CompressionExtensionFromType(const FileCompressionType &type) {
	if (type == FileCompressionType::GZIP) {
		return ".gz";
	}
	if (type == FileCompressionType::ZSTD) {
		return ".zst";
	}
	throw NotImplementedException("Compression Extension of file compression type is not implemented");
}

FileNameExtensions ParseFileNameExtensions(const string &path) {
	std::string_view name(path);
	if (Path::IsRemote(name)) {
		name = name.substr(0, name.find_first_of("?#"));
		const auto start = name.find('/', name.find("://") + 3);
		if (start == name.npos) {
			return {};
		}
		name.remove_prefix(start + 1);
	}
#ifdef _WIN32
	name.remove_prefix(name.find_last_of("/\\") + 1);
#else
	name.remove_prefix(name.rfind('/') + 1);
#endif
	auto dot = name.rfind('.');
	if (dot == name.npos) {
		return {};
	}
	FileNameExtensions result;
	result.format = StringUtil::Lower(string(name.substr(dot + 1)));
	if (result.format == "gz" || result.format == "zst") {
		result.compression = result.format == "gz" ? FileCompressionType::GZIP : FileCompressionType::ZSTD;
		name = name.substr(0, dot);
		dot = name.rfind('.');
		result.format = dot == name.npos ? string() : StringUtil::Lower(string(name.substr(dot + 1)));
	}
	return result;
}

bool IsFileCompressed(string path, const FileCompressionType &type) {
	return type.IsCompressed() && ParseFileNameExtensions(path).compression == type;
}

} // namespace duckdb
