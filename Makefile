PROJ_DIR := $(dir $(abspath $(lastword $(MAKEFILE_LIST))))

# Configuration of extension
EXT_NAME=genzql
EXT_CONFIG=${PROJ_DIR}extension_config.cmake

# On a release tag, the loadable extension also works in the DuckDB of that release
OVERRIDE_GIT_DESCRIBE ?= $(shell git -C ${PROJ_DIR}duckdb describe --tags --exact-match 2>/dev/null)

# Include the Makefile from extension-ci-tools
include extension-ci-tools/makefiles/duckdb_extension.Makefile