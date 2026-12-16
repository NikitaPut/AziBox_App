#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
g++ -std=c++11 -Wall -Wextra -Werror -fsanitize=undefined tests/sound_test.cpp -o /tmp/azibox-sound-test
/tmp/azibox-sound-test
g++ -std=c++11 -Wall -Wextra -Werror tests/pairing_test.cpp -o /tmp/azibox-pairing-test
/tmp/azibox-pairing-test
g++ -std=c++11 -Wall -Wextra -Werror tests/connection_test.cpp -o /tmp/azibox-connection-test
/tmp/azibox-connection-test
g++ -std=c++11 -Wall -Wextra -Werror tests/model_test.cpp -o /tmp/azibox-model-test
/tmp/azibox-model-test
g++ -std=c++11 -Wall -Wextra -Werror tests/snake_test.cpp -o /tmp/azibox-snake-test
/tmp/azibox-snake-test
g++ -std=c++11 -Wall -Wextra -Wno-misleading-indentation -fsanitize=undefined tests/arcade_test.cpp -o /tmp/azibox-arcade-test
/tmp/azibox-arcade-test
g++ -std=c++11 -Wall -Wextra -Werror -Wno-misleading-indentation -fsanitize=undefined tests/tetris_test.cpp -o /tmp/azibox-tetris-test
/tmp/azibox-tetris-test
node tests/library.test.mjs
node tests/protocol.test.mjs
npm --prefix mobile run check
