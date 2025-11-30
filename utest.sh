#!/bin/bash
set -Eeuo pipefail
export LD_LIBRARY_PATH="/opt/gcc-14/lib64${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"

cd "$SLURM_SUBMIT_DIR"
# Unit tests for common, aos and soa
ROOT_DIR="$SLURM_SUBMIT_DIR"

# Presets definidos en CMakePresets.json
CONFIG_PRESET="clang-tidy"
BUILD_PRESET="clang-tidy-debug"

BUILD_DIR="${ROOT_DIR}/out/build/${CONFIG_PRESET}"

YELLOW='\033[1;33m'
GREEN='\033[0;32m'
RED='\033[0;31m'
NC='\033[0m'

echo -e "${YELLOW}==> Running unit tests...${NC}"

# 1) Configurar
if [[ "${NO_BUILD-0}" != "1" ]]; then
  echo -e "${YELLOW}[1/3] Configuring project (preset: ${CONFIG_PRESET})...${NC}"
  cmake --preset "${CONFIG_PRESET}"

  # 2) Compilar solo los tres ejecutables de tests
  echo -e "${YELLOW}[2/3] Building unit tests (preset: ${BUILD_PRESET})...${NC}"
  cmake --build --preset "${BUILD_PRESET}" \
    --target utest-common utest-aos utest-soa
else
  echo -e "${YELLOW}Skipping build because NO_BUILD=1${NC}"
fi

# 3) Ejecutar los tests con ctest
echo -e "${YELLOW}[3/3] Running ctest...${NC}"

if ! ctest --test-dir "${BUILD_DIR}" --output-on-failure; then
  echo -e "${RED}Some unit tests FAILED.${NC}"
  exit 1
fi

echo -e "${GREEN}All unit tests PASSED.${NC}"
exit 0