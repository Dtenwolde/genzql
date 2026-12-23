#include "genzql_dialect.hpp"

#include "genzql_slang.hpp"
#include "genzql_tokenizer.hpp"

#include "duckdb/common/exception/parser_exception.hpp"
#include "duckdb/parser/parser.hpp"
#include "duckdb/parser/peg/parsed_grammar.hpp"
#include "duckdb/parser/peg/transformer/peg_transformer.hpp"
#include "duckdb/parser/statement/select_statement.hpp"

namespace duckdb {

namespace {

//! The rule of the entry with index i is SLANG_RULE_PREFIX + i: rule names are alphanumeric
constexpr const char *SLANG_RULE_PREFIX = "GenzSlang";
constexpr const char *HIDDEN_RULE_PREFIX = "GenzHidden";
//! Matches nothing: the tokenizer erases sparkles. "GenzSparkle?" keeps the place of a literal in its sequence.
constexpr const char *SPARKLE_RULE = "GenzSparkle";

string SlangRuleName(idx_t entry_idx) {
	return SLANG_RULE_PREFIX + to_string(entry_idx);
}

string QuoteWords(const string &phrase) {
	vector<string> literals;
	for (auto &word : GenzSlang::Words(phrase)) {
		literals.push_back("'" + word + "'");
	}
	return StringUtil::Join(literals, " ");
}

//! Writes a grammar expression back as text
class PEGPrinter {
public:
	//! `nested`: a sequence needs parentheses here
	static string Print(const PEGExpression &expression, bool nested) {
		switch (expression.type) {
		case PEGExpression::Type::LITERAL:
			return "'" + expression.text.GetString() + "'";
		case PEGExpression::Type::REFERENCE:
		case PEGExpression::Type::REGEX:
			return expression.text.GetString();
		case PEGExpression::Type::FUNCTION_CALL:
			return expression.text.GetString() + "(" + Print(expression.children[0], false) + ")";
		case PEGExpression::Type::CHOICE:
			return Join(expression, " / ", false);
		case PEGExpression::Type::SEQUENCE: {
			// a sequence of one element is a pair of parentheses
			auto text = Join(expression, " ", true);
			return nested || expression.children.size() == 1 ? "(" + text + ")" : text;
		}
		case PEGExpression::Type::OPTIONAL:
			return Print(expression.children[0], true) + "?";
		case PEGExpression::Type::REPEAT:
			return Print(expression.children[0], true) + "+";
		case PEGExpression::Type::OPTIONAL_REPEAT:
			return Print(expression.children[0], true) + "*";
		default:
			throw InternalException("Unrecognized PEG expression type");
		}
	}

private:
	static string Join(const PEGExpression &expression, const string &separator, bool nested) {
		vector<string> parts;
		for (auto &child : expression.children) {
			parts.push_back(Print(child, nested));
		}
		return StringUtil::Join(parts, separator);
	}
};

//! Teaches every rule of the host grammar the slang for its keywords. The transforms of the host find the children of
//! a rule by position, so a phrase becomes a reference to its slang rule, followed by a placeholder per extra word.
class GrammarRewriter {
public:
	GrammarRewriter(ParsedGrammar &grammar, BoomerPolicy policy) : grammar(grammar), policy(policy) {
		for (auto &entry : GenzSlang::Grammar()) {
			phrases.push_back(GenzSlang::Words(entry.boomer));
		}
	}

	void Rewrite() {
		if (policy != BoomerPolicy::BOOMERS_ONLY) {
			AddKeywords();
		}
		AddSlangRules();
		for (uint32_t i = 1; i < static_cast<uint32_t>(PEGRuleId::BUILTIN_COUNT); i++) {
			string rule_name = PEGRuleIdToString(static_cast<PEGRuleId>(i));
			if (!StringUtil::EndsWith(rule_name, "Keyword") || !IsKeywordList(rule_name)) {
				RewriteRule(rule_name);
			}
		}
	}

