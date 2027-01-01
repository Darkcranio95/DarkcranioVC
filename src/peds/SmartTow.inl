// Tow truck: takes away the car a hurt driver leaves behind, police cars and
// ambulances left empty for too long, and other cars left empty on the road.
// Included from SmartWorld.inl, inside namespace SmartAI.
//
// The truck is its own vehicle model, loaded from <game>/towtruck/ (dff, txd, col).
// It drives there as traffic, then the last few metres, the lift and the towing
// are positioned by this code.

#define TOW_DIR "towtruck/towtruck."
#define TOW_HOOK_Y -3.57f      // the hook on the model, from its centre
#define TOW_HOOK_Z 0.23f
#define TOW_BEND 0.95f         // the most the towed car stands at an angle, radians

enum { TOW_NONE, TOW_WAIT, TOW_DRIVE, TOW_PULL, TOW_BACK, TOW_LIFT, TOW_LEAVE };

// job 0: crashes, breakdowns, debug menu. The others: cars left standing empty.
// A truck that has its car and is driving away no longer counts towards the limit.
#define TOW_JOBS 10
#define TOW_COMING_EMERGENCY 3 // trucks on their way or loading, at most
#define TOW_COMING_REGULAR 2
#define TOW_RETRY 15000       // ms until the next truck if one gave up
#define TOW_ABANDONED 60000   // ms a police car or ambulance may stand empty
#define TOW_IN_THE_WAY 60000  // ms any other car may stand empty on the road

struct TowJob {
	int stage;
	int32 car, truck, victim;
	uint32 since, start, revived, retry;
	bool forced;                  // asked for from the debug menu
	CVector p0, p1, p2, dir0;     // the way to the hooking spot
	int segment;
	CVector heading;              // the truck when it hooks up
	CVector axle;                 // ground point of the wheels still rolling
	CVector pos0, right0, fwd0;   // the wreck before it was lifted
	int end;                      // 1 hooked at the front, -1 at the rear
	uint32 last, blocked;         // last update, time spent waiting for room
	CVector dragged;              // where the towed car was put last
	CEntity *ghostTruck, *ghostCar;
	bool roadOnly;                // wanted gone only while it is on the road
};

static TowJob towJobs[TOW_JOBS] = { { TOW_NONE, -1, -1, -1 } }; // idle ones are all TOW_NONE
static TowJob *tow = towJobs; // the one being worked on, outside UpdateTow the first

// cars standing empty, by vehicle pool slot
static struct { int32 car; uint32 since; bool used; } lone[NUMVEHICLES];

// a tow truck, or a car that hangs on one
static bool
TowPart(CEntity *entity)
{
	if (!entity->IsVehicle())
		return false;
	for (int i = 0; i < TOW_JOBS; i++)
		if (towJobs[i].ghostCar == entity || towJobs[i].ghostTruck == entity)
			return true;
	return IsTowTruck((CVehicle*)entity);
}

// Tow trucks and the cars on their hooks go through each other, or two of them get
// caught up for good. Everything else is as solid for them as for any car.
bool
Ghost(CEntity *a, CEntity *b)
{
	if (a->IsPed() && b->IsPed())
		return LetsYouThrough((CPed*)a, (CPed*)b);
	return a->IsVehicle() && b->IsVehicle() && TowPart(a) && TowPart(b);
}

static bool
FileThere(const char *name)
{
	int fd = CFileMgr::OpenFile(name, "rb");
	if (fd <= 0)
		return false;
	CFileMgr::CloseFile(fd);
	return true;
}

