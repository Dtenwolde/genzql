#include "genzql_extension.hpp"

#include "genzql_dialect.hpp"
#include "genzql_functions.hpp"

#include "duckdb/main/config.hpp"
#include "duckdb/main/extension/extension_loader.hpp"

namespace duckdb {

static void LoadInternal(ExtensionLoader &loader) {
	loader.SetDescription("A Gen Z SQL dialect, no cap");
	auto &config = DBConfig::GetConfig(loader.GetDatabaseInstance());
	DialectExtension::Register(config, make_shared_ptr<GenzqlDialect>(BoomerPolicy::OK_BOOMER));
	DialectExtension::Register(config, make_shared_ptr<GenzqlDialect>(BoomerPolicy::TOLERATE));
	GenzqlFunctions::Register(loader);
}

void GenzqlExtension::Load(ExtensionLoader &loader) {
	LoadInternal(loader);
}

std::string GenzqlExtension::Name() {
	return "genzql";
}

std::string GenzqlExtension::Version() const {
#ifdef EXT_VERSION_GENZQL
	return EXT_VERSION_GENZQL;
#else
	return "";
#endif
}

} // namespace duckdb

extern "C" {

DUCKDB_CPP_EXTENSION_ENTRY(genzql, loader) {
	duckdb::LoadInternal(loader);
}
}
