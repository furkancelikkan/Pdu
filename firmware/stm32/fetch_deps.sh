#!/usr/bin/env bash
# ST HAL + CMSIS bagimliliklarini sabit surumlerle indirir (deps/ git'e girmez).
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p deps
clone() { [ -d "deps/$2" ] || git clone -q --depth 1 -b "$3" "https://github.com/STMicroelectronics/$1.git" "deps/$2"; }
clone stm32f4xx-hal-driver hal v1.8.6
clone cmsis-device-f4 dev v2.6.9
clone cmsis-core core v5.9.0_20250520
echo "deps hazir"
