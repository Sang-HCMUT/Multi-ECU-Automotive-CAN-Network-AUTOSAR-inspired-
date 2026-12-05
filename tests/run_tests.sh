#!/usr/bin/env bash
set -euo pipefail

mkdir -p tests/build

COMMON_BSW="common/bsw/Com.c common/bsw/CanIf.c common/bsw/EcuM.c common/bsw/Diagnostic.c common/services/SchM.c"
COMMON_INC="-Itests/mocks -Icommon/bsw -Icommon/config -Icommon/mcal -Icommon/services -Icommon/base -Icommon/bootloader"
CFLAGS="-std=c11 -Wall -Wextra -Werror"

echo "=== Building & Running BSW + Bootloader CRC32 Tests ==="
gcc $CFLAGS $COMMON_INC tests/test_bsw_crc.c tests/mocks/mock_hal_mcal.c $COMMON_BSW common/bootloader/crc32.c -o tests/build/test_bsw_crc
./tests/build/test_bsw_crc

echo "=== Building & Running ABS Fail-Safe Tests ==="
gcc $CFLAGS $COMMON_INC -IABS/Core/Inc tests/test_abs_failsafe.c tests/mocks/mock_hal_mcal.c $COMMON_BSW ABS/Core/Src/App_Abs.c ABS/Core/Src/Rte_Abs.c ABS/Core/Src/Com_Cfg_Abs.c -lm -o tests/build/test_abs_failsafe
./tests/build/test_abs_failsafe

echo "=== Building & Running EPS Fail-Safe Tests ==="
gcc $CFLAGS $COMMON_INC -IEPS/Core/Inc tests/test_eps_failsafe.c tests/mocks/mock_hal_mcal.c $COMMON_BSW EPS/Core/Src/App_Eps.c EPS/Core/Src/Rte_Eps.c EPS/Core/Src/Com_Cfg_Eps.c -o tests/build/test_eps_failsafe
./tests/build/test_eps_failsafe

echo "=== Building & Running Airbag Fail-Safe Tests ==="
gcc $CFLAGS $COMMON_INC -IAirbag/Core/Inc tests/test_airbag_failsafe.c tests/mocks/mock_hal_mcal.c $COMMON_BSW Airbag/Core/Src/App_Airbag.c Airbag/Core/Src/Rte_Airbag.c Airbag/Core/Src/Com_Cfg_Airbag.c -lm -o tests/build/test_airbag_failsafe
./tests/build/test_airbag_failsafe
