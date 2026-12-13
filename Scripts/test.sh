#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput
clang++ -std=c++17 -Wall -Wextra -Werror -ISource/Breakwater Tests/DriveTests.cpp -o BuildOutput/test
BuildOutput/test
for suite in PhoneQualityTests WaterfrontTests CoachworkTests EyelidTests CrowdMotionTests EncounterTests ActionPoseTests TrafficDetailTests TheftTests HandlingTests TouchTests AppleTVTests DrivingControlTests PlayerGaitTests OrbitTests VehicleFinishTests FacadeDetailTests WalkTests OnFootTests WalkthroughTests StreetWearTests RunoffTests DistrictTests LightingTests RoadTests HorizonTests TerrainTests TrafficTests SweepTests PanelTests ObjectTests InteractionTests WaterTests EffectsTests PeopleTests ArmTests ExpressionTests ComplexionTests SoakTests; do
  clang++ -O2 -std=c++17 -Wall -Wextra -Werror -ISource/Breakwater "Tests/$suite.cpp" -o "BuildOutput/$suite"
  "BuildOutput/$suite"
done
if [[ "$(uname)" == Darwin ]]; then
  xcrun clang++ -O2 -std=c++17 -fobjc-arc -fmodules "-fmodules-cache-path=$PWD/BuildOutput/ModuleCache" \
    -Wno-deprecated-declarations -framework SceneKit -framework Foundation Tests/ChaseTests.mm -o BuildOutput/test-chase
  BuildOutput/test-chase
fi
