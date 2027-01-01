// Included at the end of PedAttractor.cpp, so no project files need regenerating.

#include "SmartAI.h"
#include "AnimManager.h"
#include "AnimBlendAssociation.h"
#include "Automobile.h"
#include "Bike.h"
#include "Building.h"
#include "Game.h"
#include "Draw.h"
#include "Timecycle.h"
#include "ModelInfo.h"
#include "Streaming.h"
#include "RpAnimBlend.h"
#include "CarCtrl.h"
#include "CarAI.h"
#include "CopPed.h"
#include "Camera.h"
#include "Clock.h"
#include "Darkel.h"
#include "CutsceneMgr.h"
#include "DMAudio.h"
#include "Gangs.h"
#include "General.h"
#include "PathFind.h"
#include "PlayerPed.h"
#include "Pools.h"
#include "Population.h"
#include "Replay.h"
#include "Script.h"
#include "Timer.h"
#include "Vehicle.h"
#include "VisibilityPlugins.h"
#include "Hud.h"
#include "Messages.h"
#include "Object.h"
#include "Pad.h"
#include "PedType.h"
#include "Stats.h"
#include "Text.h"
#include "Wanted.h"
#include "Weather.h"
#include "WaterLevel.h"
#include "Boat.h"
#include "Bones.h"
#include "AnimBlendClumpData.h"
#include "Floater.h"
#include "Fire.h"
#include "ModelIndices.h"
#include "World.h"
#include "Zones.h"
#include "PedPlacement.h"
#include "ColModel.h"
#include "FileLoader.h"
#include "FileMgr.h"
#include "TxdStore.h"
#include "Accident.h"
#include "EventList.h"
#include "Particle.h"
#include "Renderer.h"
#include "SpecialFX.h"
#include "VehicleModelInfo.h"
#include "Weapon.h"
#include "WeaponInfo.h"

namespace SmartAI
{
bool Enabled = true;
bool Panic = true;
bool GangBackup = true;
bool Wounded = true;
bool Surround = true;
bool Cover = true;
bool ScaredDrivers = true;
bool Witnesses = true;
bool Intercept = true;
bool TurfWar = false;
bool CityRoutines = true;
bool RoadRage = true;
bool AmbientCrime = true;
bool Crew = true;
bool CrewSwim = true;
bool CrewPilots = true;
bool CrewStepsAside = true;
bool CrewLog = false;
bool SmartRoadblocks = true;
bool WantedDescription = true;
bool Hurricane = true;
bool Accidents = true;
bool Towing = true;
bool SmartDriving = true;
bool SmartWalking = true;
bool Breakdowns = true;
bool TrafficStops = true;
bool TaxiPickups = true;
bool LostSearch = true;
bool DailyRhythm = true;
bool Flats = true;
bool Workplaces = true;
bool FlatJump = true;
bool FlatWindows = true;
bool HighViews = true;
bool MapPlaceNames = true;
bool HighViewsFar = false;
int32 MapKey = 'M';
bool HQRadar = true;
bool HQMap = true;
int32 DebugMenuKey = 4;
int32 CrewKey = 'G';

// in SmartWorld.inl
static void UpdateWorld(uint32 now, bool tick);
static void ResetWorld(void);
static bool InQueue(CPed *ped);
static bool InBeach(CPed *ped);
static bool InRoadside(CPed *ped);
static bool InNight(CPed *ped);
static bool InAccident(CPed *ped);
static bool DeadlyAccident(void);
static bool NightSpot(void);
static float RushHour(bool cars);
static void CrewOnDamage(CPed *victim, CPed *attacker);
static void DismissCrew(void);

#define SAI_TICK_MS 250
#define SAI_HURT_HEALTH 35.0f
#define SAI_MAX_JOINERS 4            // gang members attacking the player at once
#define SAI_TURF_MS 90000
#define SAI_CAR_SPAWN_DIST 90.0f     // never closer than SAI_CAR_MIN_DIST, never on screen
#define SAI_CAR_MIN_DIST 60.0f
#define SAI_CAR_DRIVE_MS 35000       // not there by then: get out and walk
#define SAI_PANIC_RANGE 12.0f
#define SAI_PANIC_HOPS 2             // stops one scream emptying the whole city
#define SAI_PHONE_MS 5000            // time on the phone
#define SAI_PHONE_DEADLINE_MS 25000  // still running by then: reports anyway

enum { MOVE_NONE, MOVE_FLANK, MOVE_TO_COVER, MOVE_DUCK, MOVE_PEEK };

struct Brain {
	int32 handle;       // which ped this slot belongs to
	uint8 move;
	uint8 panicHops;
	bool hurt;          // gave up once, leave alone afterwards
	bool raining;       // we made it run
	bool turf;          // fighting only because of the turf war
	int32 enemy;        // who to join against
	uint32 moveUntil;
	uint32 moveReady;   // no new flank/cover before this
	uint32 joinAt;      // gang backup: when to step in
	uint32 panicAt;
	CVector spot;
	CVector panicFrom;
	uint8 shelter;      // SHELTER_*
	uint32 shelterUntil;
	CVector shelterPos;
	uint8 drunk;        // 0 not decided, 1 no, 2 yes
	uint32 stumble;
};

static void UpdateDrunk(CPed *ped, Brain &b, uint32 now);

static Brain brains[NUMPEDS];
static uint32 nextTick;
static uint32 lastNow;
static uint32 turfUntil[NUM_GANGS];
// one backup car per feud
enum { BACKUP_NONE, BACKUP_LOADING, BACKUP_DRIVING, BACKUP_DONE };
static struct {
	int state;
	uint32 deadline;
	uint32 replan;
	int32 car;          // vehicle handle
	int32 crew[2];      // ped handles
	int32 pedModel;
} backup[NUM_GANGS];

struct Crime { int type; uint32 id; bool dontCare; };
static struct {
	int32 witness;      // ped handle, -1 if nobody is phoning
	uint32 deadline;
	uint32 talked;
	uint32 last;
	CVector where;
	Crime crimes[8];
	int num;
} call = { -1 };

static Brain&
GetBrain(CPed *ped)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped);
	Brain &b = brains[(handle >> 8) % NUMPEDS];
	if (b.handle != handle) {
		b = Brain();
		b.handle = handle;
	}
	return b;
}

