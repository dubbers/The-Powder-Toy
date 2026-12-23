#pragma once
#include "SimulationConfig.h"
#include <cfenv>
#include <condition_variable>
#include <mutex>
#include <thread>

class Simulation;
struct RenderableSimulation;

class Air
{
public:
	Simulation & sim;
	int airMode;
	float ambientAirTemp;
	float edgePressure;
	float edgeVelocityX;
	float edgeVelocityY;
	float vorticityCoeff;
	int convectionMode;
	float ovx[YCELLS][XCELLS];
	float ovy[YCELLS][XCELLS];
	float opv[YCELLS][XCELLS];
	float ohv[YCELLS][XCELLS]; // Ambient Heat
	float vort[YCELLS][XCELLS]; // scratch space for update_air
	unsigned char bmap_blockair[YCELLS][XCELLS];
	unsigned char bmap_blockairh[YCELLS][XCELLS];
	float kernel[9];
	void make_kernel(void);
	static float vorticity(const RenderableSimulation & sm, int y, int x);
	void update_airh(void);
	void update_air(void);
	void Clear();
	void ClearAirH();
	void Invert();
	void ApproximateBlockAirMaps(Rect<int> targetBlocks);
	Air(Simulation & sim);
	~Air();

	// Run update_air, and update_airh if needed, on another thread. Until FinishUpdate returns, nothing else may
	// write anything these functions read, or access anything they write.
	void StartUpdate(bool ambientHeat);
	void FinishUpdate(); // does nothing if there is no update in progress

private:
	std::thread worker; // started by the first StartUpdate
	std::mutex workerMx;
	std::condition_variable workerCv;
	bool workerBusy = false;
	bool workerStop = false;
	bool workerAmbientHeat = false;
	bool updateInProgress = false; // only used by the thread that calls StartUpdate and FinishUpdate
	std::fenv_t workerFenv;
};
