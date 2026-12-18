#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput
python3 Tests/FrameReportTests.py
python3 Scripts/check-wharf-type.py
clang++ -std=c++17 -Wall -Wextra -Werror -ISource/Breakwater Tests/DriveTests.cpp -o BuildOutput/test
BuildOutput/test
for path in Tests/*Tests.cpp; do
  suite=$(basename "$path" .cpp)
  if [[ "$suite" == DriveTests ]]; then continue; fi
  clang++ -O2 -std=c++17 -Wall -Wextra -Werror -ISource/Breakwater "Tests/$suite.cpp" -o "BuildOutput/$suite"
  "BuildOutput/$suite"
done
if [[ "$(uname)" == Darwin ]]; then
  xcrun clang++ -O2 -std=c++17 -fobjc-arc -fmodules "-fmodules-cache-path=$PWD/BuildOutput/ModuleCache" \
    -Wno-deprecated-declarations -framework SceneKit -framework Foundation Tests/ChaseTests.mm -o BuildOutput/test-chase
  BuildOutput/test-chase
fi
