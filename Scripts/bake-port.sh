#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput Content/Lighting Build/Lighting
clang++ -std=c++17 -O3 -Wall -Wextra -Werror -ISource/Breakwater Scripts/BakePort.cpp -o BuildOutput/bake-port
BuildOutput/bake-port
clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/Waves.cpp -o BuildOutput/waves
BuildOutput/waves
