#pragma once

// CLI11 triggers -Wreturn-type under GCC 16 with -Werror.
// Suppress for third-party code only.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type"
#include "CLI11.hpp"
#pragma GCC diagnostic pop
