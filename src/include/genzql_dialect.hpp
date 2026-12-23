//===----------------------------------------------------------------------===//
//                         DuckDB
//
// genzql_dialect.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "genzql_slang.hpp"

#include "duckdb/common/map.hpp"
#include "duckdb/common/set.hpp"
#include "duckdb/parser/peg/dialect_extension.hpp"

namespace duckdb {

enum class BoomerPolicy : uint8_t {
	//! A standard phrase that has a slang version is an error
	OK_BOOMER,
	//! Standard SQL still parses, next to the slang
	TOLERATE,
	//! There is no slang: the slang rules only mark the phrases that have it
	BOOMERS_ONLY
};

class GenzqlDialect : public DialectExtension {
public:
	static constexpr const char *NAME = "genzql";
	static constexpr const char *TOLERANT_NAME = "genzql_unc";

public:
	explicit GenzqlDialect(BoomerPolicy policy);

	void ApplyGrammarChanges(GrammarChangesInput &input) override;
	unique_ptr<Tokenizer> CreateTokenizer(CreateTokenizerInput &input) override;

private:
	BoomerPolicy policy;
};

//! What yassify() needs to know about standard SQL, by offset in the query
struct BoomerPhrases {
	map<idx_t, reference<const SlangEntry>> slang;
	//! The tests of the form IS [NOT] literal
	set<idx_t> is_tests;
	//! The types that are looked up in the catalog
	set<idx_t> types;
};

//! Standard SQL with a grammar that knows which phrases have slang. It is not registered: only yassify() uses it.
class BoomerDialect : public DialectExtension {
public:
	BoomerDialect() : DialectExtension("genzql_boomer") {
	}

	void ApplyGrammarChanges(GrammarChangesInput &input) override;

	BoomerPhrases FindPhrases(const ClientContext &context, const string &sql);
};

} // namespace duckdb