// Returns the model number, -1 if the files are not there.
static int
LoadTowModel(void)
{
	int id = -1;
	CBaseModelInfo *found = CModelInfo::GetModelInfo("towtruck", &id);
	if (found && CStreaming::HasModelLoaded(id) && found->GetRwObject())
		return id;

	CFileMgr::SetDir("");
	if (!FileThere(TOW_DIR "dff") || !FileThere(TOW_DIR "txd") || !FileThere(TOW_DIR "col"))
		return -1;

	CVehicleModelInfo *base = (CVehicleModelInfo*)CModelInfo::GetModelInfo(MI_WALTON);
	int txd = CTxdStore::FindTxdSlot("towtruck");
	CVehicleModelInfo *mi = (CVehicleModelInfo*)found;
	if (!mi) {
		// check the collision file before anything is registered
		static uint8 buf[4096];
		int fd = CFileMgr::OpenFile(TOW_DIR "col", "rb");
		int size = CFileMgr::Read(fd, (char*)buf, sizeof(buf));
		CFileMgr::CloseFile(fd);
		if (size < 32 || memcmp(buf, "COLL", 4) != 0)
			return -1;
		for (id = MODELINFOSIZE - 1; id > 0 && CModelInfo::GetModelInfo(id); id--);
		if (id <= 0)
			return -1;
		mi = CModelInfo::AddVehicleModel(id);
		mi->SetModelName("towtruck");
		mi->SetTexDictionary("towtruck");
		mi->SetAnimFile("null");
		strcpy(mi->m_gameName, base->m_gameName);
		mi->m_level = base->m_level;
		mi->m_compRules = 0;
		mi->m_vehicleType = VEHICLE_TYPE_CAR;
		CBaseModelInfo *wheel = CModelInfo::GetModelInfo(254);
		mi->m_wheelId = wheel && wheel->IsSimple() && wheel->GetRwObject() ? 254 : base->m_wheelId;
		mi->m_wheelScale = 0.7f;
		mi->m_handlingId = base->m_handlingId;
		mi->m_vehicleClass = -1; // never part of normal traffic
		mi->m_frequency = 0;
		static const uint8 colours[] = { 72, 93, 4, 11, 42, 51, 60, 64 };
		mi->m_numColours = ARRAY_SIZE(colours);
		for (int i = 0; i < ARRAY_SIZE(colours); i++)
			mi->m_colours1[i] = mi->m_colours2[i] = colours[i];
		mi->m_lastColorVariation = 0;
		mi->m_currentColour1 = mi->m_currentColour2 = -1;
		txd = CTxdStore::FindTxdSlot("towtruck");

		CColModel *col = new CColModel;
		col->level = LEVEL_GENERIC;
		char name[24];
		memcpy(name, buf + 8, sizeof(name));
		CFileLoader::LoadCollisionModel(buf + 32, *col, name);
		mi->SetColModel(col, true);
	}
	// the wheels come with the model
	if (!CModelInfo::GetModelInfo(mi->m_wheelId)->GetRwObject())
		return -1;

	CTxdStore::LoadTxd(txd, TOW_DIR "txd");
	CTxdStore::AddRef(txd);
	CTxdStore::PushCurrentTxd();
	CTxdStore::SetCurrentTxd(txd);
	bool loaded = false;
	RwStream *stream = RwStreamOpen(rwSTREAMFILENAME, rwSTREAMREAD, TOW_DIR "dff");
	if (stream) {
		loaded = CFileLoader::LoadClumpFile(stream, id);
		RwStreamClose(stream, nil);
	}
	CTxdStore::PopCurrentTxd();
	if (!loaded)
		return -1;
	// loaded by hand, the streaming must neither fetch nor drop it
	CStreaming::ms_aInfoForModel[id].m_loadState = STREAMSTATE_LOADED;
	CStreaming::ms_aInfoForModel[id].m_flags = STREAMFLAGS_DONT_REMOVE;
	CStreaming::ms_aInfoForModel[txd + STREAM_OFFSET_TXD].m_loadState = STREAMSTATE_LOADED;
	CStreaming::ms_aInfoForModel[txd + STREAM_OFFSET_TXD].m_flags = STREAMFLAGS_DONT_REMOVE;
	return id;
}

static CVehicle*
TowCar(void)
{
	return tow->car == -1 ? nil : CPools::GetVehiclePool()->GetAt(tow->car);
}

static CVehicle*
TowTruck(void)
{
	return tow->truck == -1 ? nil : CPools::GetVehiclePool()->GetAt(tow->truck);
}

// ours to keep or remove, or the game's again
// cars taken over by an event, by vehicle pool slot
static int32 claims[NUMVEHICLES];

static void
Claim(CVehicle *car, bool mine)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	claims[(handle >> 8) % NUMVEHICLES] = mine ? handle : 0;
	CCarCtrl::UpdateCarCount(car, true);
	car->VehicleCreatedBy = mine ? MISSION_VEHICLE : RANDOM_VEHICLE;
	CCarCtrl::UpdateCarCount(car, false);
}

static void
Delete(CVehicle *car)
{
	CWorld::Remove(car);
	delete car; // takes the driver with it
}

static void
TowSays(const char *english, bool always)
{
	static wchar text[96];
	if (!always)
		return;
	AsciiToUnicode(english, text);
	CHud::SetHelpMessage(text, true);
}

static void
ClearJob(void)
{
	tow->stage = TOW_NONE;
	tow->car = tow->truck = tow->victim = -1;
	tow->ghostTruck = tow->ghostCar = nil;
	tow->roadOnly = false;
}

static bool
OffRoadSurface(uint8 s)
{
	return s == SURFACE_PAVEMENT || s == SURFACE_GRASS || s == SURFACE_GRAVEL || s == SURFACE_MUD_DRY
		|| s == SURFACE_SAND || s == SURFACE_SAND_BEACH || s == SURFACE_CONCRETE_BEACH;
}

// Why a police car or ambulance is left standing empty, nil if it may be fetched.
// The pavement is no excuse, grass and sand are.
static const char*
LeftAlone(CVehicle *car)
{
	CColPoint point;
	CEntity *entity = nil;
	CVector top = car->GetPosition();
	top.z += 1.5f;
	if (CWorld::ProcessVerticalLine(top, top.z - 4.5f, point, entity, true, false, false, false, false, false, nil)
		&& (point.surfaceB == SURFACE_GRASS || point.surfaceB == SURFACE_SAND || point.surfaceB == SURFACE_SAND_BEACH))
		return "out on grass or sand, left alone.";
	if (car->bCreateRoadBlockPeds)
		return "part of a roadblock.";
	// cops still holding a block, medics still at work
	CPedPool *pool = CPools::GetPedPool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CPed *ped = pool->GetSlot(i);
		if (!ped || ped->DyingOrDead() || ped->InVehicle())
			continue;
		if (ped->m_nPedType == PEDTYPE_COP && ((CCopPed*)ped)->m_nRoadblockVeh == car)
			return "part of a roadblock.";
		if (ped->m_nPedType == PEDTYPE_EMERGENCY && ped->m_pMyVehicle == car
			&& (ped->GetPosition() - car->GetPosition()).MagnitudeSqr() < sq(30.0f))
			return "the medics are still at work.";
	}
	return nil;
}