	//! Replace a rule and keep how it is transformed
	void ReplaceRule(const string &rule_name, const string &definition) {
		auto rule = grammar.GetRule(rule_name);
		if (!rule) {
			throw InternalException("genzql: the grammar has no rule %s", rule_name);
		}
		auto transform_process = rule->transform_process;
		auto collapsible = rule->collapsible;
		auto suppress_suggestions = rule->suppress_suggestions;
		auto expression_depth = rule->expression_depth;
		grammar.ReplaceRule(rule_name + " <- " + definition);
		grammar.SetTransformProcess(rule_name, std::move(transform_process), collapsible, suppress_suggestions);
		grammar.SetExpressionDepth(rule_name, expression_depth);
	}

private:
	static bool IsKeywordList(const string &rule_name) {
		static constexpr const char *KEYWORD_LISTS[] = {"ReservedKeyword", "UnreservedKeyword", "ColumnNameKeyword",
		                                                "FuncNameKeyword", "TypeNameKeyword",   "BareLabelKeyword"};
		for (auto &keyword_list : KEYWORD_LISTS) {
			if (rule_name == keyword_list) {
				return true;
			}
		}
		return false;
	}

	//! Words the host does not know are reserved, or can still be used as names
	void AddKeywords() {
		case_insensitive_set_t known;
		for (auto &rule_name :
		     {"ReservedKeyword", "UnreservedKeyword", "ColumnNameKeyword", "FuncNameKeyword", "TypeNameKeyword"}) {
			for (auto &keyword : grammar.GetRule(rule_name)->recipe.expression.children) {
				known.insert(keyword.text.GetString());
			}
		}
		vector<string> reserved;
		vector<string> unreserved;
		vector<string> bare_labels;
		for (auto &entry : GenzSlang::Grammar()) {
			for (auto &phrase : GenzSlang::Alternatives(entry)) {
				auto words = GenzSlang::Words(phrase);
				for (idx_t i = 0; i < words.size(); i++) {
					auto &word = words[i];
					if (Tokenizer::CharacterIsOperator(word[0]) || !known.insert(word).second) {
						continue;
					}
					auto literal = "'" + word + "'";
					if (GenzSlang::IsReserved(word)) {
						reserved.push_back(literal);
						continue;
					}
					unreserved.push_back(literal);
					if (!StartsPhrase(word)) {
						bare_labels.push_back(literal);
					}
				}
			}
		}
		for (auto &word : {"WHO", "THERE", "ERA", "CRUMBS"}) {
			auto literal = "'" + string(word) + "'";
			unreserved.push_back(literal);
			bare_labels.push_back(literal);
		}
		grammar.AddChoice("ReservedKeyword", StringUtil::Join(reserved, " / "));
		grammar.AddChoice("UnreservedKeyword", StringUtil::Join(unreserved, " / "));
		grammar.AddChoice("BareLabelKeyword", StringUtil::Join(bare_labels, " / "));
	}

	//! A word that starts a phrase can trail an expression, so it is no alias without AS
	static bool StartsPhrase(const string &word) {
		for (auto &entry : GenzSlang::Grammar()) {
			if (entry.place == SlangPlace::STANDALONE) {
				continue;
			}
			for (auto &phrase : GenzSlang::Alternatives(entry)) {
				if (StringUtil::CIEquals(GenzSlang::Words(phrase)[0], word)) {
					return true;
				}
			}
		}
		return false;
	}

	void AddSlangRules() {
		grammar.AddRule(string(SPARKLE_RULE) + " <- '✨'", nullptr, true);
		auto entries = GenzSlang::Grammar();
		for (idx_t i = 0; i < entries.size(); i++) {
			vector<string> choices;
			// what still parses, but is not suggested
			vector<string> hidden;
			if (policy != BoomerPolicy::BOOMERS_ONLY) {
				for (auto &alternative : GenzSlang::Alternatives(entries[i])) {
					auto &target = StringUtil::EndsWith(alternative, "-") ? hidden : choices;
					target.push_back(QuoteWords(alternative));
				}
			}
			// the slang goes first: "in the chat" starts with "in"
			auto &target = policy == BoomerPolicy::OK_BOOMER ? hidden : choices;
			target.push_back(QuoteWords(entries[i].boomer));
			if (!hidden.empty()) {
				auto hidden_rule = HIDDEN_RULE_PREFIX + to_string(i);
				grammar.AddRule(hidden_rule + " <- " + StringUtil::Join(hidden, " / "), nullptr, true);
				choices.push_back(std::move(hidden_rule));
			}
			grammar.AddRule(SlangRuleName(i) + " <- " + StringUtil::Join(choices, " / "));
		}
	}

