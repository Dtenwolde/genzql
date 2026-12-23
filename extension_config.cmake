# This file is included by DuckDB's build system. It specifies which extension to load

# Extension from this repo
duckdb_extension_load(genzql
    SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}
)

# The shell comes with the extension, which needs the functions of core_functions when it loads
duckdb_extension_statically_link(core_functions genzql)
