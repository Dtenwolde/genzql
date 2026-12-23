//===----------------------------------------------------------------------===//
//                         DuckDB
//
// genzql_slang.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "duckdb/common/array_ptr.hpp"
#include "duckdb/common/string.hpp"
#include "duckdb/common/vector.hpp"

namespace duckdb {

//! Where the slang can stand in a statement
enum class SlangPlace : uint8_t {
	//! Also behind an expression, so its first word is not an alias there
	ANYWHERE,
	//! At the start of a statement, as the kind of an object or as a type: never behind an expression
	STANDALONE
};

struct SlangEntry {
	//! The standard SQL phrase, separated by spaces
	const char *boomer;
	//! What it is called now: alternatives are separated by '|', the first one is what yassify() writes
	const char *genz;
	SlangPlace place = SlangPlace::ANYWHERE;
	//! The grammar rules the entry is limited to, separated by '|' (nullptr: every rule with the phrase)
	const char *rules = nullptr;
};

struct GenzSlang {
	//! The entries that are added to the grammar
	static array_ptr<const SlangEntry> Grammar();
	//! Slang for a combination of phrases, which the grammar gets to in another way
	static array_ptr<const SlangEntry> Combined();

	//! Slang that cannot name a column or a table without quotes
	static bool IsReserved(const string &word);
	//! Words that mean nothing: the tokenizer drops them
	static bool IsFiller(const string &word);
	//! Whether the word is a kind of join, such as "situationship". `prefix_length` is set to the length of
	//! "situation".
	static bool IsShip(const string &word, idx_t &prefix_length);

	//! The number of bytes of the decorative emoji at `pos`, with its modifiers, or 0
	static idx_t DecorativeEmojiLength(const string &text, idx_t pos);

	static vector<string> Alternatives(const SlangEntry &entry);
	static vector<string> Words(const string &phrase);
};

} // namespace duckdb