static bool
Ours(CPed *ped)
{
	return ped && !ped->IsPlayer() && ped->CharCreatedBy == RANDOM_CHAR && !ped->DyingOrDead()
		&& !ped->m_leader && !ped->bKindaStayInSamePlace && !IsCrew(ped);
}

static bool
IsWitness(CPed *ped)
{
	return call.witness != -1 && CPools::GetPedPool()->GetIndex(ped) == call.witness;
}

static bool
Fighting(CPed *ped)
{
	return ped->m_objective == OBJECTIVE_KILL_CHAR_ON_FOOT || ped->m_objective == OBJECTIVE_KILL_CHAR_ANY_MEANS;
}

static bool
Fleeing(CPed *ped)
{
	return ped->m_nPedState == PED_FLEE_POS || ped->m_nPedState == PED_FLEE_ENTITY;
}

static bool
IsBystander(CPed *ped)
{
	return ped->m_nPedType == PEDTYPE_CIVMALE || ped->m_nPedType == PEDTYPE_CIVFEMALE;
}

static int
GangNumber(CPed *ped)
{
	return ped->IsGangMember() ? ped->m_nPedType - PEDTYPE_GANG1 : -1;
}

static bool
Clear(const CVector &a, const CVector &b)
{
	return CWorld::GetIsLineOfSightClear(a, b, true, false, false, true, false, false, false);
}

static void
ToRealPhysics(CVehicle *car)
{
	CCarCtrl::SwitchVehicleToRealPhysics(car);
	car->SetStatus(STATUS_PHYSICS); // the function above leaves that out
}

// SetObjective silently ignores an order equal to the stored previous one
static void
Order(CPed *ped, eObjective objective, CEntity *target)
{
	if (ped->m_prevObjective == objective)
		ped->m_prevObjective = OBJECTIVE_NONE;
	ped->SetObjective(objective, target);
}

static int
CountJoiners(void)
{
	CPlayerPed *player = FindPlayerPed();
	CPedPool *pool = CPools::GetPedPool();
	int n = 0;
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (ped && Ours(ped) && ped->IsGangMember() && Fighting(ped) && ped->m_pedInObjective == player)
			n++;
	}
	return n;
}

static int
FreePedSlots(void)
{
	CPedPool *pool = CPools::GetPedPool();
	int n = 0;
	for (int i = pool->GetSize() - 1; i >= 0; i--)
		if (!pool->GetSlot(i))
			n++;
	return n;
}

static void
Attack(CPed *ped, CPed *target)
{
	Order(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, target);
	ped->SetObjectiveTimer(30000);
}

// ---------------------------------------------------------------- events

void
OnDamage(CPed *victim, CEntity *attacker)
{
	if (!Enabled || !victim || !attacker || !attacker->IsPed() || attacker == victim)
		return;
	CPed *enemy = (CPed*)attacker;
	CrewOnDamage(victim, enemy);
	int gang = GangNumber(victim);
	if (gang < 0 || enemy->m_nPedType == victim->m_nPedType || victim->CharCreatedBy != RANDOM_CHAR
		|| CTheScripts::IsPlayerOnAMission())
		return;

	uint32 now = CTimer::GetTimeInMilliseconds();
	if (TurfWar && enemy->IsPlayer()) {
		if (turfUntil[gang] <= now)
			backup[gang].state = BACKUP_NONE;
		turfUntil[gang] = now + SAI_TURF_MS;
	}
	if (GangBackup && enemy->m_nPedType != PEDTYPE_COP) {
		CPedPool *pool = CPools::GetPedPool();
		int called = 0;
		for (int i = pool->GetSize() - 1; i >= 0 && called < 3; i--) {
			CPed *mate = pool->GetSlot(i);
			if (!mate || mate == victim || !Ours(mate) || mate->m_nPedType != victim->m_nPedType
				|| mate->InVehicle() || Fighting(mate)
				|| (mate->GetPosition() - victim->GetPosition()).MagnitudeSqr() > sq(22.0f))
				continue;
			Brain &b = GetBrain(mate);
			if (b.hurt || b.joinAt)
				continue;
			b.joinAt = now + 500 + CGeneral::GetRandomNumber() % 1000;
			b.enemy = pool->GetIndex(enemy);
			called++;
		}
		if (called)
			victim->Say(SOUND_PED_ATTACK);
	}
}

// ------------------------------------------------------------- witnesses

static void
DropCall(void)
{
	call.witness = -1;
	call.num = 0;
}

