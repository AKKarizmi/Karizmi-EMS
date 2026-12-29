// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <optional>
#include <vector>
#include <cstdint>
// Explicit key injection is for the isolated test harness, never a GUI option.
int runKeygenGui(std::optional<std::vector<uint8_t>> expectedKey=std::nullopt);
