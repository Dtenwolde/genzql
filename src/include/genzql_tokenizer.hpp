//===----------------------------------------------------------------------===//
//                         DuckDB
//
// genzql_tokenizer.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "duckdb/parser/peg/tokenizer/tokenizer.hpp"

namespace duckdb {

//! Handles what a grammar cannot: slang comments, apostrophes, emojis, filler words and words that are two tokens
class GenzqlTokenizer : public Tokenizer {
public:
	explicit GenzqlTokenizer(const PEGKeywordHelper &keyword_helper);

public:
	bool TokenizeInput(TokenizerBehavior &behavior) const override;

private:
	//! Rewrite the tokens from `first_token` on: drop filler, split ships and "sus", end statements at "periodt"
	void VibeCheckTokens(vector<MatcherToken> &tokens, idx_t first_token) const;
	MatcherToken MakeWord(string text, idx_t offset, idx_t length) const;
};

} // namespace duckdb
