//===----------------------------------------------------------------------===//
//                         DuckDB
//
// duckdb/common/enums/file_compression_type.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "duckdb/common/constants.hpp"
#include "duckdb/common/string.hpp"

namespace duckdb {

//! FileCompressionType represents a file compression scheme by its name (e.g. "gzip"), so extensions can register
//! their own compression filesystems in addition to the built-in ones
class FileCompressionType {
public:
	//! Creates an UNCOMPRESSED compression type
	DUCKDB_API FileCompressionType();
	//! Creates a compression type from a string, normalizing known aliases (e.g. "infer" -> auto detection)
	DUCKDB_API FileCompressionType(string compression); // NOLINT: allow implicit conversion from string
	DUCKDB_API static FileCompressionType ParseReadOption(const string &value);
	static constexpr idx_t MAGIC_SIZE = 4;
	DUCKDB_API static FileCompressionType FromMagic(std::string_view prefix);
	DUCKDB_API void SetReadOption(const string &value, bool &specified);

	//! Detect the compression type based on the file name
	DUCKDB_API static const FileCompressionType AUTO_DETECT;
	//! No compression
	DUCKDB_API static const FileCompressionType UNCOMPRESSED;
	//! Built-in compression types
	DUCKDB_API static const FileCompressionType GZIP;
	DUCKDB_API static const FileCompressionType ZSTD;

public:
	DUCKDB_API bool operator==(const FileCompressionType &other) const;
	DUCKDB_API bool operator!=(const FileCompressionType &other) const;
	//! Whether this refers to an actual compression scheme (i.e. not uncompressed and not auto-detection)
	DUCKDB_API bool IsCompressed() const;
	DUCKDB_API bool IsUncompressed() const;
	DUCKDB_API bool IsAutoDetect() const;
	//! The canonical (lower-case) name of the compression scheme, e.g. "gzip"
	DUCKDB_API const string &ToString() const;

private:
	string compression;
};

DUCKDB_API string CompressionExtensionFromType(const FileCompressionType &type);

struct FileNameExtensions {
	string format;
	FileCompressionType compression;
};

DUCKDB_API FileNameExtensions ParseFileNameExtensions(const string &path);

DUCKDB_API bool IsFileCompressed(string path, const FileCompressionType &type);

} // namespace duckdb
