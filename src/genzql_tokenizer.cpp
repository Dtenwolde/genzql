#include "genzql_tokenizer.hpp"

#include "genzql_slang.hpp"

namespace duckdb {

namespace {

//! Replaces slang the tokenizer trips over with blanks, byte for byte, so that every token keeps its position
class SlangEraser {
public:
	explicit SlangEraser(const string &sql) : sql(sql), result(sql) {
	}

	void Erase() {
		while (pos < sql.size()) {
			auto c = sql[pos];
			auto next = pos + 1 < sql.size() ? sql[pos + 1] : '\0';
			if (c == '\'') {
				SkipQuoted('\'', false);
			} else if (c == '"' || c == '`') {
				SkipQuoted(c, false);
			} else if ((c == 'e' || c == 'E') && next == '\'') {
				pos++;
				SkipQuoted('\'', true);
			} else if (c == '-' && next == '-') {
				pos = EndOfLine(pos);
			} else if (c == '/' && next == '*') {
				SkipBlockComment();
			} else if (c == '$') {
				SkipDollar();
			} else if (StringUtil::CharacterIsDigit(c)) {
				pos = EndOfWord(pos);
			} else if (IsWordCharacter(c)) {
				EraseWord();
			} else {
				pos++;
			}
		}
	}

	const string &sql;
	string result;
	//! Where a "no cap" comment starts that has no "on god"
	optional_idx unterminated_comment;

private:
	static bool IsWordCharacter(char c) {
		return c == '$' || Tokenizer::CharacterIsKeyword(c);
	}

	idx_t EndOfWord(idx_t start) const {
		auto end = start;
		while (end < sql.size() && IsWordCharacter(sql[end]) && !GenzSlang::DecorativeEmojiLength(sql, end)) {
			end++;
		}
		return end;
	}

	idx_t EndOfLine(idx_t start) const {
		auto end = sql.find_first_of("\r\n", start);
		return end == string::npos ? sql.size() : end;
	}

	void Blank(idx_t start, idx_t end) {
		for (idx_t i = start; i < end; i++) {
			if (!StringUtil::CharacterIsNewline(result[i])) {
				result[i] = ' ';
			}
		}
	}

	void SkipQuoted(char quote, bool backslash_escapes) {
		for (pos++; pos < sql.size(); pos++) {
			if (backslash_escapes && sql[pos] == '\\') {
				pos++;
			} else if (sql[pos] == quote) {
				// a doubled quote starts the next quoted part right away
				pos++;
				return;
			}
		}
	}

	void SkipBlockComment() {
		idx_t depth = 0;
		while (pos < sql.size()) {
			if (sql.compare(pos, 2, "/*") == 0) {
				depth++;
				pos += 2;
			} else if (sql.compare(pos, 2, "*/") == 0) {
				depth--;
				pos += 2;
				if (depth == 0) {
					return;
				}
			} else {
				pos++;
			}
		}
	}

	void SkipDollar() {
		auto tag_end = pos + 1;
		while (tag_end < sql.size() && Tokenizer::IsValidDollarTagCharacter(sql[tag_end])) {
			tag_end++;
		}
		auto starts_with_digit = pos + 1 < sql.size() && StringUtil::CharacterIsDigit(sql[pos + 1]);
		if (tag_end >= sql.size() || sql[tag_end] != '$' || starts_with_digit) {
			// a parameter
			pos = tag_end;
			return;
		}
		auto tag = sql.substr(pos, tag_end + 1 - pos);
		auto end = sql.find(tag, tag_end + 1);
		pos = end == string::npos ? sql.size() : end + tag.size();
	}

	//! Whether the words from `start` on are the given ones, on one line. Returns the end of the last word, or 0.
	idx_t MatchPhrase(idx_t start, const char *first, const char *second) const {
		auto first_end = EndOfWord(start);
		if (!StringUtil::CIEquals(sql.substr(start, first_end - start), first)) {
			return 0;
		}
		auto second_start = first_end;
		while (second_start < sql.size() && (sql[second_start] == ' ' || sql[second_start] == '\t')) {
			second_start++;
		}
		auto second_end = EndOfWord(second_start);
		if (!StringUtil::CIEquals(sql.substr(second_start, second_end - second_start), second)) {
			return 0;
		}
		return second_end;
	}