	static bool AppliesTo(const SlangEntry &entry, const string &rule_name) {
		if (!entry.rules) {
			return true;
		}
		auto rules = StringUtil::Split(entry.rules, '|');
		return std::find(rules.begin(), rules.end(), rule_name) != rules.end();
	}

	//! The entry with the longest phrase that the literals from `children[start]` on spell
	optional_idx FindEntry(const vector<PEGExpression> &children, idx_t start, const string &rule_name) const {
		optional_idx result;
		auto entries = GenzSlang::Grammar();
		for (idx_t entry_idx = 0; entry_idx < entries.size(); entry_idx++) {
			auto &words = phrases[entry_idx];
			if (start + words.size() > children.size() || !AppliesTo(entries[entry_idx], rule_name)) {
				continue;
			}
			bool matches = true;
			for (idx_t i = 0; i < words.size() && matches; i++) {
				auto &child = children[start + i];
				matches = child.type == PEGExpression::Type::LITERAL && child.text.GetString() == words[i];
			}
			if (matches && (!result.IsValid() || words.size() > phrases[result.GetIndex()].size())) {
				result = entry_idx;
			}
		}
		return result;
	}

	bool RewriteExpression(PEGExpression &expression, const string &rule_name) {
		bool changed = false;
		auto &children = expression.children;
		for (idx_t i = 0; i < children.size(); i++) {
			auto entry_idx = FindEntry(children, i, rule_name);
			if (!entry_idx.IsValid()) {
				changed = RewriteExpression(children[i], rule_name) || changed;
				continue;
			}
			auto phrase_length = phrases[entry_idx.GetIndex()].size();
			if (expression.type != PEGExpression::Type::SEQUENCE && phrase_length > 1) {
				throw InternalException("genzql: the phrase in rule %s is not a sequence", rule_name);
			}
			children[i] = Reference(SlangRuleName(entry_idx.GetIndex()));
			for (idx_t word = 1; word < phrase_length; word++) {
				PEGExpression placeholder(PEGExpression::Type::OPTIONAL);
				placeholder.children.push_back(Reference(SPARKLE_RULE));
				children[i + word] = std::move(placeholder);
			}
			i += phrase_length - 1;
			changed = true;
		}
		return changed;
	}

	void RewriteRule(const string &rule_name) {
		auto rule = grammar.GetRule(rule_name);
		if (!rule || !rule->recipe.parameters.empty()) {
			return;
		}
		// a root to hold the expression, which can be a literal itself
		PEGExpression root(PEGExpression::Type::SEQUENCE);
		root.children.push_back(rule->recipe.expression);
		if (RewriteExpression(root, rule_name)) {
			ReplaceRule(rule_name, PEGPrinter::Print(root.children[0], false));
		}
	}

	PEGExpression Reference(const string &rule_name) {
		return PEGExpression(PEGExpression::Type::REFERENCE, string_heap.AddString(rule_name));
	}

private:
	ParsedGrammar &grammar;
	BoomerPolicy policy;
	StringHeap string_heap;
	//! The words of every entry
	vector<vector<string>> phrases;
};

//! Visits the slang rules in the parse result of a statement
class SlangVisitor {
public:
	virtual ~SlangVisitor() = default;

