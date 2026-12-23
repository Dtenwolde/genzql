//===----------------------------------------------------------------------===//
//                         DuckDB
//
// genzql_functions.hpp
//
//
//===----------------------------------------------------------------------===//

#pragma once

#include "duckdb/common/string.hpp"

namespace duckdb {
class BoomerDialect;
class ClientContext;
class ExtensionLoader;

struct GenzqlFunctions {
	static void Register(ExtensionLoader &loader);

	//! Translate standard SQL to genzql, and keep the layout and the comments
	static string Yassify(const ClientContext &context, BoomerDialect &dialect, const string &query);
};

} // namespace duckdb