// On the lanes traffic drives in? Car parks, yards and kerbs don't count.
static bool
OnRoad(const CVector &pos)
{
	CColPoint point;
	CEntity *entity = nil;
	CVector top = pos;
	top.z += 1.5f;
	if (CWorld::ProcessVerticalLine(top, pos.z - 3.0f, point, entity, true, false, false, false, false, false, nil)
		&& OffRoadSurface(point.surfaceB))
		return false;
	// close enough to a stretch of road: node, bend in the middle, next node
	for (int i = 0; i < ThePaths.m_numCarPathNodes; i++) {
		CPathNode &node = ThePaths.m_pathNodes[i];
		CVector a = node.GetPosition();
		if (node.bWaterPath || (a - pos).MagnitudeSqr2D() > sq(80.0f))
			continue;
		for (int k = 0; k < node.numLinks; k++) {
			int connection = node.firstLink + k;
			CVector b = ThePaths.m_pathNodes[ThePaths.ConnectedNode(connection)].GetPosition();
			CCarPathLink &link = ThePaths.m_carPathLinks[ThePaths.m_carPathConnections[connection]];
			int left = link.numLeftLanes, right = link.numRightLanes;
			float half = left && right ? (link.GetLaneOffset() + Max(left, right)) * LANE_WIDTH
				: Max(left, right) * LANE_WIDTH * 0.5f;
			CVector mid(link.GetX(), link.GetY(), (a.z + b.z) / 2.0f);
			for (int part = 0; part < 2; part++) {
				CVector from = part ? mid : a, to = part ? b : mid;
				CVector along = to - from;
				float length = along.MagnitudeSqr2D();
				float t = length > 0.01f ? Clamp(((pos.x - from.x) * along.x + (pos.y - from.y) * along.y) / length, 0.0f, 1.0f) : 0.0f;
				CVector nearest = from + along * t;
				if (Abs(nearest.z - pos.z) < 4.0f && (nearest - pos).MagnitudeSqr2D() < sq(half - 0.3f))
					return true;
			}
		}
	}
	return false;
}

// is a truck already after this car?
static TowJob*
TowOn(CVehicle *car)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(car);
	for (int i = 0; i < TOW_JOBS; i++)
		if (towJobs[i].stage != TOW_NONE && towJobs[i].car == handle)
			return &towJobs[i];
	return nil;
}

// drop everything, leaving what exists to the game
static void
EndTow(void)
{
	CVehicle *car = TowCar(), *truck = TowTruck();
	if (car && car->VehicleCreatedBy == MISSION_VEHICLE) {
		Claim(car, false);
		car->bCollisionProof = false;
		car->bInfiniteMass = false;
		car->bAffectedByGravity = true;
		car->m_nDoorLock = CARLOCK_UNLOCKED;
		car->SetIsStatic(false);
	}
	if (truck) {
		Claim(truck, false);
		truck->bCollisionProof = false;
		if (truck->pDriver) {
			CCarCtrl::JoinCarWithRoadSystem(truck);
			truck->AutoPilot.m_nCarMission = MISSION_CRUISE;
			truck->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			truck->AutoPilot.m_nCruiseSpeed = 12;
		}
	}
	ClearJob();
}

#include "SmartDrive.inl"

static void
ResetTow(void)
{
	for (int i = 0; i < TOW_JOBS; i++) {
		tow = &towJobs[i];
		ClearJob();
	}
	tow = towJobs;
	memset(lone, 0, sizeof(lone));
	memset(pilots, 0, sizeof(pilots));
	memset(claims, 0, sizeof(claims));
}

// a wreck to fetch; victim is the driver the medics are still busy with
static void
TowRequest(CVehicle *car, CPed *victim, bool forced)
{
	if (tow->stage != TOW_NONE || !Towing || !car->IsCar() || TowOn(car))
		return;
	tow->car = CPools::GetVehiclePool()->GetIndex(car);
	tow->victim = victim ? CPools::GetPedPool()->GetIndex(victim) : -1;
	tow->since = CTimer::GetTimeInMilliseconds();
	tow->revived = 0;
	tow->retry = 0;
	tow->forced = forced;
	Claim(car, true); // or the game removes it while we are on the way
	tow->stage = TOW_WAIT;
}

static float
GroundAt(const CVector &p, float otherwise)
{
	CColPoint point;
	CEntity *entity;
	CVector from = p;
	from.z += 2.0f;
	if (CWorld::ProcessVerticalLine(from, p.z - 8.0f, point, entity, true, false, false, false, false, false, nil))
		return point.point.z;
	return otherwise;
}

static void
SetPose(CVehicle *car, const CVector &pos, const CVector &right, const CVector &fwd, const CVector &speed)
{
	CMatrix &m = car->GetMatrix();
	m.GetRight() = right;
	m.GetForward() = fwd;
	m.GetUp() = CrossProduct(right, fwd);
	m.GetPosition() = pos;
	car->m_vecMoveSpeed = speed;
	car->m_vecTurnSpeed = CVector(0.0f, 0.0f, 0.0f);
	car->m_vecMoveFriction = CVector(0.0f, 0.0f, 0.0f);
	car->m_vecTurnFriction = CVector(0.0f, 0.0f, 0.0f);
	car->SetIsStatic(false);
	m.UpdateRW();
	car->UpdateRwFrame();
	car->RemoveAndAdd();
}

