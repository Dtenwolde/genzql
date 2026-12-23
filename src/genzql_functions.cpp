#include "genzql_functions.hpp"

#include "genzql_dialect.hpp"
#include "genzql_slang.hpp"

#include "duckdb/catalog/catalog.hpp"
#include "duckdb/catalog/catalog_entry/aggregate_function_catalog_entry.hpp"
#include "duckdb/catalog/catalog_entry/schema_catalog_entry.hpp"
#include "duckdb/catalog/default/default_functions.hpp"
#include "duckdb/catalog/default/default_table_functions.hpp"
#include "duckdb/common/vector_operations/unary_executor.hpp"
#include "duckdb/function/scalar_function.hpp"
#include "duckdb/function/table_function.hpp"
#include "duckdb/main/extension/extension_loader.hpp"
#include "duckdb/main/extension_callback_manager.hpp"
#include "duckdb/parser/parser.hpp"
#include "duckdb/parser/sql_statement.hpp"
#include "duckdb/planner/expression/bound_function_expression.hpp"

namespace duckdb {

namespace {

const DefaultMacro GENZ_MACROS[] = {
    // caps
    {DEFAULT_SCHEMA, "no_cap", "(s) AS lower(s)"},
    {DEFAULT_SCHEMA, "all_cap", "(s) AS upper(s)"},
    {DEFAULT_SCHEMA, "spongebob",
     "(s) AS array_to_string([CASE WHEN i % 2 = 0 THEN upper(s[i]) ELSE lower(s[i]) END FOR i IN range(1, length(s) + "
     "1)], '')"},
    {DEFAULT_SCHEMA, "clapback", "(s) AS replace(s, ' ', ' 👏 ')"},
    {DEFAULT_SCHEMA, "uwuify",
     "(s) AS regexp_replace(regexp_replace(s, '[rl]', 'w', 'g'), '[RL]', 'W', 'g') || ' uwu'"},
    // a person's rizz and aura are what they are: the same value has the same score everywhere
    {DEFAULT_SCHEMA, "rizz", "(x) AS (hash(x) % 101)::INTEGER"},
    {DEFAULT_SCHEMA, "aura", "(x) AS ((hash(x) % 201)::INTEGER - 100) * 100"},
    {DEFAULT_SCHEMA, "fanum_tax", "(amount, rate := 0.3) AS amount * (1 - rate)"},
    {DEFAULT_SCHEMA, "generation",
     "(born) AS CASE WHEN born IS NULL THEN NULL WHEN year(born) < 1946 THEN 'ancient' WHEN year(born) < 1965 THEN "
     "'boomer' WHEN year(born) < 1981 THEN 'gen x' WHEN year(born) < 1997 THEN 'millennial' WHEN year(born) < 2013 "
     "THEN 'gen z' ELSE 'gen alpha' END"},
    {DEFAULT_SCHEMA, "is_unc", "(born) AS year(born) < 1997"},
    {DEFAULT_SCHEMA, "crash_out", "(reason) AS error(reason)"},
    // count_if is registered as "w"
    {DEFAULT_SCHEMA, "l", "(condition) AS count_if(NOT condition)"},
    {nullptr, nullptr, nullptr}};

const DefaultTableMacro SLOPAGANDA = {DEFAULT_SCHEMA, "slopaganda", {"claims", nullptr}, {{nullptr, nullptr}}, R"(
WITH slop AS (
	SELECT
		['besties agree that', 'scientists confirm that', 'doctors hate it, but', 'they do not want you to know that',
		 'my manifestation coach says that', 'according to a study i did not read,', 'breaking:'] AS openers,
		['joins are mid', 'indexes cause aura loss', 'NULL is just a mindset', 'yeeting daily adds 5 years to your life',
		 'your ex still uses CSV', 'window functions are a psyop', 'normalization is cheugy',
		 'the query planner is in its flop era', 'full table scans build character'] AS takes,
		['trust me bro', 'a podcast', 'my cousin', 'a deleted tweet', 'it came to me in a dream', 'an AI overview',
		 'vibes'] AS sources
)
SELECT
	id,
	(1 + floor(random() * 99))::INTEGER || '% of the time, ' || openers[1 + floor(random() * len(openers))::INTEGER] ||
		' ' || takes[1 + floor(random() * len(takes))::INTEGER] AS claim,
	sources[1 + floor(random() * len(sources))::INTEGER] AS source,
	round(0.95 + random() * 0.05, 2) AS confidence
FROM slop, range(1, claims + 1) t(id)
)"};

struct AggregateAlias {
	const char *name;
	const char *alias;
};

constexpr AggregateAlias GENZ_AGGREGATES[] = {
    {"max", "goat"},          {"min", "flop"},       {"avg", "mid"},         {"median", "npc"},
    {"count_if", "w"},        {"arg_max", "goated"}, {"arg_min", "flopped"}, {"string_agg", "yap_sesh"},
    {"any_value", "hot_take"}};

void RegisterAggregateAliases(ExtensionLoader &loader) {
	auto &db = loader.GetDatabaseInstance();
	auto transaction = CatalogTransaction::GetSystemTransaction(db);
	auto &schema = Catalog::GetSystemCatalog(db).GetSchema(transaction, Identifier::DefaultSchema());
	for (auto &alias : GENZ_AGGREGATES) {
		auto entry = schema.GetEntry(transaction, CatalogType::AGGREGATE_FUNCTION_ENTRY, Identifier(alias.name));
		if (!entry) {
			throw InvalidInputException("genzql needs the aggregate function \"%s\": load core_functions first",
			                            alias.name);
		}
		auto functions = entry->Cast<AggregateFunctionCatalogEntry>().functions;
		functions.SetName(Identifier(alias.alias));
		loader.RegisterFunction(std::move(functions));
	}
}

struct YassifyInfo : public ScalarFunctionInfo {
	BoomerDialect dialect;
};

void YassifyFunction(DataChunk &args, ExpressionState &state, Vector &result) {
	auto &context = state.GetContext();
	auto &info = state.expr.Cast<BoundFunctionExpression>().Function().GetExtraFunctionInfo().Cast<YassifyInfo>();
	UnaryExecutor::Execute<string_t, string_t>(args.data[0], result, args.size(), [&](string_t sql) {
		return StringVector::AddString(result, GenzqlFunctions::Yassify(context, info.dialect, sql.GetString()));
	});
}

//! Parses genzql and writes the statements back as standard SQL
void TranslateForUncFunction(DataChunk &args, ExpressionState &state, Vector &result) {
	auto &context = state.GetContext();
	auto dialect = ExtensionCallbackManager::Get(context).GetDialectExtension(GenzqlDialect::TOLERANT_NAME);
	if (!dialect) {
		throw InternalException("The genzql dialect is not registered");
	}
	auto options = ParserOptions::Builtin();
	options.compiled_grammar = dialect->GetCompiledGrammar(context);
	UnaryExecutor::Execute<string_t, string_t>(args.data[0], result, args.size(), [&](string_t sql) {
		Parser parser(options);
		parser.ParseQuery(sql.GetString());
		vector<string> statements;
		for (auto &statement : parser.statements) {
			auto text = statement->ToString();
			// only some statements end in a semicolon
			StringUtil::RTrim(text, ";");
			statements.push_back(std::move(text));
		}
		return StringVector::AddString(result, StringUtil::Join(statements, "; "));
	});
}

struct UrbanDictionaryState : public GlobalTableFunctionState {
	vector<pair<string, string>> definitions;
	idx_t offset = 0;
};

unique_ptr<FunctionData> UrbanDictionaryBind(ClientContext &, TableFunctionBindInput &,
                                             vector<LogicalType> &return_types, vector<Identifier> &names) {
	names.emplace_back("slang");
	return_types.emplace_back(LogicalType::VARCHAR);
	names.emplace_back("boomer");
	return_types.emplace_back(LogicalType::VARCHAR);
	return nullptr;
}

unique_ptr<GlobalTableFunctionState> UrbanDictionaryInit(ClientContext &, TableFunctionInitInput &) {
	auto result = make_uniq<UrbanDictionaryState>();
	for (auto &entries : {GenzSlang::Grammar(), GenzSlang::Combined()}) {
		for (auto &entry : entries) {
			for (auto &slang : GenzSlang::Alternatives(entry)) {
				if (StringUtil::EndsWith(slang, "-")) {
					// half a join: the whole ones are "situationship" and friends
					continue;
				}
				result->definitions.emplace_back(slang, entry.boomer);
			}
		}
	}
	return std::move(result);
}

void UrbanDictionaryFunction(ClientContext &, TableFunctionInput &input, DataChunk &output) {
	auto &state = input.global_state->Cast<UrbanDictionaryState>();
	for (idx_t count = 0; state.offset < state.definitions.size() && count < STANDARD_VECTOR_SIZE; count++) {
		auto &definition = state.definitions[state.offset++];
		output.data[0].Append(Value(definition.first));
		output.data[1].Append(Value(definition.second));
	}
}

} // namespace

void GenzqlFunctions::Register(ExtensionLoader &loader) {
	// cursed-lang's types
	loader.RegisterType("normie", LogicalType::INTEGER);
	loader.RegisterType("smol", LogicalType::SMALLINT);
	loader.RegisterType("thicc", LogicalType::BIGINT);
	loader.RegisterType("drip", LogicalType::DOUBLE);
	loader.RegisterType("tea", LogicalType::VARCHAR);
	loader.RegisterType("lit", LogicalType::BOOLEAN);

	for (idx_t i = 0; GENZ_MACROS[i].name != nullptr; i++) {
		auto info = DefaultFunctionGenerator::CreateInternalMacroInfo(GENZ_MACROS[i]);
		loader.RegisterFunction(*info);
	}
	loader.RegisterFunction(*DefaultTableFunctionGenerator::CreateTableMacroInfo(SLOPAGANDA));
	RegisterAggregateAliases(loader);

	ScalarFunction yassify("yassify", {LogicalType::VARCHAR}, LogicalType::VARCHAR, YassifyFunction);
	yassify.SetExtraFunctionInfo(make_shared_ptr<YassifyInfo>());
	loader.RegisterFunction(std::move(yassify));
	loader.RegisterFunction(
	    ScalarFunction("translate_for_unc", {LogicalType::VARCHAR}, LogicalType::VARCHAR, TranslateForUncFunction));
	loader.RegisterFunction(
	    TableFunction("urban_dictionary", {}, UrbanDictionaryFunction, UrbanDictionaryBind, UrbanDictionaryInit));
}

} // namespace duckdb