static CPed*
FindWitness(const CVector &where)
{
	CPedPool *pool = CPools::GetPedPool();
	CPed *best = nil;
	float bestDist = sq(30.0f);
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !Ours(ped) || !IsBystander(ped) || ped->InVehicle() || Fighting(ped) || GetBrain(ped).hurt
			|| ped->bBeingChasedByPolice // criminals do not call the police
			|| !(ped->IsPedInControl()))
			continue;
		float dist = (ped->GetPosition() - where).MagnitudeSqr();
		if (dist < bestDist && dist > sq(4.0f)
			&& Clear(ped->GetPosition() + CVector(0.0f, 0.0f, 0.7f), where + CVector(0.0f, 0.0f, 0.5f))) {
			best = ped;
			bestDist = dist;
		}
	}
	return best;
}

bool
WitnessCrime(int crime, uint32 id, bool policeDoesntCare)
{
	if (!Enabled || !Witnesses || CTheScripts::IsPlayerOnAMission() || CDarkel::FrenzyOnGoing())
		return false;
	CPlayerPed *player = FindPlayerPed();
	if (!player || player->m_pWanted->GetWantedLevel() != 0)
		return false; // already hunted: they need no help
	CVector where = FindPlayerCoors();
	if (CWanted::WorkOutPolicePresence(where, 35.0f) != 0)
		return false; // a cop is close enough to see it himself

	if (call.witness == -1) {
		CPed *witness = FindWitness(where);
		if (!witness)
			return true; // nobody saw it
		call.witness = CPools::GetPedPool()->GetIndex(witness);
		call.last = CTimer::GetTimeInMilliseconds();
		call.deadline = call.last + SAI_PHONE_DEADLINE_MS;
		call.talked = 0;
		call.where = where;
		CopSight::Remember();
		call.num = 0;
		witness->SetLookFlag(player, true);
		witness->SetLookTimer(1500);
	}
	for (int i = 0; i < call.num; i++)
		if (call.crimes[i].type == crime && call.crimes[i].id == id)
			return true;
	if (call.num < ARRAY_SIZE(call.crimes)) {
		Crime &c = call.crimes[call.num++];
		c.type = crime;
		c.id = id;
		c.dontCare = policeDoesntCare;
	}
	return true;
}

static void
StopPhone(CPed *ped)
{
	CAnimBlendAssociation *phone = RpAnimBlendClumpGetAssociation(ped->GetClump(), ANIM_STD_PHONE_TALK);
	if (phone) {
		phone->blendDelta = -4.0f;
		phone->flags |= ASSOC_DELETEFADEDOUT;
	}
}

static void
UpdateCall(uint32 now)
{
	if (call.witness == -1)
		return;
	CPed *witness = CPools::GetPedPool()->GetAt(call.witness);
	CPlayerPed *player = FindPlayerPed();
	// dead, gone, gave up or fighting you: the call never happens
	if (!witness || witness->DyingOrDead() || GetBrain(witness).hurt || !player || player->DyingOrDead()
		|| CTheScripts::IsPlayerOnAMission() || Fighting(witness)) {
		DropCall();
		return;
	}
	uint32 step = Min(now - call.last, 100u);
	call.last = now;
	bool calm = witness->IsPedInControl() && !Fleeing(witness) && !witness->InVehicle()
		&& witness->m_nWaitState == WAITSTATE_FALSE;
	if (calm) {
		call.talked += step;
		witness->SetIdle();
		witness->SetMoveState(PEDMOVE_STILL);
		if (!RpAnimBlendClumpGetAssociation(witness->GetClump(), ANIM_STD_PHONE_TALK))
			CAnimManager::BlendAnimation(witness->GetClump(), ASSOCGRP_STD, ANIM_STD_PHONE_TALK, 4.0f);
	}
	if (call.talked >= SAI_PHONE_MS || now >= call.deadline) {
		for (int i = 0; i < call.num; i++)
			player->m_pWanted->RegisterCrime_Immediately((eCrimeType)call.crimes[i].type, call.where,
				call.crimes[i].id, call.crimes[i].dontCare);
		if (player->m_pWanted->GetWantedLevel() > 0)
			CopSight::Report(call.where);
		StopPhone(witness);
		witness->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		DropCall();
		return;
	}
	if (!calm)
		StopPhone(witness);
}

// ------------------------------------------------------------ one ped

static bool
UpdateWounded(CPed *ped, Brain &b)
{
	if (b.hurt)
		return true;
	if (!Wounded || ped->m_fHealth >= SAI_HURT_HEALTH || ped->m_nPedType == PEDTYPE_COP
		|| ped->m_nPedType == PEDTYPE_EMERGENCY || ped->m_nPedType == PEDTYPE_FIREMAN
		|| ped->InVehicle() || !ped->IsPedInControl() || !(Fighting(ped) || Fleeing(ped)))
		return false;

	CEntity *enemy = ped->m_pedInObjective ? (CEntity*)ped->m_pedInObjective : ped->m_threatEntity;
	if (!enemy)
		return false;
	b.hurt = true;
	b.joinAt = 0;
	b.move = MOVE_NONE;
	ped->ClearObjective();
	ped->ClearPointGunAt();
	bool armedEnemy = enemy->IsPed() && !((CPed*)enemy)->GetWeapon()->IsTypeMelee();
	if (armedEnemy && (ped->m_randomSeed & 3) == 0 && (enemy->GetPosition() - ped->GetPosition()).MagnitudeSqr() < sq(12.0f)) {
		uint32 time = 6000;
		ped->SetIdle();
		ped->SetWaitState(WAITSTATE_PLAYANIM_HANDSUP, &time);
		ped->Say(SOUND_PED_HANDS_UP);
	} else {
		ped->SetFindPathAndFlee(enemy, 15000);
		ped->SetMoveState(PEDMOVE_RUN);
	}
	return true;
}

