#pragma once

// Extra NPC behaviour. One "brain" per ped decides what it does, so the
// features cannot fight each other. Priority, highest first:
//   hurt > witness on the phone > combat (backup, turf, flank, cover) > panic > rain
// Mission characters are never touched.

class CPed;
class CCopPed;
class CVehicle;
class CEntity;

class CKeyboardState;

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
	extern bool CrewSwim;       // they swim, shoot from the water and take boats
	extern bool CrewPilots;     // and fly after you in helicopters
	extern bool CrewStepsAside; // out of your way when you walk into them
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
	extern bool DailyRhythm;    // rush hour, drunks at night, people and taxis outside the clubs
	extern bool Flats;          // homes you can walk into, built from the game's own furniture
	extern bool Workplaces;     // offices, warehouses, shops and cafes, the same way
	extern bool FlatJump;       // numpad * and a number: into that flat
	extern bool FlatWindows;    // the city can be seen out of their windows, drawn a second time for it
	extern bool HighViews;      // flats and offices in towers look out from high up, not from the street
	extern bool MapPlaceNames;  // the pause menu's map shows the part of the city under the cursor
	extern bool HighViewsFar;   // and the detailed far map is drawn for them, as when flying: slower
	extern bool LostSearch;     // police who lost you look into alleys and behind parked cars
	extern int32 MapKey;        // key code, opens the map of the pause menu, 0 for none
	extern bool HQRadar;        // radar pictures from models\hqradar.img, if it is there
	extern bool HQMap;          // map of the pause menu from models\hqmap.txd, if it is there
	extern int32 DebugMenuKey;  // 1 to 12 for F1 to F12, 0 for Ctrl+M only
	extern int32 CrewKey;       // key code, also shown in the help text

	void Update(void);                                   // once per game frame
	void OnDamage(CPed *victim, CEntity *attacker);
	void OnVehicleDamage(CVehicle *car, CEntity *attacker);
	bool WitnessCrime(int crime, uint32 id, bool policeDoesntCare); // true: handled here
	bool CombatMove(CPed *ped);                          // true: ped was steered this frame
	bool InterceptSpot(CVehicle *car, CVector &spot);    // true: drive there instead
	float PedDensity(void);
	float TrafficDensity(void);
	int StandingTaxis(void);    // they must not take the places of the traffic

	bool IsCrew(CPed *ped);
	bool CanSwim(CPed *ped);                             // somebody else than you who does not drown
	void StartSwim(CPed *ped);
	void Swim(CPed *ped);                                // every frame, moves and animates him
	bool Wades(CPed *ped);                               // on his way into the water, no way finding
	bool KeepVehicle(CVehicle *car);                     // do not remove, the crew is in it
	bool BusyOnFoot(CPed *cop); // keep this officer out of his car for now
	bool IsHeldUp(CVehicle *car); // one of the crew is about to throw the driver out
	bool IsOffLimits(CPed *ped, CPed *enemy);
	bool WalkAroundCar(CPed *ped, CVehicle *car, CVector &dest);
	int HeliDoor(CPed *ped, CVehicle *heli, CVector &dest); // 0: not for him, 1: walk to dest, 2: nothing to do now
	bool Walks(CPed *ped);                               // finds his own way on foot
	bool FindWay(CPed *ped, const CVector &goal, CVector &next); // true: head for "next" for now
	bool NearEnough(CPed *ped, const CVector &goal, float dist); // somebody stands on the spot
	bool OnDetour(CPed *ped);                            // walks round something right now
	int WalkPace(CPed *ped, int pace);
	bool CrewSprints(CPed *ped, float dist);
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
	int SearchOnFoot(CPed *cop, CVector &spot);  // how fast there, PEDMOVE_NONE: does not know either
	bool SearchByCar(CVehicle *car, CVector &spot);
	bool SearchGetsOut(CVehicle *car);
	bool ChaseSpot(CVehicle *car, CVector &spot, float &fast); // true: a chaser heads for that instead
	bool PostStands(CEntity *car, CEntity *post);        // ordinary traffic doesn't knock it over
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
	void PictureCheck(void);                             // debug menu
	void ToggleDriving(void);                            // debug menu
	void ToggleWalking(void);                            // debug menu
	void TowMyCar(void);                                 // debug menu
	void TowCheck(void);                                 // debug menu
	void TrafficStopNow(void);                           // debug menu
	void BreakdownNow(void);                             // debug menu
	void TaxiNow(void);                                  // debug menu
	void RoomTest(void);                                 // debug menu
	bool RoomToJump(CPed *ped);
	void KeepCameraIn(CVector &pos);
	void NextDoor(void);                                 // debug menu
	void DrawDoorSigns(void);                            // the cones before the flats
	extern int debugMission;                             // started from the debug menu
	void OpenBank(void);                                 // debug menu
	void TypeNumber(CKeyboardState &keys, bool menu);    // numpad * and the number of a flat

	// A flat hangs high above its door. Out of its windows the city is drawn as from the ground.
	enum { VIEW_NONE, VIEW_CITY, VIEW_ROOM };
	extern int viewPass;                                 // what is being drawn right now
	extern float cityBelow;                              // how far down the street is, 0 not in a flat
	bool SeenOutside(const CVector &center, float radius); // through the windows of a flat
	bool NearWindows(CEntity *entity);
	struct ViewRect { float x0, x1, z0, z1; };           // of the picture, m along GetRight and GetUp 1 m ahead
	extern ViewRect viewRect;                            // VIEW_CITY: only this much is drawn
	int OpenViews(bool canCut);                          // how many times to draw it, 0: no window in sight
	void OpenView(int number);
	#define VIEW_CUTS 5
	void ViewCuts(CVector *normals, float *ahead);       // VIEW_CITY: the glass and then its four edges
	void CloseViews(void);
	void ViewEdges(CVector &left, CVector &right);
	bool Unseen(CEntity *entity);                        // not part of what is being drawn
	void StartHurricane(void);                           // debug menu
	void StopHurricane(void);
}
