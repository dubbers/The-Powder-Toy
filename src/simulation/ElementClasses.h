#pragma once
#include "SimulationData.h"
#include "Element.h"
#include "ElementNumbers.h"
#include <array>

std::array<Element, PT_NUM> const &GetElements();
