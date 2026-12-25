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
	extern bool Accidents;      // crashes where the drivers get out
	extern bool Towing;         // tow trucks for crashed, abandoned police and ambulance cars
	extern bool SmartDriving;   // police, ambulances and traffic get round obstacles
	extern bool SmartWalking;   // everybody on foot finds a way round things and looks before the road
	extern bool Breakdowns;     // a car smokes, pulls over, gets towed
	extern bool TrafficStops;   // police pull somebody over
	extern bool TaxiPickups;    // people wave down taxis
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
	bool BusyOnFoot(CPed *cop); // keep this officer out of his car for now
	bool IsHeldUp(CVehicle *car); // one of the crew is about to throw the driver out
	bool IsOffLimits(CPed *ped, CPed *enemy);
	bool WalkAroundCar(CPed *ped, CVehicle *car, CVector &dest);
	bool Walks(CPed *ped);                               // finds his own way on foot
	bool FindWay(CPed *ped, const CVector &goal, CVector &next); // true: head for "next" for now
	bool NearEnough(CPed *ped, const CVector &goal, float dist); // somebody stands on the spot
	bool OnDetour(CPed *ped);                            // walks round something right now
	int WalkPace(CPed *ped, int pace);
	float WalkHeading(CPed *ped);
	bool Bumped(CPed *ped, CEntity *what);               // true: he deals with it himself
	bool Unstick(CPed *ped);
	bool KeepsLooking(CPed *ped);                        // at the kerb, a car is coming
	float MedicReach(CPed *medic);
	bool KeepPed(CPed *ped);                             // do not despawn
	void HelpDisguised(void);

	int RoadblockChance(int node, int density);
	void RoadblockPlaced(void);
	bool RoadblockGap(void);
	float RoadblockDistance(void);    // 0 = the game's own
	float RoadblockNearest(void);
	float RoadblockCopDistance(void);
	bool AmbulanceForOne(void);
	bool PilotSteer(CVehicle *car, float goal, float &angle); // true: he knows a way round
	float JunctionSpeed(CVehicle *car, float speed); // keeps junctions clear
	bool Hopeless(CVehicle *car); // stuck for good, may go once nobody looks
	bool GoesFirst(CVehicle *car, CVehicle *other); // two that wait for each other: is it his turn?
	bool ChaseSpot(CVehicle *car, CVector &spot, float &fast); // true: a chaser heads for that instead
	void PilotTakesOver(CVehicle *car);
	void PilotPedals(CVehicle *car, float &gas, float &brake, bool &handbrake);
	bool Ghost(CEntity *a, CEntity *b); // tow truck and towed car pass through traffic

	float HurricaneStrength(void);
	CVector StormWind(void);
	bool IgnoreTrafficLights(void);                      // pedestrians and drivers
	bool SeekShelter(void);                              // roofs only, no benches
	int16 PickWeather(int16 picked);
	bool PowerCut(const CVector &pos);
	bool IsInWind(CVehicle *car);
	bool HelisGrounded(void);
	void SpawnCrewMan(void);                             // debug menu
	void StageAccident(void);                            // debug menu
	void CarCheck(void);                                 // debug menu
	void ToggleDriving(void);                            // debug menu
	void ToggleWalking(void);                            // debug menu
	void TowMyCar(void);                                 // debug menu
	void TowCheck(void);                                 // debug menu
	void TrafficStopNow(void);                           // debug menu
	void BreakdownNow(void);                             // debug menu
	void TaxiNow(void);                                  // debug menu
	void StartHurricane(void);                           // debug menu
	void StopHurricane(void);
}