static void
UpdateBackup(CPed *ped, Brain &b, uint32 now)
{
	if (!b.joinAt || now < b.joinAt)
		return;
	b.joinAt = 0;
	CPed *enemy = CPools::GetPedPool()->GetAt(b.enemy);
	if (!enemy || enemy->DyingOrDead() || ped->InVehicle() || Fighting(ped) || !ped->IsPedInControl())
		return;
	if (enemy->IsPlayer() && CountJoiners() >= SAI_MAX_JOINERS)
		return;
	Attack(ped, enemy);
}

static void
UpdateTurf(CPed *ped, Brain &b, uint32 now)
{
	int gang = GangNumber(ped);
	CPlayerPed *player = FindPlayerPed();
	if (gang < 0)
		return;
	if (turfUntil[gang] <= now) {
		// calmed down: call off the ones we sent
		if (b.turf && Fighting(ped) && ped->m_pedInObjective == player) {
			b.turf = false;
			ped->ClearObjective();
			ped->SetWanderPath(CGeneral::GetRandomNumber() & 7);
		}
		return;
	}
	if (!TurfWar || ped->InVehicle() || Fighting(ped) || Fleeing(ped) || !ped->IsPedInControl()
		|| player->DyingOrDead() || player->m_pWanted->m_bIgnoredByEveryone || CTheScripts::IsPlayerOnAMission()
		|| (ped->GetPosition() - player->GetPosition()).MagnitudeSqr() > sq(22.0f)
		|| !Clear(ped->GetPosition(), player->GetPosition())
		// keep two places free for the crew that is on its way
		|| CountJoiners() >= SAI_MAX_JOINERS - (backup[gang].state == BACKUP_DONE ? 0 : 2))
		return;
	Attack(ped, player);
	b.turf = true;

	if (backup[gang].state == BACKUP_NONE) {
		backup[gang].state = BACKUP_LOADING;
		backup[gang].deadline = now + 8000;
		backup[gang].pedModel = ped->GetModelIndex();
	}
}

// ------------------------------------------------------------ backup car

// two arrive on foot from out of sight, when no car can be sent
static void
SendWalkers(int gang)
{
	CPlayerPed *player = FindPlayerPed();
	if (!CStreaming::HasModelLoaded(backup[gang].pedModel))
		return;
	for (int i = 0; i < 2; i++) {
		int node = ThePaths.FindNodeClosestToCoors(player->GetPosition()
			+ CVector(i == 0 ? 35.0f : -35.0f, i == 0 ? 15.0f : -15.0f, 0.0f), PATH_PED, 20.0f);
		if (node < 0 || FreePedSlots() < 10)
			continue;
		CVector pos = ThePaths.m_pathNodes[node].GetPosition();
		pos.z += 1.0f;
		if (TheCamera.IsSphereVisible(pos, 2.0f) && (pos - player->GetPosition()).Magnitude() < 60.0f)
			continue;
		CPed *extra = CPopulation::AddPed((ePedType)(PEDTYPE_GANG1 + gang), backup[gang].pedModel, pos);
		if (extra) {
			Attack(extra, player);
			GetBrain(extra).turf = true;
		}
	}
}

static bool
FindHiddenRoad(const CVector &target, CVector &pos, int &node1, int &node2, float &between)
{
	CVector look = TheCamera.GetForward();
	look.z = 0.0f;
	look.Normalise();
	for (int attempt = 0; attempt < 8; attempt++) {
		int32 n1, n2;
		float t;
		CVector p;
		// any direction, the visibility test below throws out what can be seen
		if (!ThePaths.GenerateCarCreationCoors(target.x, target.y, look.x, look.y,
			SAI_CAR_SPAWN_DIST, -1.0f, true, &p, &n1, &n2, &t, false))
			continue;
		if (ThePaths.GetNode(n1)->bWaterPath || (p - target).Magnitude2D() < SAI_CAR_MIN_DIST
			|| TheCamera.IsSphereVisible(p, 6.0f))
			continue;
		int16 colliding[2];
		CWorld::FindObjectsKindaColliding(p, 10.0f, true, colliding, 2, nil, false, true, true, false, false);
		if (colliding[0] != 0)
			continue;
		pos = p;
		node1 = n1;
		node2 = n2;
		between = t;
		return true;
	}
	return false;
}

static void
DriveTo(CVehicle *car, const CVector &target)
{
	car->AutoPilot.m_nCarMission = CCarCtrl::JoinCarWithRoadSystemGotoCoors(car, target, false) ?
		MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
}

