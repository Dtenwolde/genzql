#include "genzql_dialect.hpp"
#include "genzql_functions.hpp"
#include "genzql_slang.hpp"

#include "duckdb/parser/parser.hpp"
#include "duckdb/parser/peg/keyword_helper/duckdb_keyword_helper.hpp"
#include "duckdb/parser/peg/tokenizer/tokenizer.hpp"

namespace duckdb {

namespace {

class YassifyTokenizerBehavior : public TokenizerBehavior {
public:
	using TokenizerBehavior::TokenizerBehavior;

	void OnStatementEnd(idx_t pos) override {
		tokens.emplace_back(";", pos, TokenType::TERMINATOR);
	}
};

//! Replaces the phrases of a query by slang, and keeps everything else as it is
class Yassifier {
public:
	Yassifier(const string &sql, const BoomerPhrases &phrases) : sql(sql), phrases(phrases), behavior(sql) {
		Tokenizer tokenizer(DuckDBKeywordHelper::Instance());
		tokenizer.TokenizeInput(behavior);
		// the terminator has no text
		behavior.tokens.pop_back();
	}

	string Yassify() {
		auto &tokens = behavior.tokens;
		idx_t position = 0;
		for (idx_t i = 0; i < tokens.size();) {
			AppendTrivia(sql.substr(position, tokens[i].offset - position));
			i += AppendTokens(i);
			auto &last_token = tokens[i - 1];
			position = last_token.offset + last_token.length;
		}
		AppendTrivia(sql.substr(position));
		return result;
	}

private:
	bool TokenIs(idx_t i, const string &text) const {
		return i < behavior.tokens.size() && StringUtil::CIEquals(behavior.tokens[i].text, text);
	}

	//! Whether SET VARIABLE stands at token `i`, and not SET for a setting called "variable"
	bool StartsAssignment(idx_t i) const {
		auto starts_statement = i == 0 || behavior.tokens[i - 1].type == TokenType::TERMINATOR;
		return starts_statement && TokenIs(i, "SET") && TokenIs(i + 1, "VARIABLE") && !TokenIs(i + 2, "=") &&
		       !TokenIs(i + 2, "TO");
	}

	//! Appends what stands at token `i`, and returns how many tokens that are
	idx_t AppendTokens(idx_t i) {
		auto &token = behavior.tokens[i];
		if (phrases.is_tests.count(token.offset) > 0) {
			idx_t null_token = TokenIs(i + 1, "NOT") ? i + 2 : i + 1;
			if (TokenIs(null_token, "NULL")) {
				AppendSlang(null_token == i + 1 ? "ghosted" : "texted back");
				return null_token + 1 - i;
			}
		}
		if (phrases.types.count(token.offset) > 0 && TokenIs(i, "DOUBLE") && !TokenIs(i + 1, ".")) {
			AppendSlang("drip");
			return 1;
		}
		if (StartsAssignment(i)) {
			AppendSlang("sus");
			return 2;
		}
		auto entry = phrases.slang.find(token.offset);
		if (entry == phrases.slang.end()) {
			// INTO has no slang, but "yeet INTO" is shouting
			auto text = TokenIs(i, "INTO") ? "into" : sql.substr(token.offset, token.length);
			Append(NeedsQuotes(token) ? "\"" + text + "\"" : text);
			return 1;
		}
		return AppendPhrase(i, entry->second.get());
	}

	idx_t AppendPhrase(idx_t i, const SlangEntry &entry) {
		auto word_count = GenzSlang::Words(entry.boomer).size();
		// LEFT [OUTER] JOIN is a single word: "situation-" and "ship"
		auto join = TokenIs(i + word_count, "OUTER") ? i + word_count + 1 : i + word_count;
		for (auto &slang : GenzSlang::Alternatives(entry)) {
			if (!StringUtil::EndsWith(slang, "-")) {
				AppendSlang(slang);
				return word_count;
			}
			if (TokenIs(join, "JOIN")) {
				AppendSlang(slang.substr(0, slang.size() - 1) + "ship");
				return join + 1 - i;
			}
		}
		throw InternalException("genzql has no slang for %s here", entry.boomer);
	}

	//! A name in the query that is slang would not be a name any more
	static bool NeedsQuotes(const MatcherToken &token) {
		idx_t prefix_length;
		return (token.type == TokenType::KEYWORD || token.type == TokenType::IDENTIFIER) &&
		       (GenzSlang::IsReserved(token.text) || GenzSlang::IsFiller(token.text) ||
		        GenzSlang::IsShip(token.text, prefix_length));
	}

	static bool NeedsSpaceBehind(char c) {
		return !StringUtil::CharacterIsSpace(c) && c != '(' && c != '[' && c != '.';
	}

	static bool NeedsSpaceBefore(char c) {
		return !StringUtil::CharacterIsSpace(c) && c != '(' && c != ')' && c != '[' && c != ']' && c != ',' &&
		       c != ';' && c != '.';
	}

	//! Text that is not in the query, so it can need spaces around it
	void AppendSlang(const string &slang) {
		if (!result.empty() && NeedsSpaceBehind(result.back())) {
			result += " ";
		}
		result += slang;
		behind_slang = true;
	}

	void Append(const string &text) {
		if (behind_slang && !text.empty() && NeedsSpaceBefore(text[0])) {
			result += " ";
		}
		result += text;
		behind_slang = false;
	}

	//! The text between two tokens: whitespace and comments
	void AppendTrivia(const string &trivia) {
		idx_t pos = 0;
		while (pos < trivia.size()) {
			if (trivia.compare(pos, 2, "--") == 0) {
				auto end = MinValue<idx_t>(trivia.find('\n', pos), trivia.size());
				AppendSlang("fr fr");
				Append(trivia.substr(pos + 2, end - pos - 2));
				pos = end;
			} else if (trivia.compare(pos, 2, "/*") == 0) {
				AppendSlang("no cap");
				pos += 2;
			} else if (trivia.compare(pos, 2, "*/") == 0) {
				AppendSlang("on god");
				pos += 2;
			} else {
				Append(trivia.substr(pos++, 1));
			}
		}
	}

private:
	const string &sql;
	const BoomerPhrases &phrases;
	YassifyTokenizerBehavior behavior;
	string result;
	bool behind_slang = false;
};

} // namespace

string GenzqlFunctions::Yassify(const ClientContext &context, BoomerDialect &dialect, const string &query) {
	auto sql = Parser::NormalizeSQLString(query);
	auto phrases = dialect.FindPhrases(context, sql);
	return Yassifier(sql, phrases).Yassify();
}

} // namespace duckdb
