#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p BuildOutput Content/Lighting Build/Lighting
if [[ "${1:-}" == --wharf ]]; then
    python3 Scripts/check-wharf-type.py
    clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/WharfSky.cpp -o BuildOutput/wharf-sky
    BuildOutput/wharf-sky
    clang++ -O3 -std=c++17 -Wall -Wextra -Werror Scripts/WharfLeaf.cpp -o BuildOutput/wharf-leaf
    BuildOutput/wharf-leaf
    clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/WharfSteam.cpp -o BuildOutput/wharf-steam
    BuildOutput/wharf-steam
    clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/WharfPlumage.cpp -o BuildOutput/wharf-plumage
    BuildOutput/wharf-plumage
    clang++ -std=c++17 -O2 -Wall -Wextra -Werror Scripts/WharfPrints.cpp -framework CoreGraphics -framework CoreText -framework CoreFoundation -o BuildOutput/wharf-prints
    BuildOutput/wharf-prints
    clang++ -std=c++17 -O2 -Wall -Wextra -Werror Scripts/WharfType.cpp -framework CoreGraphics -framework CoreText -framework CoreFoundation -o BuildOutput/wharf-type
    BuildOutput/wharf-type
    clang++ -std=c++17 -O3 -Wall -Wextra -Werror -ISource/Breakwater Scripts/WharfWeather.cpp -o BuildOutput/wharf-weather
    BuildOutput/wharf-weather
    clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/WharfScuff.cpp -o BuildOutput/wharf-scuff
    BuildOutput/wharf-scuff
    clang++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource/Breakwater Scripts/WharfFigures.cpp -framework CoreGraphics -framework ImageIO -framework CoreFoundation -o BuildOutput/wharf-figures
    BuildOutput/wharf-figures
fi
clang++ -std=c++17 -O3 -Wall -Wextra -Werror -ISource/Breakwater Scripts/BakePort.cpp -o BuildOutput/bake-port
BuildOutput/bake-port "$@"
if [[ "${1:-}" == --wharf ]]; then exit 0; fi
clang++ -std=c++17 -O3 -Wall -Wextra -Werror Scripts/Waves.cpp -o BuildOutput/waves
BuildOutput/waves