// a car on a road near the player but out of his sight, pointing at the target
static CAutomobile*
SpawnHiddenCar(int mi, const CVector &target)
{
	CVector pos;
	int node1, node2;
	float between;
	if (CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8 || FreePedSlots() < 10
		|| !FindHiddenRoad(FindPlayerCoors(), pos, node1, node2, between))
		return nil;

	pos.z = between * ThePaths.m_pathNodes[node1].GetZ() + (1.0f - between) * ThePaths.m_pathNodes[node2].GetZ();
	CColPoint colPoint;
	CEntity *ent;
	CVector probe = pos;
	probe.z += 3.0f;
	if (!CWorld::ProcessVerticalLine(probe, pos.z - 10.0f, colPoint, ent, true, false, false, false, true, false, nil))
		return nil;

	CAutomobile *car = new CAutomobile(mi, RANDOM_VEHICLE);
	pos.z = colPoint.point.z + car->GetDistanceFromCentreOfMassToBaseOfModel();
	CVector2D dir = target - pos;
	dir.Normalise();
	car->GetForward() = CVector(dir.x, dir.y, 0.0f);
	car->GetRight() = CVector(dir.y, -dir.x, 0.0f);
	car->GetUp() = CVector(0.0f, 0.0f, 1.0f);
	car->SetPosition(pos);
	car->SetMoveSpeed(CVector(0.0f, 0.0f, 0.0f));
	car->SetStatus(STATUS_PHYSICS);
	car->bEngineOn = true;
	// keep it alive while it is out of sight
	car->bExtendedRange = true;
	car->m_nSetPieceExtendedRangeTime = CTimer::GetTimeInMilliseconds() + SAI_CAR_DRIVE_MS;
	DriveTo(car, target);
	car->AutoPilot.m_nCruiseSpeed = 25;
	car->AutoPilot.m_fMaxTrafficSpeed = 25;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
	car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	CWorld::Add(car);
	return car;
}

static bool
SendCar(int gang, int mi)
{
	CAutomobile *car = SpawnHiddenCar(mi, FindPlayerPed()->GetPosition());
	if (!car)
		return false;
	CVector pos = car->GetPosition();

	for (int i = 0; i < 2; i++) {
		backup[gang].crew[i] = -1;
		if (i == 1 && car->m_nNumMaxPassengers == 0)
			break;
		CPed *ped = CPopulation::AddPed((ePedType)(PEDTYPE_GANG1 + gang), backup[gang].pedModel, pos);
		if (!ped)
			continue;
		ped->m_objective = i == 0 ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER;
		ped->WarpPedIntoCar(car);
		if (i != 0)
			car->m_nNumPassengers++; // the function above does not count him
		ped->m_objective = OBJECTIVE_NONE;
		backup[gang].crew[i] = CPools::GetPedPool()->GetIndex(ped);
	}
	backup[gang].car = CPools::GetVehiclePool()->GetIndex(car);
	return true;
}

static void
UpdateBackupCar(int gang, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	if (backup[gang].state == BACKUP_NONE || backup[gang].state == BACKUP_DONE)
		return;
	bool calledOff = !TurfWar || turfUntil[gang] <= now || player->DyingOrDead()
		|| player->m_pWanted->m_bIgnoredByEveryone || CTheScripts::IsPlayerOnAMission() || CGame::IsInInterior();

	if (backup[gang].state == BACKUP_LOADING) {
		if (calledOff) {
			backup[gang].state = BACKUP_DONE;
			return;
		}
		int mi = CGangs::GetGangVehicleModel(gang);
		if (mi < 0 || !CModelInfo::IsCarModel(mi)) {
			SendWalkers(gang);
			backup[gang].state = BACKUP_DONE;
			return;
		}
		CStreaming::RequestModel(mi, STREAMFLAGS_DEPENDENCY);
		CStreaming::RequestModel(backup[gang].pedModel, STREAMFLAGS_DEPENDENCY);
		if (CStreaming::HasModelLoaded(mi) && CStreaming::HasModelLoaded(backup[gang].pedModel)
			&& SendCar(gang, mi)) {
			backup[gang].state = BACKUP_DRIVING;
			backup[gang].deadline = now + SAI_CAR_DRIVE_MS;
			backup[gang].replan = now + 2000;
		} else if (now >= backup[gang].deadline) {
			SendWalkers(gang); // no hidden road found
			backup[gang].state = BACKUP_DONE;
		}
		return;
	}

	CVehicle *car = CPools::GetVehiclePool()->GetAt(backup[gang].car);
	if (!car || !car->pDriver || CPools::GetPedPool()->GetIndex(car->pDriver) != backup[gang].crew[0]
		|| car->GetStatus() == STATUS_WRECKED) {
		// stolen, wrecked or driver gone: whoever is left fights on
		for (int i = 0; i < 2; i++) {
			CPed *ped = backup[gang].crew[i] == -1 ? nil : CPools::GetPedPool()->GetAt(backup[gang].crew[i]);
			if (ped && !ped->DyingOrDead() && !calledOff) {
				Attack(ped, player);
				GetBrain(ped).turf = true;
			}
		}
		backup[gang].state = BACKUP_DONE;
		return;
	}

	if (calledOff) {
		CCarCtrl::JoinCarWithRoadSystem(car);
		car->AutoPilot.m_nCarMission = MISSION_CRUISE;
		car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_STOP_FOR_CARS;
		car->AutoPilot.m_nCruiseSpeed = 15;
		backup[gang].state = BACKUP_DONE;
		return;
	}

	float dist = (car->GetPosition() - player->GetPosition()).Magnitude();
	if (dist < 18.0f || now >= backup[gang].deadline) {
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
		for (int i = 0; i < 2; i++) {
			CPed *ped = backup[gang].crew[i] == -1 ? nil : CPools::GetPedPool()->GetAt(backup[gang].crew[i]);
			if (ped && !ped->DyingOrDead()) {
				Attack(ped, player); // gets out by itself first
				GetBrain(ped).turf = true;
			}
		}
		backup[gang].state = BACKUP_DONE;
		return;
	}

	// follow him, and pick up again if the car gave up short of the spot
	if (now >= backup[gang].replan) {
		backup[gang].replan = now + 2000;
		if (car->AutoPilot.m_nCarMission == MISSION_NONE
			|| (car->AutoPilot.m_vecDestinationCoors - player->GetPosition()).MagnitudeSqr2D() > sq(20.0f)) {
			DriveTo(car, player->GetPosition());
			car->AutoPilot.m_nCruiseSpeed = 25;
		}
	}
}