	//! "it's" and "ain't", with a straight or a curly apostrophe
	bool EraseApostrophe(idx_t start, const char *before, const char *after, const char *replacement) {
		for (auto &apostrophe : {"'", "\xE2\x80\x99"}) {
			auto text = string(before) + apostrophe + after;
			if (!StringUtil::CIEquals(sql.substr(start, text.size()), text)) {
				continue;
			}
			auto end = start + text.size();
			if (end < sql.size() && (IsWordCharacter(sql[end]) || sql[end] == '\'')) {
				continue;
			}
			Blank(start, end);
			string replacement_text(replacement);
			result.replace(start, replacement_text.size(), replacement_text);
			pos = end;
			return true;
		}
		return false;
	}

	void EraseBlockComment(idx_t start, idx_t body) {
		for (pos = body; pos < sql.size();) {
			if (!IsWordCharacter(sql[pos])) {
				pos++;
				continue;
			}
			auto end = MatchPhrase(pos, "on", "god");
			if (end) {
				Blank(start, end);
				pos = end;
				return;
			}
			pos = MaxValue(EndOfWord(pos), pos + 1);
		}
		Blank(start, sql.size());
		unterminated_comment = start;
	}

	void EraseWord() {
		auto start = pos;
		auto emoji_length = GenzSlang::DecorativeEmojiLength(sql, start);
		if (emoji_length) {
			Blank(start, start + emoji_length);
			pos = start + emoji_length;
			return;
		}
		if (EraseApostrophe(start, "it", "s", "its") || EraseApostrophe(start, "ain", "t", "aint")) {
			return;
		}
		if (MatchPhrase(start, "fr", "fr")) {
			pos = EndOfLine(start);
			Blank(start, pos);
			return;
		}
		auto comment_body = MatchPhrase(start, "no", "cap");
		if (comment_body) {
			EraseBlockComment(start, comment_body);
			return;
		}
		pos = EndOfWord(start);
	}

private:
	idx_t pos = 0;
};

//! Tokenizes the erased text on behalf of the behavior of the original text
class ErasedTokenizerBehavior : public TokenizerBehavior {
public:
	ErasedTokenizerBehavior(const string &erased_sql, TokenizerBehavior &inner)
	    : TokenizerBehavior(erased_sql), inner(inner) {
	}

	void PushToken(idx_t start, idx_t end, TokenType type, bool unterminated = false) override {
		Flush();
		if (sql.compare(start, end - start, inner.sql, start, end - start) != 0) {
			// the word itself was rewritten
			tokens.emplace_back(sql.substr(start, end - start), start, type, unterminated);
			return;
		}
		inner.PushToken(start, end, type, unterminated);
	}

	void OnStatementEnd(idx_t pos) override {
		Flush();
		inner.OnStatementEnd(pos);
	}

	void OnLastToken(const Tokenizer &tokenizer, TokenizeState state, string last_word, idx_t last_pos) override {
		Flush();
		inner.OnLastToken(tokenizer, state, std::move(last_word), last_pos);
	}

	TokenType GetTerminator() const override {
		return inner.GetTerminator();
	}

