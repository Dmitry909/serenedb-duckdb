#include "duckdb/common/enums/file_compression_type.hpp"
#include "duckdb/common/file_name_extensions.hpp"
#include "duckdb/common/path.hpp"
#include "duckdb/common/string_util.hpp"
#include "duckdb/common/exception.hpp"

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
	} else if (compression == "none" || compression == "null" || compression.empty()) {
		compression = "uncompressed";
	}
}

bool FileCompressionType::operator==(const FileCompressionType &other) const {
	return compression == other.compression;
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

std::string_view FilePathWithoutQuery(std::string_view path) {
	if (Path::IsRemote(path) || path.starts_with("file:/")) {
		return path.substr(0, path.find_first_of("?#"));
	}
	return path;
}

FileNameExtensions ParseFileNameExtensions(std::string_view path) {
	path = FilePathWithoutQuery(path);
	auto authority = path.find("://");
	if (authority != string::npos && (Path::IsRemote(path) || path.starts_with("file://")) &&
	    path.find('/', authority + 3) == string::npos) {
		return {};
	}
	auto name = path.substr(path.find_last_of("/\\") + 1);
	auto dot = name.rfind('.');
	if (dot == string::npos) {
		return {};
	}
	auto extension = StringUtil::Lower(name.substr(dot + 1));
	if (extension != "gz" && extension != "zst") {
		return {std::move(extension), FileCompressionType::UNCOMPRESSED};
	}
	auto compression = extension == "gz" ? FileCompressionType::GZIP : FileCompressionType::ZSTD;
	name = name.substr(0, dot);
	dot = name.rfind('.');
	return {dot == string::npos ? string() : StringUtil::Lower(name.substr(dot + 1)), std::move(compression)};
}

bool IsFileCompressed(string path, const FileCompressionType &type) {
	return type.IsCompressed() && ParseFileNameExtensions(path).compression == type;
}

void AppendCompressionExtension(string &extension, const FileCompressionType &type) {
	if ((type == FileCompressionType::GZIP || type == FileCompressionType::ZSTD) &&
	    !IsFileCompressed(extension, type)) {
		extension += CompressionExtensionFromType(type);
	}
}

} // namespace duckdb