static void
UpdatePanic(CPed *ped, Brain &b, uint32 now)
{
	if (!Panic || !IsBystander(ped) || ped->InVehicle())
		return;
	if (b.panicAt) {
		if (now < b.panicAt)
			return;
		b.panicAt = 0;
		if (!Fleeing(ped) && !Fighting(ped) && ped->IsPedInControl()) {
			ped->bMakeFleeScream = true;
			ped->SetFindPathAndFlee(CVector2D(b.panicFrom), 7000);
			ped->SetMoveState(PEDMOVE_RUN);
		}
		return;
	}
	if (Fleeing(ped) || Fighting(ped) || ped->m_objective != OBJECTIVE_NONE || !ped->IsPedInControl())
		return;
	b.panicHops = 0;
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *other = pool->GetSlot(i);
		if (!other || other == ped || other->DyingOrDead() || !Fleeing(other) || !IsBystander(other)
			|| (other->GetPosition() - ped->GetPosition()).MagnitudeSqr() > sq(SAI_PANIC_RANGE))
			continue;
		Brain &o = GetBrain(other);
		if (o.panicHops >= SAI_PANIC_HOPS)
			continue;
		b.panicHops = o.panicHops + 1;
		b.panicAt = now + 250 + CGeneral::GetRandomNumber() % 700;
		b.panicFrom = other->m_fleeFrom ? other->m_fleeFrom->GetPosition() : other->GetPosition();
		return;
	}
}

static bool UpdateShelter(CPed *ped, Brain &b, uint32 now); // in SmartWorld.inl

static void
UpdateRain(CPed *ped, Brain &b)
{
	if (!IsBystander(ped) || ped->InVehicle())
		return;
	bool wet = CityRoutines && CWeather::Rain > 0.4f && !CGame::IsInInterior();
	if (ped->m_nPedState != PED_WANDER_PATH || ped->m_nWaitState != WAITSTATE_FALSE)
		return;
	if (wet && (ped->m_randomSeed & 3) != 0) {
		// under a roof: stop and wait there
		CVector up = ped->GetPosition() + CVector(0.0f, 0.0f, 7.0f);
		if ((ped->m_randomSeed & 3) == 1 && !Clear(ped->GetPosition() + CVector(0.0f, 0.0f, 1.0f), up)) {
			uint32 time = 4000 + CGeneral::GetRandomNumber() % 4000;
			ped->SetWaitState(WAITSTATE_LOOK_ABOUT, &time);
		} else {
			ped->SetMoveState(PEDMOVE_RUN);
			b.raining = true;
		}
	} else if (b.raining) {
		ped->SetMoveState(PEDMOVE_WALK);
		b.raining = false;
	}
}

// ------------------------------------------------------- combat movement

static CVehicle*
FindCoverCar(CPed *ped, CPed *target, CVector &spot)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *best = nil;
	float bestDist = sq(14.0f);
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || !car->IsCar() || car == FindPlayerVehicle() || car->GetMoveSpeed().MagnitudeSqr() > sq(0.02f)
			|| Abs(car->GetPosition().z - ped->GetPosition().z) > 2.0f)
			continue;
		float dist = (car->GetPosition() - ped->GetPosition()).MagnitudeSqr();
		if (dist >= bestDist)
			continue;
		CVector away = car->GetPosition() - target->GetPosition();
		away.z = 0.0f;
		float length = away.Magnitude();
		if (length < 8.0f)
			continue;
		CVector behind = car->GetPosition() + away * (2.6f / length);
		behind.z = ped->GetPosition().z;
		// walking there must not go through walls
		if (!Clear(ped->GetPosition(), behind))
			continue;
		best = car;
		bestDist = dist;
		spot = behind;
	}
	return best;
}