// the truck standing on the road at this spot, facing this way
static void
PlaceTruck(CVehicle *truck, CVector pos, CVector heading, float speed)
{
	heading.z = 0.0f;
	heading.Normalise();
	float height = ((CAutomobile*)truck)->m_fHeightAboveRoad;
	float here = GroundAt(pos, pos.z - height);
	float front = GroundAt(pos + heading * 1.5f, here);
	float back = GroundAt(pos - heading * 1.5f, here);
	CVector fwd(heading.x * 3.0f, heading.y * 3.0f, front - back);
	fwd.Normalise();
	CVector right(heading.y, -heading.x, 0.0f);
	pos.z = here + height;
	SetPose(truck, pos, right, fwd, heading * (speed / 50.0f));
}

static void
Stop(CVehicle *car)
{
	car->AutoPilot.m_nCarMission = MISSION_NONE;
	car->AutoPilot.m_nCruiseSpeed = 0;
	car->AutoPilot.m_nTempAction = TEMPACT_NONE;
}

static bool
SendTruck(CVehicle *car, uint32 now)
{
	int model = LoadTowModel();
	if (model == -1) {
		TowSays("Tow truck files missing: towtruck\\towtruck.dff .txd .col", true);
		EndTow();
		return false;
	}
	if (FreePedSlots() < 6 || CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 6)
		return false;

	// a road node out of sight, not too far off
	CVector where = car->GetPosition();
	int total = ThePaths.m_numCarPathNodes;
	int first = CGeneral::GetRandomNumber() % Max(1, total);
	for (int n = 0; n < total; n++) {
		CPathNode &node = ThePaths.m_pathNodes[(first + n) % total];
		if (node.bDisabled || node.bWaterPath)
			continue;
		CVector pos = node.GetPosition();
		float dist = (pos - where).Magnitude2D();
		if (dist < 55.0f || dist > 120.0f || Abs(pos.z - where.z) > 6.0f
			|| TheCamera.IsSphereVisible(pos + CVector(0.0f, 0.0f, 1.0f), 5.0f))
			continue;
		int16 num = 0;
		CWorld::FindObjectsKindaColliding(pos, 4.0f, true, &num, 2, nil, false, true, false, false, false);
		if (num)
			continue;

		CAutomobile *truck = new CAutomobile(model, RANDOM_VEHICLE);
		CVector dir = where - pos;
		dir.z = 0.0f;
		dir.Normalise();
		truck->GetForward() = dir;
		truck->GetRight() = CVector(dir.y, -dir.x, 0.0f);
		truck->GetUp() = CVector(0.0f, 0.0f, 1.0f);
		pos.z += truck->m_fHeightAboveRoad;
		truck->SetPosition(pos);
		truck->SetStatus(STATUS_PHYSICS);
		truck->bEngineOn = true;
		CWorld::Add(truck);
		// the driver is picked by vehicle class, borrow one for that
		CVehicleModelInfo *info = (CVehicleModelInfo*)CModelInfo::GetModelInfo(model);
		info->m_vehicleClass = CCarCtrl::WORKER;
		CPed *driver = truck->SetUpDriver();
		info->m_vehicleClass = -1;
		if (!driver) {
			Delete(truck);
			return false;
		}
		driver->m_fearFlags = 0; // he has a job to do
		truck->bCollisionProof = true; // bumps must not end the job
		Claim(truck, true);
		truck->m_nDoorLock = CARLOCK_LOCKED;
		truck->AutoPilot.m_nCarMission = CCarCtrl::JoinCarWithRoadSystemGotoCoors(truck, where, false) ?
			MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
		truck->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		truck->AutoPilot.m_nCruiseSpeed = 16;
		truck->AutoPilot.m_nTempAction = TEMPACT_NONE;
		tow->truck = CPools::GetVehiclePool()->GetIndex(truck);
		tow->start = now;
		tow->stage = TOW_DRIVE;
		tow->ghostTruck = truck;
		TowSays("Tow truck is on its way.", tow->forced);
		return true;
	}
	return false;
}

// Is there a vehicle where the truck is about to be? way: 1 forwards, -1 reversing.
static bool
InTheWay(CVehicle *truck, CVehicle *skip, const CVector &pos, CVector heading, float way)
{
	heading.z = 0.0f;
	heading.Normalise();
	CVector right(heading.y, -heading.x, 0.0f);
	CColModel *own = truck->GetColModel();
	float reach = (way > 0.0f ? own->boundingBox.max.y : -own->boundingBox.min.y) + 0.8f;
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = pool->GetSize() - 1; i >= 0; i--) {
		CVehicle *other = pool->GetSlot(i);
		if (!other || other == truck || other == skip || (other->GetPosition() - pos).MagnitudeSqr() > sq(12.0f)
			|| Abs(other->GetPosition().z - pos.z) > 3.0f || Ghost(truck, other))
			continue;
		CColModel *col = other->GetColModel();
		// its middle and both ends
		for (int k = 0; k < 3; k++) {
			float along = k == 0 ? 0.0f : k == 1 ? col->boundingBox.max.y : col->boundingBox.min.y;
			CVector d = other->GetPosition() + other->GetForward() * along - pos;
			float x = DotProduct(d, right), y = DotProduct(d, heading) * way;
			if (Abs(x) < own->boundingBox.max.x + col->boundingBox.max.x * 0.8f && y > 0.0f && y < reach)
				return true;
		}
	}
	return false;
}

