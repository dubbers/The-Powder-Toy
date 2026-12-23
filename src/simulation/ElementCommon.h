#pragma once
// This header should be included by all files in src/elements/
#include "Misc.h"
#include "common/tpt-rand.h"
#include "ElementClasses.h"
#include "Particle.h"
#include "ElementGraphics.h"
#include "Simulation.h"
#include "SimulationData.h"
#include "graphics/Renderer.h"
#include "TransitionConstants.h"
#include <algorithm>
#include <cmath>
#include <numbers>

// Whether any of the given types is present within the given distance of (x, y), itself included. Meant for skipping
// loops over neighbours that would do nothing at all, not even use the RNG, if none of these types are present.
template<int Distance, int ...Types>
inline bool AnyNearby(const int (*pmap)[XRES], int x, int y)
{
	static_assert(Distance <= CELL); // live particles are always at least CELL away from the edges
	int found = 0;
	for (auto ry = -Distance; ry <= Distance; ry++)
	{
		auto *row = &pmap[y+ry][x-Distance];
		for (auto rx = 0; rx <= 2 * Distance; rx++) // no early exit, this way it can be vectorized
		{
			auto rt = TYP(row[rx]);
			found |= (int(rt == Types) | ...);
		}
	}
	return found;
}