bool
CombatMove(CPed *ped)
{
	if (!Enabled || !(Surround || Cover) || !Ours(ped) || ped->InVehicle() || !Fighting(ped))
		return false;
	bool cop = ped->m_nPedType == PEDTYPE_COP;
	if (!cop && !ped->IsGangMember())
		return false;
	CPed *target = ped->m_pedInObjective;
	if (!target || !target->IsPlayer() || target->InVehicle() || target->DyingOrDead()
		|| target->m_nPedState == PED_ARRESTED)
		return false;
	if (cop && (((CCopPed*)ped)->m_bIsDisabledCop || FindPlayerPed()->m_pWanted->GetWantedLevel() < 2))
		return false; // one star means arrest, leave that alone

	Brain &b = GetBrain(ped);
	if (b.hurt && !cop)
		return false;
	uint32 now = CTimer::GetTimeInMilliseconds();
	float dist = (target->GetPosition() - ped->GetPosition()).Magnitude();
	bool gun = !ped->GetWeapon()->IsTypeMelee();
	bool targetGun = !target->GetWeapon()->IsTypeMelee();
	// roles: one in three holds and uses cover, two flank. A hurt cop always wants cover.
	bool holder = ped->m_randomSeed % 3 == 0 || (cop && Wounded && ped->m_fHealth < SAI_HURT_HEALTH);

	if (b.move != MOVE_NONE && now > b.moveUntil + 3000)
		b.move = MOVE_NONE;

	if (b.move == MOVE_NONE) {
		if (now < b.moveReady || !ped->IsPedInControl() || dist > 35.0f || dist < 7.0f)
			return false;
		if (holder && Cover && gun && targetGun && FindCoverCar(ped, target, b.spot)) {
			b.move = MOVE_TO_COVER;
			b.moveUntil = now + 4000;
		} else if (!holder && Surround) {
			// four sides around the target, relative to where he is facing
			float angle = target->m_fRotationCur + HALFPI * (ped->m_randomSeed % 4);
			float radius = gun ? 10.0f : 4.0f;
			b.spot = target->GetPosition() + CVector(-Sin(angle) * radius, Cos(angle) * radius, 0.0f);
			if (!Clear(target->GetPosition(), b.spot) || !Clear(ped->GetPosition(), b.spot)) {
				b.moveReady = now + 2000; // wall in the way
				return false;
			}
			b.move = MOVE_FLANK;
			b.moveUntil = now + 4000;
		} else
			return false;
	}

	// anything that knocks him out of it, or takes too long, ends the move
	if (dist < 5.0f || dist > 45.0f || (b.move != MOVE_DUCK && now > b.moveUntil && b.move != MOVE_PEEK)) {
		if (ped->bIsDucking)
			ped->ClearDuck();
		b.move = MOVE_NONE;
		b.moveReady = now + 6000;
		return false;
	}

	switch (b.move) {
	case MOVE_FLANK:
	case MOVE_TO_COVER:
		if ((b.spot - ped->GetPosition()).MagnitudeSqr2D() > sq(1.6f)) {
			if (!ped->IsPedInControl())
				return false;
			if (ped->m_nPedState == PED_ATTACK || ped->m_nPedState == PED_AIM_GUN) {
				ped->ClearPointGunAt();
				ped->SetIdle();
			}
			ped->bIsPointingGunAt = false;
			ped->SetSeek(b.spot, 1.2f);
			ped->SetMoveState(PEDMOVE_RUN);
			return true;
		}
		if (b.move == MOVE_FLANK) {
			b.move = MOVE_NONE;
			b.moveReady = now + 5000; // now fight from here
			return false;
		}
		b.move = MOVE_DUCK;
		b.moveUntil = now + 1500;
		ped->SetIdle();
		ped->SetDuck(1500, true);
		return true;
	case MOVE_DUCK:
		if (now < b.moveUntil) {
			ped->SetMoveState(PEDMOVE_STILL);
			return true;
		}
		ped->ClearDuck();
		b.move = MOVE_PEEK;
		b.moveUntil = now + 2000;
		return true;
	case MOVE_PEEK:
		if (now > b.moveUntil) {
			if ((b.spot - ped->GetPosition()).MagnitudeSqr2D() > sq(3.0f)) {
				b.move = MOVE_NONE;
				b.moveReady = now + 3000;
				return false;
			}
			b.move = MOVE_DUCK;
			b.moveUntil = now + 1200 + CGeneral::GetRandomNumber() % 800;
			ped->SetIdle();
			ped->SetDuck(b.moveUntil - now, true);
			return true;
		}
		if (ped->IsPedInControl() && ped->m_nPedState != PED_ATTACK) {
			ped->SetMoveState(PEDMOVE_STILL);
			ped->SetLookFlag(target, true);
			ped->TurnBody();
			if (Clear(ped->GetPosition() + CVector(0.0f, 0.0f, 0.6f), target->GetPosition())) {
				ped->SetWeaponLockOnTarget(target);
				ped->SetAttack(target);
				ped->SetShootTimer(CGeneral::GetRandomNumberInRange(500, 1000));
			}
		}
		return true;
	}
	return false;
}

// ----------------------------------------------------------- vehicles