// Stands and honks while a car is in the way. After 8 s it shoves through.
static bool
WaitForRoom(CVehicle *truck, CVehicle *car, const CVector &pos, const CVector &heading, float way, uint32 dt)
{
	if (tow->blocked >= 8000 || !InTheWay(truck, car, pos, heading, way))
		return false;
	if (tow->blocked % 2000 < dt)
		truck->PlayCarHorn();
	tow->blocked += dt;
	tow->start += dt; // the move is paused
	truck->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
	return true;
}

// close enough: work out which end to take and how to get in front of it
static void
BeginPull(CVehicle *car, CVehicle *truck, uint32 now)
{
	CVector along = car->GetForward();
	along.z = 0.0f;
	along.Normalise();
	CVector coming = truck->GetForward();
	coming.z = 0.0f;
	coming.Normalise();
	tow->end = DotProduct(along, coming) >= 0.0f ? 1 : -1;
	CVector away = along * (float)tow->end;

	CColModel *col = car->GetColModel();
	float attach = tow->end > 0 ? col->boundingBox.max.y - 0.25f : col->boundingBox.min.y + 0.25f;
	CVector hooking = car->GetPosition() + along * attach - away * TOW_HOOK_Y;

	tow->heading = away;
	tow->p0 = truck->GetPosition();
	tow->dir0 = coming;
	tow->p2 = hooking + away * 6.0f;
	tow->segment = 0;
	CVector from = tow->p0 - car->GetPosition();
	if (DotProduct(from, away) < 2.0f) {
		// still behind the wreck: pass beside it first
		CVector side(away.y, -away.x, 0.0f);
		if (DotProduct(from, side) < 0.0f)
			side = -side;
		tow->p1 = car->GetPosition() + side * 3.2f;
	} else {
		tow->p1 = tow->p2;
		tow->segment = 1;
	}
	// the wreck stays put until it is on the hook, whatever bumps it
	tow->pos0 = car->GetPosition();
	tow->right0 = car->GetRight();
	tow->fwd0 = car->GetForward();
	car->bInfiniteMass = true;
	car->bAffectedByGravity = false;
	car->bCollisionProof = true;
	Stop(truck);
	tow->blocked = 0;
	tow->start = now;
	tow->stage = TOW_PULL;
}

static void
HoldWreck(CVehicle *car)
{
	SetPose(car, tow->pos0, tow->right0, tow->fwd0, CVector(0.0f, 0.0f, 0.0f));
}

// Hooked end under the hook, the other axle on the road behind it, so the car
// follows the truck like a trailer. blend goes 0 to 1 while it is being lifted.
static void
DragCar(CVehicle *car, CVehicle *truck, float blend)
{
	CVector hook = truck->GetMatrix() * CVector(0.0f, TOW_HOOK_Y, TOW_HOOK_Z);
	CColModel *col = car->GetColModel();
	float attach = tow->end > 0 ? col->boundingBox.max.y - 0.25f : col->boundingBox.min.y + 0.25f;
	CVector wheel;
	((CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex()))->GetWheelPosn(
		tow->end > 0 ? CARWHEEL_REAR_LEFT : CARWHEEL_FRONT_LEFT, wheel);
	float base = ((CAutomobile*)car)->m_fHeightAboveRoad;
	float dy = Abs(attach - wheel.y), dzCar = base - 0.25f;
	float length = Sqrt(sq(dy) + sq(dzCar));

	CVector dir = hook - tow->axle;
	dir.z = 0.0f;
	dir.Normalise();
	// it can't swing round into the truck, which is what it would do when he backs up
	CVector ahead = truck->GetForward();
	ahead.z = 0.0f;
	ahead.Normalise();
	float bend = Atan2(ahead.x * dir.y - ahead.y * dir.x, DotProduct2D(ahead, dir));
	if (Abs(bend) > TOW_BEND) {
		bend = bend > 0.0f ? TOW_BEND : -TOW_BEND;
		dir = CVector(ahead.x * Cos(bend) - ahead.y * Sin(bend), ahead.x * Sin(bend) + ahead.y * Cos(bend), 0.0f);
		tow->axle = hook - dir * length;
	}
	tow->axle.z = hook.z;
	float ground = GroundAt(tow->axle, hook.z - dzCar - 0.4f);
	float dz = Clamp(hook.z - ground, -0.7f * length, 0.7f * length);
	float flat = Sqrt(sq(length) - sq(dz));
	tow->axle = CVector(hook.x - dir.x * flat, hook.y - dir.y * flat, ground);

	float pitch = Atan2(dz, flat) - Atan2(dzCar, dy);
	float e = tow->end;
	CVector fwd(e * dir.x * Cos(pitch), e * dir.y * Cos(pitch), e * Sin(pitch));
	CVector right(fwd.y, -fwd.x, 0.0f);
	right.Normalise();
	CVector up = CrossProduct(right, fwd);
	CVector pos = hook - fwd * attach - up * -0.25f;

	if (blend < 1.0f) {
		pos = tow->pos0 + (pos - tow->pos0) * blend;
		fwd = tow->fwd0 + (fwd - tow->fwd0) * blend;
		fwd.Normalise();
		right = tow->right0 + (right - tow->right0) * blend;
		right = CrossProduct(fwd, CrossProduct(right, fwd));
		right.Normalise();
	}
	// its real speed, so traffic bouncing off it behaves
	CVector speed = (pos - tow->dragged) * (1.0f / Max(1.0f, CTimer::GetTimeStep()));
	if (speed.MagnitudeSqr() > sq(0.5f))
		speed = CVector(0.0f, 0.0f, 0.0f);
	tow->dragged = pos;
	SetPose(car, pos, right, fwd, speed);
}