	void Visit(ParseResult &parse_result) {
		switch (parse_result.type) {
		case ParseResultType::LIST:
			if (StringUtil::StartsWith(parse_result.Name(), SLANG_RULE_PREFIX)) {
				auto entry_idx = std::stoull(parse_result.Name().substr(string(SLANG_RULE_PREFIX).size()));
				VisitSlang(GenzSlang::Grammar()[entry_idx], parse_result);
				return;
			}
			VisitAll(parse_result.Cast<ListParseResult>().GetChildren());
			LeaveRule(parse_result);
			return;
		case ParseResultType::REPEAT:
			VisitAll(parse_result.Cast<RepeatParseResult>().GetChildren());
			return;
		case ParseResultType::OPTIONAL: {
			auto &optional_result = parse_result.Cast<OptionalParseResult>();
			if (optional_result.HasResult()) {
				Visit(optional_result.GetResult());
			}
			return;
		}
		case ParseResultType::CHOICE:
			Visit(parse_result.Cast<ChoiceParseResult>().GetResult());
			return;
		default:
			return;
		}
	}

protected:
	virtual void VisitSlang(const SlangEntry &entry, ParseResult &parse_result) = 0;
	virtual void LeaveRule(ParseResult &parse_result) {
	}

private:
	template <class CHILDREN>
	void VisitAll(CHILDREN children) {
		for (auto &child : children) {
			Visit(child.get());
		}
	}
};

//! Raises an error for the first phrase of a statement that is standard SQL
class BoomerDetector : public SlangVisitor {
protected:
	void VisitSlang(const SlangEntry &entry, ParseResult &parse_result) override {
		vector<string> words;
		CollectWords(parse_result, words);
		auto phrase = StringUtil::Join(words, " ");
		// nobody is that young: operators are fine
		if (Tokenizer::CharacterIsOperator(entry.boomer[0]) || entry.boomer[0] == ':' ||
		    !StringUtil::CIEquals(phrase, entry.boomer)) {
			return;
		}
		auto slang = StringUtil::Replace(GenzSlang::Alternatives(entry)[0], "-", "ship");
		throw ParserException(parse_result.GetLocation(), "ok boomer. \"%s\" is cheugy, it's \"%s\" now", phrase,
		                      slang);
	}

private:
	static void CollectWords(ParseResult &parse_result, vector<string> &words) {
		switch (parse_result.type) {
		case ParseResultType::KEYWORD:
			words.push_back(parse_result.Cast<KeywordParseResult>().keyword);
			return;
		case ParseResultType::LIST:
			for (auto &child : parse_result.Cast<ListParseResult>().GetChildren()) {
				CollectWords(child.get(), words);
			}
			return;
		case ParseResultType::CHOICE:
			CollectWords(parse_result.Cast<ChoiceParseResult>().GetResult(), words);
			return;
		default:
			return;
		}
	}
};

//! Remembers the phrases that have slang
class BoomerCollector : public SlangVisitor {
public:
	explicit BoomerCollector(BoomerPhrases &phrases) : phrases(phrases) {
	}

protected:
	void VisitSlang(const SlangEntry &entry, ParseResult &parse_result) override {
		phrases.slang.emplace(parse_result.GetLocation().offset, entry);
	}