static void
UpdateDrivers(uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *playerVeh = FindPlayerVehicle();
	bool shooting = player->m_nPedState == PED_ATTACK && !player->GetWeapon()->IsTypeMelee();

	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car || car == playerVeh || !(car->IsCar() || car->IsBike()) || car->VehicleCreatedBy != RANDOM_VEHICLE
			|| car->bIsLawEnforcer || car->bIsAmbulanceOnDuty || car->bIsFireTruckOnDuty
			|| (car->GetStatus() != STATUS_SIMPLE && car->GetStatus() != STATUS_PHYSICS)
			|| car->AutoPilot.m_nCarMission != MISSION_CRUISE)
			continue; // not cruising also means it already reacted
		CPed *driver = car->pDriver;
		if (!driver || !Ours(driver) || Fighting(driver))
			continue;
		if (car->AutoPilot.m_nDrivingStyle == DRIVINGSTYLE_AVOID_CARS)
			continue; // already reacted

		if (RoadRage && playerVeh && player->m_pWanted->GetWantedLevel() == 0 && !CTheScripts::IsPlayerOnAMission()
			&& !GetBrain(driver).hurt && driver->m_randomSeed % 3 == 0
			&& playerVeh->GetMoveSpeed().Magnitude2D() > 0.15f && car->GetHasCollidedWith(playerVeh)) {
			ToRealPhysics(car);
			car->AutoPilot.m_nCarMission = MISSION_NONE;
			car->AutoPilot.m_nCruiseSpeed = 0;
			driver->Say(SOUND_PED_ANNOYED_DRIVER);
			Attack(driver, player); // gets out by itself first
			continue;
		}

		if (ScaredDrivers && shooting && (car->GetPosition() - player->GetPosition()).MagnitudeSqr() < sq(25.0f)) {
			int choice = driver->m_randomSeed % 4;
			ToRealPhysics(car);
			if (choice == 0 && !driver->IsGangMember()) {
				// leave the car and run
				car->AutoPilot.m_nCarMission = MISSION_NONE;
				car->AutoPilot.m_nCruiseSpeed = 0;
				driver->bFleeAfterExitingCar = true;
				Order(driver, OBJECTIVE_LEAVE_CAR, car);
				continue;
			}
			if (choice == 1) {
				car->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
				car->AutoPilot.m_nTimeTempAction = now + 2000;
			}
			car->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			car->AutoPilot.m_nCruiseSpeed = 30;
		}
	}
}

bool
InterceptSpot(CVehicle *car, CVector &spot)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *playerVeh = FindPlayerVehicle();
	// every other police car, and only when there is room to get ahead
	if (!Enabled || !Intercept || !playerVeh || player->m_pWanted->GetWantedLevel() < 2 || !(car->m_randomSeed & 1))
		return false;
	CVector speed = playerVeh->GetMoveSpeed();
	speed.z = 0.0f;
	if (speed.Magnitude() < 0.25f)
		return false;
	CVector toCar = car->GetPosition() - playerVeh->GetPosition();
	toCar.z = 0.0f;
	if (toCar.Magnitude() < 45.0f)
		return false; // close enough, ram or block as usual

	// about three seconds ahead. Looked up once a second, the search is slow.
	static CVector cached;
	static uint32 cachedUntil;
	static bool found;
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now >= cachedUntil || cachedUntil - now > 1000) {
		cachedUntil = now + 1000;
		int node = ThePaths.FindNodeClosestToCoors(playerVeh->GetPosition() + speed * 150.0f, PATH_CAR, 30.0f);
		found = node >= 0;
		if (found)
			cached = ThePaths.m_pathNodes[node].GetPosition();
	}
	if (!found || (car->GetPosition() - cached).Magnitude2D() < 15.0f)
		return false;
	spot = cached;
	return true;
}

float
PedDensity(void)
{
	if (!Enabled || CTheScripts::IsPlayerOnAMission())
		return 1.0f;
	// nobody walks about in a hurricane, quieter streets in the small hours
	// (few enough with the rain on top, some must be left to look for shelter)
	float density = 1.0f - 0.4f * HurricaneStrength();
	if (DailyRhythm && !CGame::IsInInterior()) {
		if (NightSpot())
			return density;
		// what the clock adds must not fill up the last places
		float hour = RushHour(false);
		return hour > 1.0f && FreePedSlots() < 30 ? density : density * hour;
	}
	if (CityRoutines && CClock::GetHours() >= 1 && CClock::GetHours() < 5)
		density = Min(density, 0.6f);
	return density;
}

// ------------------------------------------------------------- frame

static void UpdateRooms(uint32 now);
static void UpdateNumber(uint32 now);
static void UpdateBank(uint32 now);
static void LeaveRooms(void);

void
Update(void)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (now < lastNow) { // new game or a save was loaded
		memset(brains, 0, sizeof(brains));
		memset(turfUntil, 0, sizeof(turfUntil));
		memset(backup, 0, sizeof(backup));
		nextTick = 0;
		DropCall();
		ResetWorld();
		LeaveRooms();
	}
	lastNow = now;
	UpdateNumber(now);
	UpdateBank(now);
	UpdateRooms(now);

	CPlayerPed *player = FindPlayerPed();
	if (!Enabled || !player || !player->m_pWanted || CReplay::IsPlayingBack() || CCutsceneMgr::IsRunning()) {
		DropCall();
		if (!Enabled && player)
			DismissCrew();
		return;
	}

	UpdateCall(now);

	bool tick = now >= nextTick;
	UpdateWorld(now, tick);
	if (!tick)
		return;
	nextTick = now + SAI_TICK_MS;

	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || !Ours(ped))
			continue;
		Brain &b = GetBrain(ped);
		// the order here is the priority
		if (UpdateWounded(ped, b) || IsWitness(ped))
			continue;
		// on the beach the game's own reactions are enough
		if (InBeach(ped) || InRoadside(ped))
			continue;
		// he has a body to look at and a car to get back to
		if (InAccident(ped) && DeadlyAccident())
			continue;
		// people in a queue only react to danger
		if (InQueue(ped) || InNight(ped)) {
			UpdatePanic(ped, b, now);
			continue;
		}
		UpdateDrunk(ped, b, now);
		UpdateBackup(ped, b, now);
		UpdateTurf(ped, b, now);
		UpdatePanic(ped, b, now);
		if (!UpdateShelter(ped, b, now))
			UpdateRain(ped, b);
	}

	for (int i = 0; i < NUM_GANGS; i++)
		UpdateBackupCar(i, now);

	UpdateDrivers(now);
}
}
