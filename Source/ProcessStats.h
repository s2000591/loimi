// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
namespace loimi::tracker {
struct ProcessStats {std::uint64_t privateBytes=0,handles=0;};
ProcessStats processStats();
}