	//! Hand over the tokens the tokenizer added to this behavior directly
	void Flush() {
		for (auto &token : tokens) {
			inner.tokens.push_back(std::move(token));
		}
		tokens.clear();
	}

private:
	TokenizerBehavior &inner;
};

} // namespace

GenzqlTokenizer::GenzqlTokenizer(const PEGKeywordHelper &keyword_helper) : Tokenizer(keyword_helper) {
}

bool GenzqlTokenizer::TokenizeInput(TokenizerBehavior &behavior) const {
	SlangEraser eraser(behavior.sql);
	eraser.Erase();

	auto first_token = behavior.tokens.size();
	ErasedTokenizerBehavior erased_behavior(eraser.result, behavior);
	auto autocomplete = Tokenizer::TokenizeInput(erased_behavior);
	if (eraser.unterminated_comment.IsValid()) {
		// the comment comes before the terminator
		auto start = eraser.unterminated_comment.GetIndex();
		behavior.PushToken(start, behavior.sql.size(), TokenType::COMMENT, true);
		autocomplete = false;
	}
	erased_behavior.Flush();
	VibeCheckTokens(behavior.tokens, first_token);
	return autocomplete;
}

MatcherToken GenzqlTokenizer::MakeWord(string text, idx_t offset, idx_t length) const {
	auto type = keyword_helper.IsKeyword(text) ? TokenType::KEYWORD : TokenType::IDENTIFIER;
	MatcherToken token(std::move(text), offset, type);
	// the error points at what is in the query, not at the text the grammar matches
	token.length = length;
	return token;
}

static bool IsWord(const MatcherToken &token) {
	return token.type == TokenType::KEYWORD || token.type == TokenType::IDENTIFIER;
}

static bool Touches(const MatcherToken &left, const MatcherToken &right) {
	return left.offset + left.length == right.offset;
}

//! Whether the tokens at `i` are 6-7 written without spaces, and not a part of something longer such as 2026-6-7
static bool IsSixSeven(const vector<MatcherToken> &tokens, idx_t i, optional_ptr<const MatcherToken> previous) {
	if (i + 2 >= tokens.size() || tokens[i].text != "6" || tokens[i + 1].text != "-" || tokens[i + 2].text != "7") {
		return false;
	}
	if (!Touches(tokens[i], tokens[i + 1]) || !Touches(tokens[i + 1], tokens[i + 2])) {
		return false;
	}
	return !previous || previous->text != "-" || !Touches(*previous, tokens[i]);
}

//! Whether the next token is the first one of a statement
static bool StartsStatement(const vector<MatcherToken> &tokens) {
	for (idx_t i = tokens.size(); i > 0; i--) {
		if (tokens[i - 1].type != TokenType::COMMENT) {
			return tokens[i - 1].type == TokenType::TERMINATOR;
		}
	}
	return true;
}

void GenzqlTokenizer::VibeCheckTokens(vector<MatcherToken> &tokens, idx_t first_token) const {
	vector<MatcherToken> result;
	result.reserve(tokens.size());
	//! CASE expressions that are open: "periodt" ends them first
	idx_t case_depth = 0;
	for (idx_t i = first_token; i < tokens.size(); i++) {
		auto &token = tokens[i];
		if (token.type == TokenType::TERMINATOR) {
			case_depth = 0;
		}
		optional_ptr<const MatcherToken> previous;
		if (!result.empty()) {
			previous = result.back();
		}
		if (IsSixSeven(tokens, i, previous)) {
			result.push_back(MakeWord("6-7", token.offset, 3));
			i += 2;
			continue;
		}
		auto qualified = (previous && previous->text == ".") || (i + 1 < tokens.size() && tokens[i + 1].text == ".");
		if (!IsWord(token) || qualified) {
			result.push_back(std::move(token));
			continue;
		}
		idx_t prefix_length;
		if (GenzSlang::IsFiller(token.text)) {
			continue;
		}
		if (GenzSlang::IsShip(token.text, prefix_length)) {
			result.push_back(MakeWord(token.text.substr(0, prefix_length) + "-", token.offset, prefix_length));
			result.push_back(MakeWord(token.text.substr(prefix_length), token.offset + prefix_length,
			                          token.text.size() - prefix_length));
			continue;
		}
		if (StringUtil::CIEquals(token.text, "sus") && StartsStatement(result)) {
			// "sus x = 5" is "SET VARIABLE x = 5"
			result.push_back(MakeWord("SET", token.offset, 1));
			result.push_back(MakeWord("VARIABLE", token.offset + 1, token.length - 1));
			continue;
		}
		if (StringUtil::CIEquals(token.text, "case") || StringUtil::CIEquals(token.text, "vibe_check")) {
			case_depth++;
		} else if (StringUtil::CIEquals(token.text, "end") || StringUtil::CIEquals(token.text, "periodt")) {
			if (case_depth > 0) {
				case_depth--;
			} else if (StringUtil::CIEquals(token.text, "periodt")) {
				// the shell submits a statement once it ends in a terminator
				token.type = TokenType::TERMINATOR;
			}
		}
		result.push_back(std::move(token));
	}
	tokens.erase(tokens.begin() + NumericCast<int64_t>(first_token), tokens.end());
	for (auto &token : result) {
		tokens.push_back(std::move(token));
	}
}

} // namespace duckdb