	void LeaveRule(ParseResult &parse_result) override {
		if (parse_result.Name() == "IsLiteral") {
			phrases.is_tests.insert(parse_result.GetLocation().offset);
		} else if (parse_result.Name() == "QualifiedSimpleType") {
			phrases.types.insert(parse_result.GetLocation().offset);
		}
	}

private:
	BoomerPhrases &phrases;
};

//! Where the statements that this thread parses report their phrases
thread_local optional_ptr<BoomerPhrases> active_phrases; // NOLINT: every thread has its own

arena_ptr<TransformResultValue> TransformSixSeven(PEGTransformer &transformer, ParseResult &) {
	auto parser = Parser::GetBuiltinParser();
	auto expressions = parser.ParseExpressionList("CASE WHEN random() < 0.5 THEN 6 ELSE 7 END");
	return transformer.MakeResult<unique_ptr<ParsedExpression>>(std::move(expressions[0]));
}

arena_ptr<TransformResultValue> TransformWhoAllOverThere(PEGTransformer &transformer, ParseResult &) {
	auto parser = Parser::GetBuiltinParser();
	parser.ParseQuery("SHOW TABLES");
	auto &select = parser.statements[0]->Cast<SelectStatement>();
	return transformer.MakeResult<unique_ptr<QueryNode>>(std::move(select.node));
}

template <arena_ptr<TransformResultValue> (*FUNCTION)(PEGTransformer &, ParseResult &)>
arena_ptr<TransformProcess> StartTransform(PEGTransformer &transformer, ParseResult &parse_result) {
	return transformer.MakeProcess<FinalizeTransformProcess>(transformer, parse_result, FUNCTION);
}

//! Calls a function with the parse result of every statement, before the statement is transformed
void VisitStatements(ParsedGrammar &grammar, void (*visit)(ParseResult &)) {
	auto statement_process = grammar.GetRule("Statement")->transform_process;
	grammar.SetTransformProcess("Statement",
	                            [statement_process, visit](PEGTransformer &transformer, ParseResult &parse_result) {
		                            visit(parse_result);
		                            return statement_process(transformer, parse_result);
	                            });
}

} // namespace

GenzqlDialect::GenzqlDialect(BoomerPolicy policy)
    : DialectExtension(policy == BoomerPolicy::OK_BOOMER ? NAME : TOLERANT_NAME), policy(policy) {
}

void GenzqlDialect::ApplyGrammarChanges(GrammarChangesInput &input) {
	auto &grammar = input.parsed_grammar;
	GrammarRewriter rewriter(grammar, policy);
	// "in my flop era" is USE flop
	rewriter.ReplaceRule("UseStatement", "'USE' UseTarget 'ERA'?");
	// a rule of its own: AND and LEFT are not the standard SQL phrases here
	grammar.AddRule("GenzNoCrumbs <- 'AND' 'LEFT' 'NO' 'CRUMBS'");
	rewriter.ReplaceRule("TruncateStatement", "'TRUNCATE' 'TABLE'? BaseTableName TruncateOptions? GenzNoCrumbs?");
	rewriter.Rewrite();

	rewriter.ReplaceRule("TopLevelStatement", "Statement? ('PERIODT'+ / ';'+ / EndOfInput)");
	// "main character (id)" is a primary key, not a column "main" of type CHARACTER(id)
	grammar.PrependChoice("CreateTableColumnElement", "CreateTableConstraint");
	grammar.PrependChoice("AlterTableOptions", "AddConstraint");

	grammar.AddRule("GenzSixSeven <- '6-7'", StartTransform<TransformSixSeven>);
	grammar.PrependChoice("SingleExpression", "GenzSixSeven");
	grammar.AddRule("GenzWhoAllOverThere <- 'WHO' 'ALL' 'OVER' 'THERE'", StartTransform<TransformWhoAllOverThere>);
	grammar.PrependChoice("DescribeStatement", "GenzWhoAllOverThere");

	if (policy == BoomerPolicy::OK_BOOMER) {
		VisitStatements(grammar, [](ParseResult &parse_result) { BoomerDetector().Visit(parse_result); });
	}
}

void BoomerDialect::ApplyGrammarChanges(GrammarChangesInput &input) {
	GrammarRewriter(input.parsed_grammar, BoomerPolicy::BOOMERS_ONLY).Rewrite();
	VisitStatements(input.parsed_grammar, [](ParseResult &parse_result) {
		if (active_phrases) {
			BoomerCollector(*active_phrases).Visit(parse_result);
		}
	});
}

BoomerPhrases BoomerDialect::FindPhrases(const ClientContext &context, const string &sql) {
	BoomerPhrases result;
	auto options = ParserOptions::Builtin();
	options.compiled_grammar = GetCompiledGrammar(context);
	Parser parser(options);
	active_phrases = result;
	try {
		parser.ParseQuery(sql);
	} catch (...) {
		active_phrases = nullptr;
		throw;
	}
	active_phrases = nullptr;
	return result;
}

unique_ptr<Tokenizer> GenzqlDialect::CreateTokenizer(CreateTokenizerInput &input) {
	return make_uniq<GenzqlTokenizer>(input.keyword_helper);
}

} // namespace duckdb
