#pragma once

// Prefer local secrets file when present (gitignored).
#if __has_include("agent_config.h")
#include "agent_config.h"
#else
#include "agent_config.example.h"
#endif