static float
Ease(float t)
{
	return t * t * (3.0f - 2.0f * t);
}

static void
UpdateJob(uint32 now)
{
	uint32 dt = now - tow->last;
	tow->last = now;
	if (tow->stage == TOW_NONE)
		return;
	CVehicle *car = TowCar(), *truck = TowTruck();
	CPlayerPed *player = FindPlayerPed();
	if (!car || !player || car->GetStatus() == STATUS_WRECKED || CGame::IsInInterior()
		|| (!tow->forced && CTheScripts::IsPlayerOnAMission())) {
		EndTow();
		return;
	}
	// pushed out of the way before the truck got there
	if (tow->roadOnly && tow->stage < TOW_PULL && !OnRoad(car->GetPosition())) {
		EndTow();
		return;
	}
	// the same for a police car or ambulance moved onto grass or sand, or back in use
	if (!tow->roadOnly && tow != towJobs && tow->stage < TOW_PULL && LeftAlone(car)) {
		EndTow();
		return;
	}
	// somebody wants the car: theirs
	if (tow->stage < TOW_LIFT && (car->pDriver || car->m_nNumGettingIn
		|| (player->m_pMyVehicle == car && player->EnteringCar()))) {
		EndTow();
		return;
	}
	tow->ghostCar = tow->stage >= TOW_BACK ? car : nil;
	tow->ghostTruck = truck;

	if (tow->stage == TOW_WAIT) {
		CPed *victim = tow->victim == -1 ? nil : CPools::GetPedPool()->GetAt(tow->victim);
		if (tow->victim != -1 && now - tow->since < 90000) {
			if (!victim || victim->DyingOrDead() || victim->m_fHealth <= 0.0f) {
				if (victim)
					return; // the medics are not done
			} else if (!tow->revived)
				tow->revived = now;
			if (victim && now - tow->revived < 8000)
				return;
		}
		if ((car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(150.0f) || now - tow->since > (tow == towJobs ? 240000u : 45000u)) {
			EndTow();
			return;
		}
		if (now >= tow->retry) {
			tow->retry = now + 2000;
			SendTruck(car, now);
		}
		return;
	}

	if (!truck || truck->GetStatus() == STATUS_WRECKED || !truck->pDriver || truck->pDriver->DyingOrDead()
		|| truck->pDriver == player) {
		EndTow();
		return;
	}
	uint32 elapsed = now - tow->start;

	// traffic gets out of its way like it does for an ambulance
	if ((tow->stage == TOW_DRIVE || tow->stage == TOW_LEAVE) && (CTimer::GetFrameCounter() & 7) == 5)
		CCarAI::MakeWayForCarWithSiren(truck);

	switch (tow->stage) {
	case TOW_DRIVE: {
		float dist = (truck->GetPosition() - car->GetPosition()).Magnitude2D();
		bool unseen = !TheCamera.IsSphereVisible(truck->GetPosition(), 6.0f)
			&& !TheCamera.IsSphereVisible(car->GetPosition(), 6.0f);
		if (dist < 16.0f) {
			BeginPull(car, truck, now);
		} else if (elapsed > 90000) {
			EndTow();
		} else if (unseen && elapsed > 20000) {
			// stuck somewhere: nobody is looking, so it is simply there,
			// at the first spot behind the wreck with no car on it
			CVector along = car->GetForward();
			for (float back = 12.0f; back <= 24.0f; back += 6.0f) {
				CVector spot = car->GetPosition() - along * back;
				if (!InTheWay(truck, car, spot, along, 1.0f) && !InTheWay(truck, car, spot, along, -1.0f)) {
					PlaceTruck(truck, spot, along, 0.0f);
					BeginPull(car, truck, now);
					break;
				}
			}
		} else if (truck->AutoPilot.m_nCarMission == MISSION_NONE || truck->AutoPilot.m_nCarMission == MISSION_CRUISE) {
			truck->AutoPilot.m_nCarMission = CCarCtrl::JoinCarWithRoadSystemGotoCoors(truck, car->GetPosition(), false) ?
				MISSION_GOTOCOORDS_STRAIGHT : MISSION_GOTOCOORDS;
			truck->AutoPilot.m_nCruiseSpeed = 16;
		}
		break;
	}
	case TOW_PULL: {
		HoldWreck(car);
		CVector from = tow->segment ? (tow->p1 == tow->p2 ? tow->p0 : tow->p1) : tow->p0;
		CVector to = tow->segment ? tow->p2 : tow->p1;
		CVector d0 = tow->segment && !(tow->p1 == tow->p2) ? tow->heading : tow->dir0;
		float length = Max(1.0f, (to - from).Magnitude2D());
		float duration = Max(1.5f, length / 5.0f) * 1000.0f;
		float t = Min(1.0f, elapsed / duration);
		CVector m0 = d0 * length, m1 = tow->heading * length;
		float t2 = t * t, t3 = t2 * t;
		CVector pos = from * (2.0f * t3 - 3.0f * t2 + 1.0f) + m0 * (t3 - 2.0f * t2 + t)
			+ to * (3.0f * t2 - 2.0f * t3) + m1 * (t3 - t2);
		CVector tangent = from * (6.0f * t2 - 6.0f * t) + m0 * (3.0f * t2 - 4.0f * t + 1.0f)
			+ to * (6.0f * t - 6.0f * t2) + m1 * (3.0f * t2 - 2.0f * t);
		if (tangent.Magnitude2D() < 0.1f)
			tangent = tow->heading;
		Stop(truck);
		if (WaitForRoom(truck, car, pos, tangent, 1.0f, dt))
			break;
		PlaceTruck(truck, pos, tangent, length / (duration / 1000.0f));
		if (t >= 1.0f) {
			tow->start = now;
			tow->blocked = 0;
			if (tow->segment)
				tow->stage = TOW_BACK;
			else
				tow->segment = 1;
		}
		break;
	}
	case TOW_BACK: {
		HoldWreck(car);
		float t = Min(1.0f, elapsed / 3500.0f);
		Stop(truck);
		CVector pos = tow->p2 - tow->heading * (6.0f * Ease(t));
		if (WaitForRoom(truck, car, pos, tow->heading, -1.0f, dt))
			break;
		PlaceTruck(truck, pos, tow->heading, t < 1.0f ? -1.7f : 0.0f);
		if (t >= 1.0f) {
			tow->dragged = tow->pos0;
			CVector wheel;
			((CVehicleModelInfo*)CModelInfo::GetModelInfo(car->GetModelIndex()))->GetWheelPosn(
				tow->end > 0 ? CARWHEEL_REAR_LEFT : CARWHEEL_FRONT_LEFT, wheel);
			tow->axle = car->GetPosition() + car->GetForward() * wheel.y;
			car->SetStatus(STATUS_ABANDONED);
			car->AutoPilot.m_nCarMission = MISSION_NONE;
			car->bEngineOn = false;
			car->m_nDoorLock = CARLOCK_LOCKED;
			tow->start = now;
			tow->stage = TOW_LIFT;
		}
		break;
	}
	case TOW_LIFT: {
		float t = Min(1.0f, elapsed / 2500.0f);
		Stop(truck);
		truck->m_vecMoveSpeed = CVector(0.0f, 0.0f, 0.0f);
		DragCar(car, truck, Ease(t));
		if (elapsed > 3500) {
			CCarCtrl::JoinCarWithRoadSystem(truck);
			truck->AutoPilot.m_nCarMission = MISSION_CRUISE;
			truck->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
			truck->AutoPilot.m_nCruiseSpeed = 10;
			tow->start = now;
			tow->stage = TOW_LEAVE;
		}
		break;
	}
	case TOW_LEAVE: {
		truck->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
		truck->AutoPilot.m_nCruiseSpeed = 10;
		DragCar(car, truck, 1.0f);
		float dist = (truck->GetPosition() - FindPlayerCoors()).Magnitude();
		if (dist > 220.0f || (dist > 90.0f && !TheCamera.IsSphereVisible(truck->GetPosition(), 8.0f)
			&& !TheCamera.IsSphereVisible(car->GetPosition(), 6.0f))) {
			tow->ghostTruck = tow->ghostCar = nil;
			Delete(car);
			Delete(truck);
			ClearJob();
		}
		break;
	}
	}
}

// police cars, vice and FBI cars, enforcers and ambulances. Not the tank or army truck.
static bool
EmergencyCar(CVehicle *car)
{
	int model = car->GetModelIndex();
	return car->IsCar() && (model == MI_AMBULAN
		|| (car->IsLawEnforcementVehicle() && model != MI_RHINO && model != MI_BARRACKS));
}

// any other car or truck, not the tank, army truck or a toy
static bool
OrdinaryCar(CVehicle *car)
{
	int model = car->GetModelIndex();
	return car->IsCar() && !EmergencyCar(car) && model != MI_RHINO && model != MI_BARRACKS && model != MI_RCBANDIT;
}

// a free job for one more truck of this kind, nil if enough are coming
static TowJob*
FreeJob(bool emergency)
{
	TowJob *idle = nil;
	int coming = 0;
	for (int j = 1; j < TOW_JOBS; j++) {
		if (towJobs[j].stage == TOW_NONE)
			idle = &towJobs[j];
		else if (towJobs[j].stage < TOW_LEAVE && towJobs[j].roadOnly == !emergency)
			coming++;
	}
	return coming < (emergency ? TOW_COMING_EMERGENCY : TOW_COMING_REGULAR) ? idle : nil;
}

static bool ComesBackFor(CVehicle *car); // SmartWorld.inl

// why a car is never fetched, nil if it can be
static const char*
TowRefuses(CVehicle *car, bool used)
{
	if (car->VehicleCreatedBy == MISSION_VEHICLE)
		return "it belongs to an event or a mission.";
	if (ComesBackFor(car))
		return "its driver comes back for it.";
	// the ones the game parked and nobody has used belong there
	if (car->VehicleCreatedBy == PARKED_VEHICLE && !used)
		return "parked by the game, never used.";
	if (car->GetStatus() == STATUS_WRECKED || car->m_pCarFire || car->bIsInWater
		|| car->IsUpsideDown() || car->IsOnItsSide())
		return "wrecked, burning, flipped or in water.";
	if ((car->GetPosition() - FindPlayerCoors()).MagnitudeSqr() > sq(120.0f))
		return "you are too far from it.";
	if (CGarages::IsPointWithinAnyGarage(car->GetPosition()))
		return "it is in a garage.";
	return nil;
}

// sends a truck for every car nobody has come back to
static void
FindAbandoned(uint32 now)
{
	static uint32 last;
	if (now - last < 1000)
		return;
	last = now;

	bool allowed = Towing && !CTheScripts::IsPlayerOnAMission() && !CGame::IsInInterior() && FindPlayerPed();
	CVehiclePool *pool = CPools::GetVehiclePool();
	for (int i = Min(pool->GetSize(), (int)NUMVEHICLES) - 1; i >= 0; i--) {
		CVehicle *car = pool->GetSlot(i);
		if (!car)
			continue;
		bool emergency = EmergencyCar(car);
		if (!emergency && !OrdinaryCar(car))
			continue;
		int32 handle = pool->GetIndex(car);
		if (lone[i].car != handle) {
			lone[i].car = handle;
			lone[i].since = 0;
			lone[i].used = false;
		}
		if (car->pDriver || car->m_nNumPassengers || car->m_nNumGettingIn) {
			lone[i].used = true;
			lone[i].since = 0;
			continue;
		}
		// an ordinary car only counts while it stands in the way
		if (!emergency && !TowOn(car)
			&& (car->GetMoveSpeed().MagnitudeSqr() > sq(0.02f) || !OnRoad(car->GetPosition()))) {
			lone[i].since = 0;
			continue;
		}
		if (emergency && !TowOn(car) && LeftAlone(car)) {
			lone[i].since = 0;
			continue;
		}
		uint32 wait = emergency ? TOW_ABANDONED : TOW_IN_THE_WAY;
		if (TowOn(car))
			lone[i].since = now - (wait - TOW_RETRY); // should that truck give up
		else if (!lone[i].since)
			lone[i].since = now;
		if (!allowed || TowOn(car) || now - lone[i].since < wait || TowRefuses(car, lone[i].used))
			continue;
		TowJob *job = FreeJob(emergency);
		if (!job)
			continue;
		if (car->VehicleCreatedBy != RANDOM_VEHICLE)
			Claim(car, false); // was parked, taken from there
		tow = job;
		TowRequest(car, nil, false);
		tow->roadOnly = !emergency;
		tow = towJobs;
		lone[i].since = now; // no truck model: not again at once
	}
}

// debug menu: what the tow trucks make of the empty car next to you
void
TowCheck(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (!player)
		return;
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *car = nil;
	int slot = -1;
	float best = sq(30.0f);
	for (int i = Min(pool->GetSize(), (int)NUMVEHICLES) - 1; i >= 0; i--) {
		CVehicle *v = pool->GetSlot(i);
		if (!v || v == FindPlayerVehicle() || v->pDriver || v->m_nNumPassengers || v->m_nNumGettingIn
			|| !(EmergencyCar(v) || OrdinaryCar(v)))
			continue;
		float dist = (v->GetPosition() - player->GetPosition()).MagnitudeSqr();
		if (dist < best) {
			best = dist;
			car = v;
			slot = i;
		}
	}
	if (!car) {
		TowSays("Tow check: no empty car or truck within 30 m.", true);
		return;
	}
	bool emergency = EmergencyCar(car);
	bool used = lone[slot].car == pool->GetIndex(car) && lone[slot].used;
	uint32 wait = emergency ? TOW_ABANDONED : TOW_IN_THE_WAY;
	uint32 waited = lone[slot].car == pool->GetIndex(car) && lone[slot].since ?
		CTimer::GetTimeInMilliseconds() - lone[slot].since : 0;
	const char *why = TowOn(car) ? "a truck is already called." : TowRefuses(car, used);
	if (!why && !Towing)
		why = "towing is switched off.";
	if (!why && (CTheScripts::IsPlayerOnAMission() || CGame::IsInInterior()))
		why = "no trucks during missions or indoors.";
	if (!why && !emergency && !OnRoad(car->GetPosition()))
		why = "it is not on the road.";
	if (!why && emergency)
		why = LeftAlone(car);
	if (!why && waited >= wait && !FreeJob(emergency))
		why = "all trucks are busy, it waits its turn.";
	static char text[96];
	if (why)
		sprintf(text, "Tow check: %s", why);
	else
		sprintf(text, "Tow check: counted, truck in %d s.", waited < wait ? (int)(wait - waited) / 1000 : 0);
	TowSays(text, true);
}

static void
UpdateTow(uint32 now)
{
	FindAbandoned(now);
	for (int i = 0; i < TOW_JOBS; i++) {
		tow = &towJobs[i];
		UpdateJob(now);
	}
	tow = towJobs;
}

// debug menu: the car you got out of last
void
TowMyCar(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (!player)
		return;
	CVehicle *car = player->m_pMyVehicle;
	if (player->InVehicle() || !car || !car->IsCar() || car->pDriver || car->GetStatus() == STATUS_WRECKED) {
		TowSays("Get out of a car first, then ask.", true);
		return;
	}
	TowJob *has = TowOn(car);
	if (has && has != towJobs) {
		TowSays("A tow truck is already on it.", true);
		return;
	}
	EndTow();
	bool was = Towing;
	Towing = true;
	if (car->VehicleCreatedBy == MISSION_VEHICLE) {
		TowSays("That car belongs to a mission.", true);
	} else {
		if (car->VehicleCreatedBy != RANDOM_VEHICLE)
			Claim(car, false); // parked ones too
		TowRequest(car, nil, true);
		TowSays("Tow truck called. Step away from the car.", true);
	}
	Towing = was;
}
