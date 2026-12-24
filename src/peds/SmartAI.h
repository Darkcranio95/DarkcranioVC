#pragma once

// Extra NPC behaviour. One "brain" per ped decides what it does, so the
// features cannot fight each other. Priority, highest first:
//   hurt > witness on the phone > combat (backup, turf, flank, cover) > panic > rain
// Mission characters are never touched.

class CPed;
class CCopPed;
class CVehicle;
class CEntity;

namespace SmartAI
{
	extern bool Enabled;        // master switch, menu "Smarter AI"
	extern bool Panic;          // fear spreads through a crowd
	extern bool GangBackup;     // gang members join a fight
	extern bool Wounded;        // hurt people give up
	extern bool Surround;       // cops and gangs flank
	extern bool Cover;          // shooters use parked cars
	extern bool ScaredDrivers;  // drivers react to shooting
	extern bool Witnesses;      // unseen crimes need a witness to phone
	extern bool Intercept;      // police cars cut you off
	extern bool TurfWar;        // gangs stay angry and get reinforcements
	extern bool CityRoutines;   // rain and night
	extern bool RoadRage;       // rammed drivers get out
	extern bool AmbientCrime;   // muggings, car thefts, police chases
	extern bool Crew;           // hire gang members
	extern bool CrewLog;        // writes crew.log: what every man does and why
	extern bool SmartRoadblocks;// on your route, with a gap
	extern bool WantedDescription; // new look and new car end the search
	extern bool Hurricane;      // rare storm
	extern int32 CrewKey;       // key code, also shown in the help text

	void Update(void);                                   // once per game frame
	void OnDamage(CPed *victim, CEntity *attacker);
	void OnVehicleDamage(CVehicle *car, CEntity *attacker);
	bool WitnessCrime(int crime, uint32 id, bool policeDoesntCare); // true: handled here
	bool CombatMove(CPed *ped);                          // true: ped was steered this frame
	bool InterceptSpot(CVehicle *car, CVector &spot);    // true: drive there instead
	float PedDensity(void);
	float TrafficDensity(void);

	bool IsCrew(CPed *ped);
	bool IsHeldUp(CVehicle *car); // one of the crew is about to throw the driver out
	bool IsOffLimits(CPed *ped, CPed *enemy);
	bool WalkAroundCar(CPed *ped, CVehicle *car, CVector &dest);
	bool KeepPed(CPed *ped);                             // do not despawn
	void HelpDisguised(void);

	int RoadblockChance(int node, int density);
	void RoadblockPlaced(void);
	bool RoadblockGap(void);

	float HurricaneStrength(void);
	CVector StormWind(void);
	bool IgnoreTrafficLights(void);                      // pedestrians and drivers
	bool SeekShelter(void);                              // roofs only, no benches
	int16 PickWeather(int16 picked);
	bool PowerCut(const CVector &pos);
	bool IsInWind(CVehicle *car);
	bool HelisGrounded(void);
	void SpawnCrewMan(void);                             // debug menu
	void StartHurricane(void);                           // debug menu
	void StopHurricane(void);
}
