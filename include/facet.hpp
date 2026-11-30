#pragma once

#include <facet/core.hpp>
#include <facet/memory.hpp>

#ifndef FACET_ENABLE_REFLECTION
#define FACET_ENABLE_REFLECTION 0
#endif
#if FACET_ENABLE_REFLECTION
#include <facet/reflection.hpp>
#endif

#ifndef FACET_ENABLE_MACROS
#define FACET_ENABLE_MACROS 0
#endif
#if FACET_ENABLE_MACROS
#include <facet/macros.hpp>
#endif
