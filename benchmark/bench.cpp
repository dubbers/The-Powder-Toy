// Headless benchmark for The Powder Toy. Usage: bench [--frames N] [--warmup N] [--only NAME] [--save FILE.cps]
// Prints per scenario: median / p95 / min frame time, particle count, and a hash of the final state.
// Same hash before and after a change = identical simulation result.
#include "graphics/Renderer.h"
#include "client/GameSave.h"
#include "common/platform/Platform.h"
#include "prefs/GlobalPrefs.h"
#include "simulation/ElementClasses.h"
#include "simulation/Simulation.h"
#include "simulation/SimulationData.h"
#include "simulation/Snapshot.h"
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <memory>
#include <string>
#include <vector>

struct Scenario { std::string name; std::function<void(Simulation &)> setup; bool render = false; };

static void Fill(Simulation &s, int t, int x0, int y0, int x1, int y1, int step = 1, float temp = -1.f)
{
	for (int y = y0; y < y1; y += step)
		for (int x = x0; x < x1; x += step)
		{
			int i = s.create_part(-3, x, y, t);
			if (i >= 0 && temp >= 0) s.parts[i].temp = temp;
		}
}

int main(int argc, char **argv)
{
	int frames = 120, warmup = 30;
	std::string only, save;
	for (int i = 1; i + 1 < argc; i += 2)
	{
		if (!strcmp(argv[i], "--frames")) frames = std::max(1, atoi(argv[i + 1]));
		else if (!strcmp(argv[i], "--warmup")) warmup = atoi(argv[i + 1]);
		else if (!strcmp(argv[i], "--only")) only = argv[i + 1];
		else if (!strcmp(argv[i], "--save")) save = argv[i + 1];
	}
	auto globalPrefs = std::make_unique<GlobalPrefs>(); // reads powder.pref from the working directory
	auto simulationData = std::make_unique<SimulationData>();
	auto mixed = [](Simulation &s) {
		Fill(s, PT_DMND, 10, 370, 600, 374);
		Fill(s, PT_SAND, 20, 50, 150, 200);
		Fill(s, PT_WATR, 160, 50, 300, 200);
		Fill(s, PT_WOOD, 310, 250, 400, 360);
		Fill(s, PT_FIRE, 310, 230, 400, 248);
		Fill(s, PT_LAVA, 410, 50, 500, 150);
		Fill(s, PT_O2, 510, 50, 590, 200, 2);
	};
	std::vector<Scenario> scenarios{
		{ "empty", [](Simulation &) {} },
		{ "powder", [](Simulation &s) { Fill(s, PT_DMND, 5, 374, 607, 378); Fill(s, PT_SAND, 20, 20, 590, 200); } },
		{ "water", [](Simulation &s) { Fill(s, PT_DMND, 5, 374, 607, 378); Fill(s, PT_WATR, 20, 20, 300, 370); } },
		{ "gas", [](Simulation &s) { Fill(s, PT_O2, 50, 50, 550, 350, 2); } },
		{ "solid_heat", [](Simulation &s) { Fill(s, PT_METL, 20, 20, 590, 200); Fill(s, PT_DMND, 20, 200, 590, 300, 1, 5000.f); } },
		{ "fire", [](Simulation &s) { Fill(s, PT_WOOD, 50, 150, 550, 350); Fill(s, PT_FIRE, 50, 130, 550, 149); } },
		{ "photons", [](Simulation &s) { Fill(s, PT_GLAS, 200, 100, 400, 300); Fill(s, PT_PHOT, 20, 20, 190, 370, 3); } },
		{ "newtonian", [](Simulation &s) { s.EnableNewtonianGravity(true); Fill(s, PT_DMND, 5, 374, 607, 378); Fill(s, PT_DUST, 20, 20, 300, 200); Fill(s, PT_GPMP, 400, 200, 420, 220, 1, 500.f); } },
		{ "ambient_heat", [mixed](Simulation &s) { s.aheat_enable = 1; mixed(s); } },
		{ "all_elements", [](Simulation &s) {
			// 12x12 patches cycling through every enabled element, with heat, conductive pipes and active heat switches
			auto &sd = SimulationData::CRef(); int t = 0;
			for (int y = 10; y < 360; y += 12) for (int x = 10; x < 590; x += 12)
			{
				do t = (t + 1) % PT_NUM; while (!sd.IsElement(t) || t == PT_SING || t == PT_DEST || t == PT_BOMB || t == PT_VIBR);
				Fill(s, t, x, y, x + 12, y + 12, 1, 250.f + (x * 7 + y * 13) % 900);
			}
			for (int i = 0; i < s.parts.active; i++)
			{
				auto &p = s.parts[i];
				if (p.type == PT_HSWC && i % 2) p.life = 10;
				if (p.type == PT_PIPE || p.type == PT_PPIP) { p.tmp |= i % 2; if (i % 3) p.ctype = PT_WATR; }
			}
		} },
		{ "reactions", [](Simulation &s) {
			// Fluids with a neighbour scan, sprinkled with everything they react with
			struct Mix { int type, ctype; std::vector<int> with; };
			std::vector<Mix> mixes{
				{ PT_O2  , 0      , { PT_FIRE, PT_PLSM } },
				{ PT_H2  , 0      , { PT_FIRE, PT_PLSM, PT_LAVA, PT_DESL, PT_O2 } },
				{ PT_CO2 , 5      , { PT_FIRE, PT_WATR, PT_DSTW } },
				{ PT_CO2 , 0      , { PT_FIRE, PT_WATR, PT_DSTW } },
				{ PT_WTRV, PT_FIRE, { PT_RBDM, PT_LRBD } },
				{ PT_WATR, 0      , { PT_SALT, PT_RBDM, PT_LRBD, PT_FIRE, PT_SLTW, PT_ROCK } },
				{ PT_DSTW, 0      , { PT_SALT, PT_RBDM, PT_LRBD, PT_FIRE, PT_SLTW, PT_WATR } },
				{ PT_FIRE, 0      , { PT_THRM, PT_COAL, PT_BCOL, PT_WOOD, PT_GUNP, PT_SPNG, PT_GAS } },
				{ PT_PLSM, 0      , { PT_THRM, PT_COAL, PT_BCOL, PT_WOOD, PT_GUNP, PT_SPNG, PT_GAS } },
			};
			for (int c : { PT_NONE, PT_IRON, PT_STNE, PT_QRTZ, PT_CLST, PT_SLCN, PT_METL, PT_SALT, PT_HEAC, PT_ROCK, PT_GOLD })
				mixes.push_back({ PT_LAVA, c, { PT_LAVA, PT_COAL, PT_BCOL, PT_O2, PT_HEAC, PT_GLAS, PT_THRM, PT_WOOD } });
			const int lavaCtypes[] = { PT_CLST, PT_METL, PT_BMTL, PT_SALT, PT_GOLD };
			for (int n = 0; n < int(mixes.size()); n++)
			{
				auto &m = mixes[n];
				int x0 = 10 + n % 5 * 118, y0 = 10 + n / 5 * 90;
				for (int y = y0; y < y0 + 80; y++) for (int x = x0; x < x0 + 110; x++)
				{
					int k = x * 7 + y * 13;
					bool other = k % 11 == 0;
					int t = other ? m.with[k / 11 % m.with.size()] : m.type;
					int i = s.create_part(-3, x, y, t);
					if (i < 0) continue;
					if (!other) s.parts[i].ctype = m.ctype;
					else if (t == PT_LAVA) s.parts[i].ctype = lavaCtypes[k % 5];
					if (m.type == PT_LAVA) s.parts[i].temp = 3000.f;
				}
			}
		} },
		{ "legacy", [mixed](Simulation &s) { s.legacy_enable = 1; mixed(s); } },
		{ "newton_aheat", [mixed](Simulation &s) { s.EnableNewtonianGravity(true); s.aheat_enable = 1; mixed(s); Fill(s, PT_GPMP, 540, 300, 560, 320, 1, 500.f); } },
		{ "grav_radial", [mixed](Simulation &s) { s.gravityMode = GRAV_RADIAL; mixed(s); } },
		{ "grav_custom", [mixed](Simulation &s) { s.gravityMode = GRAV_CUSTOM; s.customGravityX = 0.6f; s.customGravityY = -0.4f; mixed(s); } },
		{ "grav_off", [mixed](Simulation &s) { s.gravityMode = GRAV_OFF; mixed(s); } },
		{ "water_equal", [mixed](Simulation &s) { s.water_equal_test = 1; mixed(s); } },
		{ "mixed", mixed },
		{ "mixed_render", mixed, true },
	};
	if (!save.empty())
	{
		std::vector<char> data;
		if (!Platform::ReadFile(data, ByteString(save))) { fprintf(stderr, "cannot read %s\n", save.c_str()); return 1; }
		auto gs = std::make_shared<GameSave>(data, false);
		auto load = [gs](Simulation &s) { s.Load(gs.get(), true, { 0, 0 }); };
		scenarios = { { "save", load }, { "save_render", load, true } };
	}
	printf("%-14s %9s %9s %9s %8s  %s\n", "scenario", "median_ms", "p95_ms", "min_ms", "parts", "state_hash");
	bool any = false;
	for (auto &sc : scenarios)
	{
		if (!only.empty() && sc.name != only) continue;
		any = true;
		auto sim = Simulation::Factory();
		sim->rng.seed(12345);
		sc.setup(*sim);
		auto ren = std::make_unique<Renderer>();
		ren->sim = sim.get();
		RendererSettings settings;
		ren->ApplySettings(settings);
		ren->ClearAccumulation();
		std::vector<double> ms;
		for (int f = 0; f < warmup + frames; f++)
		{
			auto t0 = std::chrono::steady_clock::now();
			sim->BeforeSim(true);
			sim->UpdateParticles(0, NPART);
			sim->AfterSim();
			if (sc.render) { ren->Clear(); ren->RenderSimulation(); }
			auto t1 = std::chrono::steady_clock::now();
			if (f >= warmup) ms.push_back(std::chrono::duration<double, std::milli>(t1 - t0).count());
		}
		if (getenv("BENCH_RAW")) { printf("raw"); for (auto m : ms) printf(" %.5f", m); printf("\n"); }
		std::sort(ms.begin(), ms.end());
		if (getenv("BENCH_DEBUG")) { float g = 0; for (auto p : CELLS.OriginRect()) g = std::max(g, std::abs(sim->gravOut.forceX[p])); fprintf(stderr, "%s max gravity force %f\n", sc.name.c_str(), g); }
		int count = 0;
		for (int i = 0; i < sim->parts.active; i++) count += sim->parts[i].type != 0;
		printf("%-14s %9.3f %9.3f %9.3f %8d  %08x\n", sc.name.c_str(), ms[ms.size() / 2], ms[ms.size() * 95 / 100], ms[0], count, sim->CreateSnapshot()->Hash());
		fflush(stdout);
	}
	if (!any) { fprintf(stderr, "no such scenario\n"); return 1; }
}
