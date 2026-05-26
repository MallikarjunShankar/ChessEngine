#pragma once

#include <chrono>
#include "chess.h"

Move iterativeDeepening(Board& b, int maxDepth,
                        std::chrono::milliseconds timeLimit);
