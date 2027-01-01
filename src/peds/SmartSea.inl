// The crew on the water and in the air: swimming, shooting while swimming, boats, helicopters.
// Included by SmartWorld.inl before UpdateCrew.

namespace SmartAI
{
// ---------------------------------------------------------------- the water

#define SWIM_DEPTH 1.2f      // nobody can stand in more than this
#define SAIL_DEPTH 2.0f

// The game's map of the water is coarse, it has some under beaches, piers and whole hills. So look for the ground,
// from "top" down: whoever stands above that is on land. Without it only just above the water, for bridges.
static bool
IsDeep(const CVector2D &at, float depth, float &level, float top = -1000.0f)
{
	if (!CWaterLevel::GetWaterLevelNoWaves(at.x, at.y, 0.0f, &level))
		return false;
	CColPoint point;
	CEntity *ent;
	return !CWorld::ProcessVerticalLine(CVector(at.x, at.y, Max(top, level + 2.5f)), level - depth, point, ent, true, false, false, false, false, false, nil);
}

// straight there without touching land, "side" is half the width of what is moving
static bool
OpenWater(const CVector &from, const CVector &to, float side, float depth)
{
	CVector2D along(to.x - from.x, to.y - from.y);
	float dist = along.Magnitude(), level;
	if (dist < 0.5f)
		return true;
	along = along / dist;
	for (float d = Min(4.0f, dist); ; d = Min(d + 8.0f, dist)) {
		if (!IsDeep(CVector2D(from.x + along.x * d, from.y + along.y * d), depth, level))
			return false;
		if (d >= dist)
			break;
	}
	for (int i = -1; i <= 1; i++) {
		if (i == 0 && side > 0.5f)
			continue;
		CVector shift(along.y * side * i, -along.x * side * i, 0.0f);
		CVector a(from.x, from.y, level + 0.4f), b(to.x, to.y, level + 0.4f);
		if (!CWorld::GetIsLineOfSightClear(a + shift, b + shift, true, false, false, false, false, false))
			return false;
	}
	return true;
}

#define SEA_GRID 40
#define SEA_LOOKS 220        // cells looked at in one search

struct SeaPlan {
	CVector goal, next;
	uint32 at;               // when it was made, 0 = none
	bool direct;
};

// The way round land: squares of water between here and there, the best one first.
// Ends at the water nearest to the goal when that is ashore.
static void
SearchWater(const CVector &from, const CVector &to, float side, float depth, CVector &next)
{
	static struct { int16 from; int16 cost; uint8 state; uint8 seen; } cell[SEA_GRID][SEA_GRID];
	static int16 open[SEA_GRID * SEA_GRID];
	enum { SQ_NEW, SQ_DRY, SQ_OPEN, SQ_DONE };
	next = to;
	float size = Clamp((to - from).Magnitude2D() / 16.0f, depth > 1.5f ? 10.0f : (to - from).Magnitude2D() < 40.0f ? 3.0f : 6.0f, 30.0f);
	CVector2D corner((from.x + to.x) * 0.5f - size * SEA_GRID / 2, (from.y + to.y) * 0.5f - size * SEA_GRID / 2);
	// let one square have its middle where he is
	corner.x = from.x - (Floor((from.x - corner.x) / size) + 0.5f) * size;
	corner.y = from.y - (Floor((from.y - corner.y) / size) + 0.5f) * size;
	#define SQ_AT(n) CVector2D(corner.x + ((n) % SEA_GRID + 0.5f) * size, corner.y + ((n) / SEA_GRID + 0.5f) * size)
	int sx = (from.x - corner.x) / size, sy = (from.y - corner.y) / size;
	if (sx < 0 || sy < 0 || sx >= SEA_GRID || sy >= SEA_GRID)
		return;
	memset(cell, 0, sizeof(cell));
	int start = sx + sy * SEA_GRID, num = 0, best = start;
	float bestLeft = (to - from).Magnitude2D(), level = 0.0f;
	if (!CWaterLevel::GetWaterLevelNoWaves(from.x, from.y, 0.0f, &level))
		return;
	cell[sy][sx].state = SQ_OPEN;
	cell[sy][sx].from = -1;
	open[num++] = start;
	for (int looks = 0; num > 0 && looks < SEA_LOOKS; looks++) {
		int pick = 0;
		float pickCost = 1e9f;
		for (int i = 0; i < num; i++) {
			int n = open[i];
			CVector2D at = SQ_AT(n);
			float cost = cell[n / SEA_GRID][n % SEA_GRID].cost * 0.1f + CVector2D(to.x - at.x, to.y - at.y).Magnitude() / size;
			if (cost < pickCost) {
				pickCost = cost;
				pick = i;
			}
		}
		int n = open[pick];
		open[pick] = open[--num];
		int x = n % SEA_GRID, y = n / SEA_GRID;
		cell[y][x].state = SQ_DONE;
		CVector2D at = SQ_AT(n);
		float left = CVector2D(to.x - at.x, to.y - at.y).Magnitude();
		if (left < bestLeft) {
			best = n;
			bestLeft = left;
		}
		if (left < size)
			break;
		for (int d = 0; d < 8; d++) {
			static const int8 dx[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, dy[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
			int nx = x + dx[d], ny = y + dy[d];
			if (nx < 0 || ny < 0 || nx >= SEA_GRID || ny >= SEA_GRID)
				continue;
			int m = nx + ny * SEA_GRID, cost = cell[y][x].cost + (d < 4 ? 10 : 14);
			if (cell[ny][nx].state == SQ_DRY || cell[ny][nx].state == SQ_DONE
				|| (cell[ny][nx].state == SQ_OPEN && cell[ny][nx].cost <= cost))
				continue;
			CVector2D there = SQ_AT(m);
			float l;
			if (cell[ny][nx].state == SQ_NEW && !IsDeep(there, depth, l)) {
				cell[ny][nx].state = SQ_DRY;
				continue;
			}
			if (!CWorld::GetIsLineOfSightClear(CVector(at.x, at.y, level + 0.4f), CVector(there.x, there.y, level + 0.4f), true, false, false, false, false, false))
				continue;
			if (cell[ny][nx].state != SQ_OPEN)
				open[num++] = m;
			cell[ny][nx].state = SQ_OPEN;
			cell[ny][nx].cost = cost;
			cell[ny][nx].from = n;
		}
	}
	if (best == start)
		return;
	// back along the way to the furthest place he can head for directly
	for (int n = best; n != start && n >= 0; n = cell[n / SEA_GRID][n % SEA_GRID].from) {
		CVector2D at = SQ_AT(n);
		next = CVector(at.x, at.y, level);
		if (OpenWater(from, next, side, depth))
			break;
	}
	#undef SQ_AT
}

static const CVector&
WaterWay(SeaPlan &plan, const CVector &from, const CVector &to, float side, float depth, uint32 now)
{
	static uint32 lastSearch;
	bool moved = (plan.goal - to).Magnitude2D() > 12.0f, there = (plan.next - from).Magnitude2D() < 4.0f + side;
	uint32 age = now - plan.at;
	if (plan.at && !moved && !there && age < (plan.direct ? 1000 : 15000)) {
		if (plan.direct)
			plan.next = to;
		return plan.next;
	}
	if (OpenWater(from, to, side, depth)) {
		plan.direct = true;
		plan.next = to;
	} else if (!plan.at || now - lastSearch >= 200) { // one search at a time
		lastSearch = now;
		plan.direct = false;
		SearchWater(from, to, side, depth, plan.next);
	} else
		return plan.next;
	plan.goal = to;
	plan.at = now;
	return plan.next;
}

// --------------------------------------------------------------- swimming

// The same strokes as the player's, they are in ped.ifp and fit every ped.

#define SWIMMERS 16
#define SWIM_SHOOT_RANGE 35.0f

static struct Swimmer {
	int32 ped;               // handle + 1
	uint32 seen;
	bool moving, fast, ashore; // ashore: where he is going is on land
	CVector way;             // straight there
	SeaPlan plan;
	CVector stuckPos;
	uint32 stuckAt;
	int tries;
	CVector goal;            // to see if he gets any nearer
	float left;
	uint32 leftAt;
	CVector landing;         // where he gets out when he cannot where you are
	uint32 landingAt;
	int32 foe;               // handle + 1
	uint32 nextShot;
	int shots;
	bool blocked;            // a friend or a wall in the line of fire
	bool gunOut;
} swimmers[SWIMMERS];

static Swimmer*
SwimmerOf(CPed *ped, bool make)
{
	int32 handle = CPools::GetPedPool()->GetIndex(ped) + 1;
	uint32 now = CTimer::GetTimeInMilliseconds();
	int oldest = 0;
	for (int i = 0; i < SWIMMERS; i++) {
		if (swimmers[i].ped == handle && now - swimmers[i].seen < 5000)
			return &swimmers[i];
		if (swimmers[i].ped == 0 || now - swimmers[i].seen > now - swimmers[oldest].seen)
			oldest = i;
	}
	if (!make)
		return nil;
	Swimmer &s = swimmers[oldest];
	memset(&s, 0, sizeof(s));
	s.ped = handle;
	s.seen = now;
	s.way = s.stuckPos = ped->GetPosition();
	s.stuckAt = now;
	return &s;
}

bool
CanSwim(CPed *ped)
{
	if (!bEnableSwimming || ped->IsPlayer() || ped->DyingOrDead())
		return false;
	if (ped->bIsSwimming)
		return true; // also when you send him home halfway
	return Enabled && CrewSwim && (IsCrew(ped) || SwimmerOf(ped, false));
}

void
StartSwim(CPed *ped)
{
	Swimmer &s = *SwimmerOf(ped, true);
	s.moving = false;
	s.stuckAt = CTimer::GetTimeInMilliseconds();
	s.stuckPos = ped->GetPosition();
	// what he was told on land does not count here, and must not send him back in when he gets out
	ped->SetObjectiveTimer(0);
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
	ped->m_nLastPedState = PED_IDLE;
}

static bool
IsLegBone(int id)
{
	return id == BONE_root || id == BONE_pelvis || (id >= BONE_l_thigh && id <= BONE_l_foot)
		|| (id >= BONE_r_thigh && id <= BONE_r_foot) || id >= 2000; // toes
}

// Shooting is made for somebody standing. Only take the upper body from it, the legs go on treading water.
static void
KeepLegsSwimming(CPed *ped, CAnimBlendAssociation *shooting)
{
	CAnimBlendClumpData *data = *RPANIMBLENDCLUMPDATA(ped->GetClump());
	for (int i = 0; data && i < shooting->numNodes && i < data->numFrames; i++)
		if (IsLegBone(data->frames[i].nodeID))
			shooting->GetNode(i)->sequence = nil;
}

static bool
IsGun(CPed *ped, int slot)
{
	CWeapon &weapon = ped->GetWeapon(slot);
	return weapon.m_eWeaponType != WEAPONTYPE_UNARMED && weapon.m_nAmmoTotal > 0
		&& CWeaponInfo::GetWeaponInfo(weapon.m_eWeaponType)->m_eWeaponFire == WEAPON_FIRE_INSTANT_HIT
		&& !CWeaponInfo::GetWeaponInfo(weapon.m_eWeaponType)->IsFlagSet(WEAPONFLAG_HEAVY);
}

// a gun he can use with wet hands, what he holds if it is one
static bool
TakeGun(CPed *ped)
{
	if (IsGun(ped, CWeaponInfo::GetWeaponInfo(ped->GetWeapon()->m_eWeaponType)->m_nWeaponSlot))
		return true;
	static const uint8 slots[] = { WEAPONSLOT_SUBMACHINEGUN, WEAPONSLOT_HANDGUN, WEAPONSLOT_RIFLE, WEAPONSLOT_SHOTGUN };
	for (int i = 0; i < ARRAY_SIZE(slots); i++)
		if (IsGun(ped, slots[i])) {
			ped->SetCurrentWeapon(ped->GetWeapon(slots[i]).m_eWeaponType);
			return true;
		}
	int model = CWeaponInfo::GetWeaponInfo(WEAPONTYPE_UZI)->m_nModelId;
	if (!CStreaming::HasModelLoaded(model)) {
		CStreaming::RequestModel(model, STREAMFLAGS_DEPENDENCY);
		return false;
	}
	ped->GiveWeapon(WEAPONTYPE_UZI, 1000);
	ped->SetCurrentWeapon(WEAPONTYPE_UZI);
	return true;
}

static void
PutGunAway(CPed *ped, Swimmer &s)
{
	if (!s.gunOut)
		return;
	s.gunOut = false;
	ped->ClearAimFlag();
	ped->ClearLookFlag();
	ped->m_pPointGunAt = nil;
	CAnimBlendAssociation *shooting = RpAnimBlendClumpGetAssociation(ped->GetClump(), CPed::GetPrimaryFireAnim(ped->GetWeapon()->GetInfo()));
	if (shooting) {
		shooting->flags |= ASSOC_DELETEFADEDOUT;
		shooting->blendDelta = -8.0f;
	}
	if (ped->bIsSwimming)
		ped->RemoveWeaponModel(-1);
}

static void
ShootFromWater(CPed *ped, Swimmer &s, uint32 now)
{
	CPed *foe = s.foe ? CPools::GetPedPool()->GetAt(s.foe - 1) : nil;
	if (!foe || foe->DyingOrDead() || s.moving) {
		PutGunAway(ped, s);
		return;
	}
	CVector to = (foe->InVehicle() ? foe->m_pMyVehicle->GetPosition() : foe->GetPosition()) - ped->GetPosition();
	ped->m_fRotationDest = to.Heading();
	if (!s.gunOut) {
		if (!TakeGun(ped))
			return;
		s.gunOut = true;
		s.nextShot = now + 400;
	}
	if (!ped->m_pWeaponModel)
		ped->AddWeaponModel(ped->GetWeapon()->GetInfo()->m_nModelId);
	if (!ped->bIsAimingGun || ped->m_pSeekTarget != foe)
		ped->SetAimFlag(foe); // turns his body and the gun
	if (ped->m_pPointGunAt != foe) {
		ped->m_pPointGunAt = foe;
		ped->m_pPointGunAt->RegisterReference((CEntity**)&ped->m_pPointGunAt);
	}

	CWeaponInfo *info = ped->GetWeapon()->GetInfo();
	AnimationId id = CPed::GetPrimaryFireAnim(info);
	CAnimBlendAssociation *shooting = RpAnimBlendClumpGetAssociation(ped->GetClump(), id);
	bool facing = Abs(CGeneral::LimitRadianAngle(ped->m_fRotationCur - ped->m_fRotationDest)) < DEGTORAD(20.0f);
	if (!shooting || shooting->blendDelta < 0.0f) {
		if (facing && now >= s.nextShot) {
			shooting = CAnimManager::BlendAnimation(ped->GetClump(), info->m_AnimToPlay, id, 8.0f);
			KeepLegsSwimming(ped, shooting);
			shooting->SetRun();
			if (shooting->currentTime == shooting->hierarchy->totalLength)
				shooting->SetCurrentTime(0.0f);
			s.shots = 3 + (CGeneral::GetRandomNumber() & 3);
			s.nextShot = now + 1500 + (CGeneral::GetRandomNumber() & 511);
		}
		return;
	}
	float t = shooting->currentTime;
	if (t > info->m_fAnimFrameFire && t - shooting->timeStep <= info->m_fAnimFrameFire && s.shots > 0) {
		s.shots--;
		CVector source = info->m_vecFireOffset;
		ped->TransformToNode(source, PED_HANDR);
		// not through a mate, you or a wall
		CColPoint point;
		CEntity *hit = nil;
		CVector aim = foe->InVehicle() ? foe->m_pMyVehicle->GetPosition() : foe->GetPosition();
		CWorld::pIgnoreEntity = ped;
		CWorld::ProcessLineOfSight(source, aim, point, hit, true, true, true, true, false, true);
		CWorld::pIgnoreEntity = nil;
		s.blocked = hit && hit != foe && (hit != foe->m_pMyVehicle || !foe->InVehicle())
			&& (hit->IsBuilding() || hit == FindPlayerPed() || hit == FindPlayerVehicle()
				|| (hit->IsPed() && IsCrew((CPed*)hit)) || (hit->IsVehicle() && IsCrewCar((CVehicle*)hit)));
		if (!s.blocked)
			ped->GetWeapon()->Fire(ped, &source);
		s.nextShot = now + 700 + (CGeneral::GetRandomNumber() & 511);
	}
	if (t > info->m_fAnimLoopEnd && s.shots > 0 && !s.blocked)
		shooting->Start(info->m_fAnimLoopStart);
}

// back on his feet, or on the way into a boat
static void
LeaveWater(CPed *ped)
{
	Swimmer *s = SwimmerOf(ped, false);
	if (s)
		PutGunAway(ped, *s);
	ped->bIsSwimming = false;
	ped->bAffectedByGravity = true;
	ped->m_nLastPedState = PED_NONE;
	ped->RemoveSwimAnims();
	CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 6.0f);
	if (!ped->m_pWeaponModel)
		ped->AddWeaponModel(ped->GetWeapon()->GetInfo()->m_nModelId);
	ped->SetPedState(PED_IDLE);
	ped->SetMoveState(PEDMOVE_STILL);
}

// Somewhere to stand up here, above the quay he is swimming against. The lowest place first, some canals have high walls.
static bool
FindQuay(CPed *ped, const CVector &way, float high, CVector &spot)
{
	CVector pos = ped->GetPosition();
	float heading = (way - pos).Heading();
	for (float up = 2.0f; up <= high; up += 2.5f)
		for (float r = 1.0f; r < 6.0f; r += 1.0f)
			for (int i = 0; i < 7; i++) {
				float angle = heading + ((i + 1) / 2) * (i & 1 ? 1 : -1) * DEGTORAD(28.0f);
				CVector top = pos + CVector(-Sin(angle) * r, Cos(angle) * r, up);
				CColPoint point;
				CEntity *ent;
				if (!CWorld::ProcessVerticalLine(top, pos.z + 0.2f, point, ent, true, false, false, false, false, false, nil)
					|| point.normal.z < 0.8f)
					continue;
				spot = point.point + CVector(0.0f, 0.0f, FEET_OFFSET);
				// not into a house: the way there must be open, straight up and then across
				CVector above(pos.x, pos.y, spot.z + 1.0f); // over the railing
				if (CWorld::GetIsLineOfSightClear(pos, above, true, false, false, false, false, false)
					&& CWorld::GetIsLineOfSightClear(above, spot + CVector(0.0f, 0.0f, 1.0f), true, false, false, false, false, false)
					&& !CWorld::TestSphereAgainstWorld(spot, 0.35f, ped, true, true, true, true, false, false)
					&& !CWorld::TestSphereAgainstWorld(spot + CVector(0.0f, 0.0f, 0.6f), 0.3f, ped, true, true, false, true, false, false))
					return true;
			}
	return false;
}

// The water goes on under some streets, and there are gaps in the walls. Then there is ground above him, up there.
static bool
FindGroundAbove(CPed *ped, CVector &spot)
{
	CVector pos = ped->GetPosition();
	CColPoint point;
	CEntity *ent;
	for (float up = 4.0f; up < 16.0f; up += 4.0f) {
		if (!CWorld::ProcessVerticalLine(pos + CVector(0.0f, 0.0f, up), pos.z + 0.5f, point, ent, true, false, false, false, false, false, nil))
			continue;
		spot = point.point + CVector(0.0f, 0.0f, FEET_OFFSET);
		if (point.normal.z > 0.8f && !CWorld::TestSphereAgainstWorld(spot, 0.35f, ped, true, true, true, true, false, false)
			&& CWorld::GetIsLineOfSightClear(spot, spot + CVector(0.0f, 0.0f, 25.0f), true, false, false, false, false, false))
			return true;
	}
	return false;
}

// He is swimming against something. Up a quay wall the way you do it, and if that does not work he is up there anyway.
static void
GetOutOfWater(CPed *ped, Swimmer &s, uint32 now)
{
	// round and round and never any nearer is stuck as well
	float left = (s.goal - ped->GetPosition()).Magnitude2D();
	if (!s.moving || left < s.left - 2.0f) {
		s.left = s.moving ? left : 10000.0f;
		s.leftAt = now;
	} else if (now - s.leftAt > 30000) {
		s.leftAt = now;
		s.stuckAt = now - 1500;
		s.stuckPos = ped->GetPosition();
		s.tries = Max(s.tries, 3);
	}
	if (!s.moving || (ped->GetPosition() - s.stuckPos).Magnitude2D() > 1.0f) {
		s.stuckPos = ped->GetPosition();
		s.stuckAt = now;
		if (!s.moving)
			s.tries = 0;
		return;
	}
	if (now - s.stuckAt < 1500)
		return;
	s.stuckAt = now;
	s.tries++;
	s.plan.at = 0; // look for another way
	if (!s.ashore)
		return;
	CColPoint front, top, behind;
	if (s.tries <= 2 && ped->CanPedClimbingThis(front, top, behind)) {
		LeaveWater(ped);
		ped->StartClimbing(front, top, behind);
		return;
	}
	CVector spot;
	if ((s.tries >= 2 && FindQuay(ped, s.way, s.tries > 2 ? 12.0f : 4.5f, spot)) || (s.tries >= 4 && FindGroundAbove(ped, spot))) {
		LeaveWater(ped);
		ped->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		ped->SetPosition(spot);
		ped->bIsStanding = true;
	} else if (s.tries > 4 && ped->m_leader) {
		LeaveWater(ped);
		if (!ped->WarpPedToNearLeaderOffScreen())
			ped->SetPedState(PED_IDLE); // he goes on swimming by himself
	}
}

// Every frame, instead of the walking animations. Where he swims is decided in SwimDuty.
void
Swim(CPed *ped)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	Swimmer &s = *SwimmerOf(ped, true);
	s.seen = now;
	// left over from the jump in, nothing ends it while he swims and he would not take orders
	ped->bIsInTheAir = false;
	ped->bIsLanding = false;
	if (ped->m_nPedState != PED_SWIM && ped->IsPedInControl())
		ped->SetPedState(PED_SWIM); // something scared him or hit him, he cannot do much about it here
	if (ped->m_nPedState != PED_SWIM)
		return;
	if (ped->m_pFire)
		ped->m_pFire->Extinguish();
	ped->m_nWaitState = WAITSTATE_FALSE;

	static const AnimationId dry[] = { ANIM_STD_ROLLOUT_LHS, ANIM_STD_ROLLOUT_RHS, ANIM_STD_FALL, ANIM_STD_FALL_GLIDE,
		ANIM_STD_JUMP_GLIDE, ANIM_STD_JUMP_LAUNCH, ANIM_STD_FALL_ONBACK, ANIM_STD_FALL_LAND };
	for (int i = 0; i < ARRAY_SIZE(dry); i++) {
		CAnimBlendAssociation *assoc = RpAnimBlendClumpGetAssociation(ped->GetClump(), dry[i]);
		if (assoc) {
			assoc->flags |= ASSOC_DELETEFADEDOUT;
			assoc->blendDelta = -4.0f;
		}
	}

	CVector pos = ped->GetPosition();
	pos.z = mod_Buoyancy.m_waterlevel - 0.41f; // the player's
	ped->SetPosition(pos);

	CVector to = s.way - pos;
	to.z = 0.0f;
	bool moving = s.moving && to.Magnitude2D() > 0.7f;
	AnimationId stroke = !moving ? ANIM_STD_SWIM_TREAD : s.fast ? ANIM_STD_SWIM_CRAWL : ANIM_STD_SWIM_BREAST;
	CAnimBlendAssociation *now_ = RpAnimBlendClumpGetAssociation(ped->GetClump(), stroke);
	if (!now_ || now_->blendDelta < 0.0f)
		CAnimManager::BlendAnimation(ped->GetClump(), ASSOCGRP_STD, stroke, 4.0f);

	if (moving) {
		ped->m_fRotationDest = to.Heading();
		float turn = Abs(CGeneral::LimitRadianAngle(ped->m_fRotationCur - ped->m_fRotationDest));
		if (turn < DEGTORAD(70.0f) && ped->m_vecMoveSpeed.Magnitude2D() < (s.fast ? 0.1f : 0.05f))
			ped->ApplyMoveForce(ped->GetForward() * 0.7f);
		if (s.fast) {
			DMAudio.PlayOneShot(ped->m_audioEntityId, SOUND_MOVING_IN_WATER, 0.0f);
			RwRGBA spray = { 48, 48, 64, 0 };
			CParticle::AddParticle(PARTICLE_WATERSPRAY, pos + ped->GetForward() * 0.25f + CVector(0.0f, 0.0f, 1.0f), -ped->m_vecMoveSpeed, nil, 0.6f, spray);
		}
	}
	ped->ApplyMoveForce(CVector(-ped->m_vecMoveSpeed.x * 3.0f, -ped->m_vecMoveSpeed.y * 3.0f, 0.0f));
	ped->m_vecMoveSpeed.z = 0.0f;

	ShootFromWater(ped, s, now);
	GetOutOfWater(ped, s, now);
}

// You are up on a bridge or behind a cliff: a pavement near the water, on the way to you, not where he has tried.
static bool
PickLanding(const CVector &pos, const CVector &goal, bool tried, CVector &landing)
{
	float best = 900.0f;
	for (int i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++) {
		if (ThePaths.m_pathNodes[i].bDisabled)
			continue;
		CVector at = ThePaths.m_pathNodes[i].GetPosition();
		float dist = (at - pos).Magnitude2D(), cost = dist + 0.7f * (goal - at).Magnitude2D() + 6.0f * Max(at.z - pos.z - 2.0f, 0.0f);
		if (cost >= best || at.z - pos.z > 9.0f || (tried && dist < 45.0f))
			continue;
		best = cost;
		landing = at;
	}
	return best < 900.0f;
}

static void
SwimTo(CPed *ped, const CVector &where, float stop, uint32 now)
{
	Swimmer &s = *SwimmerOf(ped, true);
	CVector pos = ped->GetPosition(), goal = where;
	if (stop == 0.0f) {
		if ((where.z - pos.z > 13.0f || s.tries >= 5) && (!s.landingAt || now - s.landingAt > 40000 || s.tries >= 5)) {
			if (PickLanding(pos, where, s.tries >= 5, s.landing)) {
				s.landingAt = now;
				s.plan.at = 0;
			}
			s.tries = 0;
		}
		if (s.landingAt && now - s.landingAt <= 40000)
			goal = s.landing;
	} else
		s.landingAt = 0;
	if ((goal - s.goal).Magnitude2D() > 15.0f) {
		s.left = 10000.0f;
		s.leftAt = now;
	}
	s.goal = goal;
	float dist = (goal - pos).Magnitude2D(), level;
	s.ashore = !IsDeep(goal, SWIM_DEPTH, level, goal.z + 0.5f);
	// a little room before he starts and stops, or he does it all the time
	s.moving = stop == 0.0f || dist > (s.moving ? stop : stop + 2.0f);
	s.fast = true; // he never gets tired
	if (!s.moving)
		return;
	s.way = WaterWay(s.plan, pos, goal, 0.4f, SWIM_DEPTH, now);
	// the last bit to the beach or to the wall
	if (s.ashore && (s.way - pos).Magnitude2D() < 4.0f)
		s.way = goal;
}

// Sent home in the middle of the sea: ashore, wherever that is.
static void
UpdateSwimmers(uint32 now)
{
	for (int i = 0; i < SWIMMERS; i++) {
		CPed *ped = swimmers[i].ped && now - swimmers[i].seen < 1000 ? CPools::GetPedPool()->GetAt(swimmers[i].ped - 1) : nil;
		if (!ped || !ped->bIsSwimming || IsCrew(ped))
			continue;
		swimmers[i].foe = 0;
		int node = ThePaths.FindNodeClosestToCoors(ped->GetPosition(), PATH_PED, 999.0f);
		if (node >= 0)
			SwimTo(ped, ThePaths.m_pathNodes[node].GetPosition(), 0.0f, now);
	}
}

// ------------------------------------------------------------ on somebody's deck

static CVehicle*
DeckOf(CPed *ped)
{
	CEntity *on = ped->m_attachedTo;
	return on && on->IsVehicle() && ((CVehicle*)on)->IsBoat() ? (CVehicle*)on : nil;
}

static bool
Floats(CVehicle *boat)
{
	return boat->GetStatus() != STATUS_WRECKED && boat->m_fHealth > 250.0f && boat->GetUp().z > 0.4f;
}

// Boats have one seat. The others stand on the deck, where there is some.
static bool
FindDeckSpot(CVehicle *boat, CPed *forWhom, CVector &offset)
{
	CBox &box = boat->GetColModel()->boundingBox;
	CVector helm = ((CVehicleModelInfo*)CModelInfo::GetModelInfo(boat->GetModelIndex()))->GetFrontSeatPosn();
	float best = 1000.0f;
	for (float y = box.min.y * 0.85f; y < box.max.y * 0.6f; y += 0.7f)
		for (int k = -1; k <= 1; k++) {
			float x = k * box.max.x * 0.45f;
			if (Abs(y - helm.y) < 1.0f && Abs(x) < 0.9f)
				continue;
			bool taken = false;
			for (int i = 0; i < CREW_SIZE; i++) {
				CPed *mate = CrewPed(i);
				if (mate && mate != forWhom && mate->m_attachedTo == boat
					&& (CVector(x, y, 0.0f) - mate->m_vecAttachOffset).Magnitude2D() < 0.75f)
					taken = true;
			}
			if (taken)
				continue;
			CVector top = boat->GetMatrix() * CVector(x, y, box.max.z + 1.0f);
			CColPoint point;
			CEntity *ent;
			if (!CWorld::ProcessVerticalLine(top, top.z - (box.max.z - box.min.z) - 1.5f, point, ent, false, true, false, false, false, false, nil)
				|| ent != boat || point.normal.z < 0.7f)
				continue;
			CVector local = Multiply3x3(point.point - boat->GetPosition(), boat->GetMatrix());
			float z = local.z + FEET_OFFSET, step = z - helm.z;
			if (step < -0.7f || step > 1.2f)
				continue; // the roof, or the bottom under the engine
			float cost = Abs(y - (helm.y - 1.6f)) + Abs(x) * 0.5f + Abs(step);
			if (cost < best) {
				best = cost;
				offset = CVector(x, y, z);
			}
		}
	return best < 1000.0f;
}

static bool
BoardDeck(int i, CPed *ped, CVehicle *boat)
{
	CVector offset;
	if (!FindDeckSpot(boat, ped, offset))
		return false;
	CrewNote(i, "climbs on deck", boat);
	if (ped->bIsSwimming)
		LeaveWater(ped);
	DropOrder(ped);
	ped->AttachPedToEntity(boat, offset, 0, PI, ped->GetWeapon()->m_eWeaponType);
	return true;
}

static void
LeaveDeck(CPed *ped)
{
	ped->SetObjectiveTimer(0);
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
	ped->DettachPedFromEntity();
}

static void
DeckDuty(int i, CPed *ped, CVehicle *playerBoat, uint32 now)
{
	CVehicle *boat = DeckOf(ped);
	CrewNote(i, "stands on deck", boat);
	bool stays = Floats(boat) && (boat == playerBoat || IsCrewCar(boat));
	if (!stays && (!Floats(boat) || boat->GetMoveSpeed().Magnitude() < 0.1f)) {
		LeaveDeck(ped);
		return;
	}
	CPed *enemy = CrewEnemy(ped, now, 45.0f);
	if (enemy) {
		if (!Fighting(ped) || ped->m_pedInObjective != enemy) {
			DropOrder(ped);
			Order(ped, OBJECTIVE_KILL_CHAR_ON_FOOT, enemy);
		}
		KeepOrder(ped, 3000);
	} else {
		if (ped->m_objective != OBJECTIVE_NONE && ped->IsPedInControl())
			DropOrder(ped);
		KeepOrder(ped, 1500);
		ped->m_fRotationDest = boat->GetForward().Heading();
	}
}

// ---------------------------------------------------------------- own boats

#define BOAT_LOOK_DIST 120.0f   // you are in one, so it is worth a run

static int32 boatGoal[CREW_SIZE];       // boat he is going to, handle + 1
static SeaPlan sailPlan[CREW_SIZE];
static uint32 noBoatSince[CREW_SIZE];
static uint32 sailStopped[CREW_SIZE];   // since when he gets no closer

static CVehicle*
FindBoat(int i, CPed *ped, uint32 now, bool &asDriver)
{
	CVehiclePool *pool = CPools::GetVehiclePool();
	CVehicle *best = nil;
	float bestCost = BOAT_LOOK_DIST;
	for (int n = pool->GetSize() - 1; n >= 0; n--) {
		CVehicle *boat = pool->GetSlot(n);
		if (!boat || !boat->IsBoat() || boat == FindPlayerVehicle() || !Floats(boat) || boat->m_fHealth < 400.0f
			|| boat->VehicleCreatedBy == MISSION_VEHICLE || boat->GetModelIndex() == MI_SKIMMER || Avoids(i, boat, now))
			continue;
		float cost = (boat->GetPosition() - ped->GetPosition()).Magnitude(), level;
		int32 handle = pool->GetIndex(boat) + 1;
		if (cost >= bestCost || !CWaterLevel::GetWaterLevelNoWaves(boat->GetPosition().x, boat->GetPosition().y, 0.0f, &level))
			continue;
		bool taken = IsCrewCar(boat);
		for (int j = 0; j < CREW_SIZE && !taken; j++)
			if (j != i && CrewPed(j) && boatGoal[j] == handle && !CrewPed(j)->InVehicle())
				taken = true;
		CVector spot;
		if (taken ? !FindDeckSpot(boat, ped, spot) : boat->pDriver || boat->m_nNumGettingIn || !boat->CanPedOpenLocks(ped))
			continue;
		if (boat->GetMoveSpeed().Magnitude() > (taken ? 0.25f : 0.1f))
			continue;
		best = boat;
		bestCost = cost;
		asDriver = !taken;
	}
	return best;
}

static void
TakeHelm(int i, CPed *ped, CVehicle *boat)
{
	CrewNote(i, "takes a boat", boat);
	if (ped->bIsSwimming)
		LeaveWater(ped);
	DropOrder(ped);
	ped->m_objective = OBJECTIVE_ENTER_CAR_AS_DRIVER;
	ped->WarpPedIntoCar(boat);
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
	KeepOrder(ped, 1500);
	boat->AutoPilot.m_nCarMission = MISSION_NONE;
	boat->AutoPilot.m_nCruiseSpeed = 0;
	boat->AutoPilot.m_nTempAction = TEMPACT_NONE;
	boat->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	boatGoal[i] = 0;
	sailPlan[i].at = 0;
	sailStopped[i] = 0;
}

// how far from the side of the boat
static float
FromBoat(CPed *ped, CVehicle *boat, float &above)
{
	CBox &box = boat->GetColModel()->boundingBox;
	CVector local = Multiply3x3(ped->GetPosition() - boat->GetPosition(), boat->GetMatrix());
	above = local.z;
	return CVector2D(Max(Abs(local.x) - box.max.x, 0.0f), Max(Max(local.y - box.max.y, box.min.y - local.y), 0.0f)).Magnitude();
}

static uint32 wadeUntil[CREW_SIZE];     // the way finder keeps out of deep water, for now he goes straight on

// where he goes into the water
static struct Shore {
	CVector goal, dry, wet;
	uint32 at;               // when it was picked, 0 = none
	uint32 failed;           // directions that led nowhere
	int way;
	float left;              // to see if he gets on
	uint32 leftAt;
	bool wading;
	int stuck;
} shores[CREW_SIZE];

bool
Wades(CPed *ped)
{
	uint32 now = CTimer::GetTimeInMilliseconds();
	for (int i = 0; i < CREW_SIZE; i++)
		if (wadeUntil[i] > now && wadeUntil[i] - now < 5000 && CrewPed(i) == ped)
			return true;
	return false;
}

#define SHORE_WAYS 16
#define SHORE_REACH 70.0f

// The nearest edge of the water around him, rather on the side he wants to go and not behind a house.
static bool
PickShore(CPed *ped, Shore &s, const CVector &goal)
{
	CVector pos = ped->GetPosition();
	float best = 1e9f;
	for (int way = 0; way < SHORE_WAYS; way++) {
		if (s.failed & (1 << way))
			continue;
		float angle = way * TWOPI / SHORE_WAYS, level;
		CVector dir(Cos(angle), Sin(angle), 0.0f);
		for (float d = 1.0f; d < SHORE_REACH; d += d < 12.0f ? 1.5f : 3.0f) {
			CVector at = pos + dir * d;
			if (!IsDeep(at, SWIM_DEPTH, level, pos.z + 25.0f))
				continue;
			at.z = level;
			CVector dry = pos + dir * Max(d - 4.0f, 0.0f);
			CColPoint point;
			CEntity *ent;
			if (CWorld::ProcessVerticalLine(CVector(dry.x, dry.y, pos.z + 6.0f), level - 1.0f, point, ent, true, false, false, false, false, false, nil))
				dry.z = point.point.z + FEET_OFFSET;
			float cost = d + 0.8f * (goal - at).Magnitude2D() + 2.0f * Max(Abs(dry.z - pos.z) - 2.0f, 0.0f);
			if (d > 5.0f && !CWorld::GetIsLineOfSightClear(pos + CVector(0.0f, 0.0f, 0.6f), dry + CVector(0.0f, 0.0f, 0.6f), true, false, false, false, false, false))
				cost += 35.0f;
			if (cost < best) {
				best = cost;
				s.dry = dry;
				s.wet = at + dir * 4.0f;
				s.way = way;
			}
			break;
		}
	}
	return best < 1e9f;
}

// Over a railing or a wall that is too high to jump.
static bool
GetOver(CPed *ped, const CVector &way)
{
	CVector pos = ped->GetPosition(), dir = way - pos;
	dir.z = 0.0f;
	dir.Normalise();
	for (float up = 0.8f; up < 3.5f; up += 0.6f) {
		CVector above = pos + CVector(0.0f, 0.0f, up);
		if (!CWorld::GetIsLineOfSightClear(pos, above, true, false, false, false, false, false))
			return false;
		for (float r = 1.2f; r < 4.0f; r += 0.7f) {
			CVector at = above + dir * r;
			// that has to be behind the wall, not in front of it
			if (!CWorld::GetIsLineOfSightClear(above, at, true, false, false, true, false, false))
				break;
			if (CWorld::GetIsLineOfSightClear(pos, at - CVector(0.0f, 0.0f, up), true, false, false, true, false, false)
				|| CWorld::TestSphereAgainstWorld(at, 0.4f, ped, true, true, true, true, false, false)
				|| CWorld::TestSphereAgainstWorld(at - CVector(0.0f, 0.0f, 0.6f), 0.35f, ped, true, true, true, true, false, false))
				continue;
			ped->SetPosition(at);
			ped->SetMoveSpeed(dir * 0.04f);
			ped->bIsStanding = false;
			return true;
		}
	}
	return false;
}

// From the land towards something on the water: to the edge, then in.
static void
WalkIntoWater(int i, CPed *ped, const CVector &goal, uint32 now)
{
	static uint32 lastPick;
	Shore &s = shores[i];
	CVector pos = ped->GetPosition();
	if (now - s.at > 60000)
		s.failed = 0;
	if (!s.at || now - s.at > 60000 || (s.goal - goal).Magnitude2D() > 25.0f || s.failed & (1 << s.way)) {
		if (now - lastPick < 200 && now >= lastPick)
			return; // one at a time, it takes some looking around
		lastPick = now;
		if (!PickShore(ped, s, goal)) {
			s.failed = 0;
			s.at = 0;
			RunAfter(ped, FindPlayerPed());
			return;
		}
		s.goal = goal;
		s.at = s.leftAt = now;
		s.left = 1000.0f;
		s.stuck = 0;
	}
	CVector2D edge(s.wet.x - pos.x, s.wet.y - pos.y);
	bool wade = (s.dry - pos).Magnitude2D() < 3.0f || edge.Magnitude() < 7.0f;
	float left = wade ? edge.Magnitude() : (s.dry - pos).Magnitude2D();
	if (wade != s.wading || left < s.left - 1.0f) {
		s.wading = wade;
		s.left = left;
		s.leftAt = now;
	} else if (now - s.leftAt > (wade ? 1200 : 5000)) {
		s.leftAt = now;
		bool far_ = !ped->GetIsOnScreen() || (pos - TheCamera.GetPosition()).Magnitude() > 25.0f;
		int numFailed = 0;
		for (int way = 0; way < SHORE_WAYS; way++)
			numFailed += (s.failed >> way) & 1;
		CColPoint front, top, behind;
		s.stuck++;
		if (wade && s.stuck == 2 && ped->CanPedClimbingThis(front, top, behind))
			ped->StartClimbing(front, top, behind);
		else if (wade && s.stuck >= 3 && (far_ || s.stuck >= 5) && GetOver(ped, s.wet))
			s.left = 1000.0f;
		else if (wade && s.stuck < 6)
			ped->SetJump(); // over the railing
		else if (numFailed >= 3 && far_) {
			// no way through, but nobody sees that
			float level;
			if (CWaterLevel::GetWaterLevelNoWaves(s.wet.x, s.wet.y, 0.0f, &level)) {
				ped->SetMoveSpeed(0.0f, 0.0f, 0.0f);
				ped->SetPosition(CVector(s.wet.x, s.wet.y, level + 0.3f));
			}
		} else
			s.failed |= 1 << s.way;
	}
	if (wade)
		wadeUntil[i] = now + 1000;
	CVector spot = wade ? s.wet : s.dry;
	if (ped->m_objective != OBJECTIVE_RUN_TO_AREA || (ped->m_nextRoutePointPos - spot).Magnitude2D() > 1.0f) {
		DropOrder(ped);
		ped->SetObjective(OBJECTIVE_RUN_TO_AREA, spot);
	}
	KeepOrder(ped, 1500);
}

// true: he is on his way or has arrived
static bool
GoToBoat(int i, CPed *ped, CVehicle *boat, bool asDriver, uint32 now)
{
	float above, away = FromBoat(ped, boat, above);
	float speed = (boat->GetMoveSpeed() - ped->GetMoveSpeed()).Magnitude();
	if (away < 2.0f && above > -3.5f && above < 5.0f && speed < 0.2f) {
		if (asDriver)
			TakeHelm(i, ped, boat);
		else if (!BoardDeck(i, ped, boat))
			return false;
		boatGoal[i] = 0;
		return true;
	}
	CrewNote(i, asDriver ? "goes to a boat" : boat == FindPlayerVehicle() ? "comes to your boat" : "goes to a mate's boat", boat);
	boatGoal[i] = CPools::GetVehiclePool()->GetIndex(boat) + 1;
	if (!GetsCloser(i, ped, boat, now)) {
		boatGoal[i] = 0;
		return false;
	}
	if (ped->bIsSwimming)
		SwimTo(ped, boat->GetPosition(), 0.0f, now);
	else
		WalkIntoWater(i, ped, boat->GetPosition(), now);
	return true;
}

// open water around you where you do not look
static bool
FindHiddenWater(CVector &pos)
{
	CVector me = FindPlayerCoors();
	for (int attempt = 0; attempt < 10; attempt++) {
		float angle = CGeneral::GetRandomNumberInRange(0.0f, TWOPI), dist = CGeneral::GetRandomNumberInRange(55.0f, 85.0f), level;
		pos = me + CVector(Cos(angle) * dist, Sin(angle) * dist, 0.0f);
		if (!IsDeep(pos, 3.0f, level, me.z + 60.0f))
			continue;
		pos.z = level + 0.6f;
		int16 colliding;
		CWorld::FindObjectsKindaColliding(pos, 9.0f, true, &colliding, 2, nil, false, true, true, true, false);
		if (colliding == 0 && !TheCamera.IsSphereVisible(pos, 9.0f) && OpenWater(pos, me, 2.0f, SAIL_DEPTH))
			return true;
	}
	return false;
}

static void
PutBoat(CVehicle *boat, const CVector &pos)
{
	CVector dir = FindPlayerCoors() - pos;
	dir.z = 0.0f;
	dir.Normalise();
	boat->GetForward() = dir;
	boat->GetRight() = CVector(dir.y, -dir.x, 0.0f);
	boat->GetUp() = CVector(0.0f, 0.0f, 1.0f);
	boat->SetPosition(pos);
	boat->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	boat->SetTurnSpeed(0.0f, 0.0f, 0.0f);
}

// You are far off in a boat and there was none for him: he comes in one like yours from where you do not look.
static void
GetHiddenBoat(uint32 now)
{
	static uint32 next;
	if (now < next && next - now < 5000)
		return;
	next = now + 1500;
	CVehicle *yours = FindPlayerVehicle();
	if (!yours || !yours->IsBoat() || CPools::GetVehiclePool()->GetNoOfFreeSpaces() < 8)
		return;
	CVector me = FindPlayerCoors(), pos;
	int model = yours->GetModelIndex() == MI_SKIMMER ? MI_SPEEDER : yours->GetModelIndex();
	if (!CStreaming::HasModelLoaded(model))
		return;
	if (!FindHiddenWater(pos))
		return;
	CVehicle *boat = nil;
	for (int i = 0; i < CREW_SIZE; i++) {
		CPed *ped = CrewPed(i);
		if (!ped || ped->DyingOrDead() || ped->InVehicle() || ped->m_attachedTo || !ped->IsPedInControl() || !noBoatSince[i]
			|| ped->GetIsOnScreen() || (ped->GetPosition() - me).Magnitude() < 45.0f)
			continue;
		if (!boat) {
			boat = new CBoat(model, RANDOM_VEHICLE);
			PutBoat(boat, pos);
			boat->bEngineOn = true;
			boat->bExtendedRange = true;
			CWorld::Add(boat);
			TakeHelm(i, ped, boat);
		} else {
			ped->SetPosition(pos + CVector(0.0f, 0.0f, 2.0f));
			if (!BoardDeck(i, ped, boat))
				break;
		}
		noBoatSince[i] = 0;
	}
}

static bool
CrewDeckHand(CVehicle *boat)
{
	for (int i = 0; i < CREW_SIZE; i++)
		if (CrewPed(i) && CrewPed(i)->m_attachedTo == boat)
			return true;
	return false;
}

static bool
WaitForDeckHand(int driver, CVehicle *boat)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(boat) + 1;
	for (int i = 0; i < CREW_SIZE; i++)
		if (i != driver && CrewPed(i) && boatGoal[i] == handle && !CrewPed(i)->InVehicle() && !CrewPed(i)->m_attachedTo
			&& (CrewPed(i)->GetPosition() - boat->GetPosition()).Magnitude() < 25.0f)
			return true;
	return false;
}

static struct BoatWatch {
	CVector pos;
	uint32 at;               // still there since
	uint32 backUntil;
	int tries;
	uint32 farSince;
} boatWatch[CREW_SIZE];

static void
CrewSail(int i, CPed *ped, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *boat = ped->m_pMyVehicle;
	CVector me = FindPlayerCoors(), pos = boat->GetPosition();
	float dist = (me - pos).Magnitude2D(), size = boat->GetColModel()->boundingSphere.radius, level;
	CrewNote(i, "steers a boat", boat);
	KeepOrder(ped, 1500);
	boat->bExtendedRange = true;
	if (!Floats(boat) || (ped->m_objective == OBJECTIVE_LEAVE_CAR && !crewHolding)) {
		if (ped->m_objective != OBJECTIVE_LEAVE_CAR)
			Order(ped, OBJECTIVE_LEAVE_CAR, boat);
		return;
	}
	// you left the water: as close as he gets, then the rest on foot
	bool ashore = !player->bIsSwimming && !(FindPlayerVehicle() && (FindPlayerVehicle()->IsBoat() || FindPlayerVehicle()->IsRealHeli()))
		&& !IsDeep(me, SWIM_DEPTH, level, me.z + 0.5f) && !(player->m_pCurrentPhysSurface && player->m_pCurrentPhysSurface->IsVehicle());
	if (!sailStopped[i] || boat->GetMoveSpeed().Magnitude() > 0.06f)
		sailStopped[i] = now;
	float stop = size + (FindPlayerVehicle() ? FindPlayerVehicle()->GetColModel()->boundingSphere.radius + 6.0f : 7.0f);
	bool arrived = dist < stop && FindPlayerSpeed().Magnitude() < 0.15f;
	if (ashore && !crewHolding && (dist < 30.0f || now - sailStopped[i] > 4000) && boat->GetMoveSpeed().Magnitude() < 0.05f
		&& (arrived || now - sailStopped[i] > 2500)) {
		Order(ped, OBJECTIVE_LEAVE_CAR, boat);
		return;
	}
	if (boat->GetStatus() != STATUS_PHYSICS)
		boat->SetStatus(STATUS_PHYSICS);
	if (crewHolding || arrived || WaitForDeckHand(i, boat)) {
		boat->AutoPilot.m_nCarMission = MISSION_NONE;
		boat->AutoPilot.m_nCruiseSpeed = 0;
		boat->AutoPilot.m_nTempAction = TEMPACT_NONE;
		boatWatch[i].at = now;
		return;
	}
	// aground: back off. Lost: he comes out somewhere near you, when you see neither place.
	BoatWatch &watch = boatWatch[i];
	if ((pos - watch.pos).Magnitude2D() > 4.0f || now - watch.at > 10000) {
		if ((pos - watch.pos).Magnitude2D() > 25.0f)
			watch.tries = 0;
		if (watch.tries == 0 || now - watch.at > 10000)
			watch.pos = pos;
		watch.at = now;
	}
	if (dist < 130.0f)
		watch.farSince = now;
	if ((watch.tries >= 4 || now - watch.farSince > 12000) && dist > 60.0f && !boat->GetIsOnScreen()) {
		CVector hidden;
		if (FindHiddenWater(hidden)) {
			PutBoat(boat, hidden);
			sailPlan[i].at = 0;
			watch.pos = hidden;
			watch.tries = 0;
			watch.at = watch.farSince = now;
			return;
		}
	}
	if (now < watch.backUntil)
		return;
	if (now - watch.at > 2500) {
		watch.tries++;
		watch.at = now;
		watch.backUntil = now + 1800;
		sailPlan[i].at = 0;
		boat->AutoPilot.m_nTempAction = TEMPACT_REVERSE;
		boat->AutoPilot.m_nTimeTempAction = watch.backUntil;
		return;
	}
	// not into your stern: beside you, each on his side
	CVector goal = me;
	if (FindPlayerVehicle() && dist < 80.0f)
		goal += FindPlayerVehicle()->GetRight() * (stop * (i & 1 ? 1.0f : -1.0f)) - FindPlayerVehicle()->GetForward() * (stop * (i / 2));
	if (!IsDeep(goal, SAIL_DEPTH, level))
		goal = me;
	boat->AutoPilot.m_vecDestinationCoors = WaterWay(sailPlan[i], pos, goal, boat->GetColModel()->boundingBox.max.x + 0.5f, SAIL_DEPTH, now);
	boat->AutoPilot.m_nCarMission = MISSION_GOTOCOORDS_ASTHECROWSWIMS;
	boat->AutoPilot.m_nTempAction = TEMPACT_NONE;
	float left = (boat->AutoPilot.m_vecDestinationCoors - pos).Magnitude2D();
	float cruise = FindPlayerSpeed().Magnitude2D() * 50.0f + (dist - stop) * 0.5f;
	CVector2D ahead = boat->GetForward(), way = boat->AutoPilot.m_vecDestinationCoors - pos;
	way.Normalise();
	float turn = DotProduct2D(ahead, way);
	if (turn < 0.7f)
		cruise = Min(cruise, 14.0f);
	if (!sailPlan[i].direct)
		cruise = Min(cruise, 12.0f + left * 0.4f); // round a corner
	boat->AutoPilot.m_nCruiseSpeed = Clamp(cruise, 7.0f, 60.0f);
}

// --------------------------------------------------------------- helicopters

#define FLY_OVER 14.0f       // above the roofs
#define FLY_ABOVE_YOU 20.0f
#define PAD_ROOM 6.5f        // the blades need this much

enum { FL_GROUND, FL_FLY, FL_LAND };

static struct Flight {
	int32 car;               // handle + 1
	int stage;
	uint32 since;
	CVector pad;
	CVector hold;            // where he hovers when told to stay
	bool holds;
	uint32 nextLook;
	int look;
	uint32 behindSince;
	float room;              // free around the pad
	uint32 blockedSince;     // something drove onto it
	float low;               // how far down he got, and when
	uint32 lowAt;
	bool ghost;              // caught on something, goes through it
	uint32 youDownSince;     // your helicopter stands
	uint32 wetSince;         // you swim or have a boat
	bool sea;                // the pad is on the water, they jump out there
	CVector wasAt;           // hangs in the air here
	uint32 wasAtSince;
} flights[CREW_SIZE];

static bool
IsHeli(CVehicle *car)
{
	return car && car->IsCar() && car->IsRealHeli() && car->GetModelIndex() != MI_RCRAIDER && car->GetModelIndex() != MI_RCGOBLIN;
}

static float
HeliBase(CVehicle *heli)
{
	return ((CAutomobile*)heli)->GetHeightAboveRoad();
}

// ------- into a helicopter
// He picks a door and stays with it, and no two of them run to the same one. Whoever has been next to it
// for a while and is still outside gets put at the door, and into the seat if that does not help either.

#define BOARD_HELP 4500       // ms next to it
#define BOARD_SEAT 7500

static struct Boarding {
	int32 car;               // handle + 1
	uint32 door, doorUntil;
	uint32 since, seen;      // next to it since, last asked
	float nearest;           // gets no closer since
	uint32 nearestAt;
} boarding[CREW_SIZE];

static bool
SeatFree(CVehicle *heli, uint32 door, bool driver)
{
	uint8 flag = door == CAR_DOOR_LF ? CAR_DOOR_FLAG_LF : door == CAR_DOOR_RF ? CAR_DOOR_FLAG_RF : door == CAR_DOOR_LR ? CAR_DOOR_FLAG_LR : CAR_DOOR_FLAG_RR;
	if (heli->m_nGettingInFlags & flag)
		return false;
	if (driver)
		return door == CAR_DOOR_LF || (door == CAR_DOOR_RF && !heli->pPassengers[0]);
	if (door == CAR_DOOR_LF)
		return false;
	int seat = door == CAR_DOOR_RF ? 0 : door == CAR_DOOR_LR ? 1 : 2;
	return !heli->pPassengers[seat] && (seat == 0 || heli->GetModelInfo()->m_numDoors == 4);
}

static bool
SitInHeli(CPed *ped, CVehicle *heli, bool driver)
{
	if (driver ? heli->pDriver != nil : heli->m_nNumPassengers + heli->m_nNumGettingIn >= heli->m_nNumMaxPassengers)
		return false;
	uint8 status = heli->GetStatus();
	ped->bIsDucking = false;
	ped->SetIdle();
	Order(ped, driver ? OBJECTIVE_ENTER_CAR_AS_DRIVER : OBJECTIVE_ENTER_CAR_AS_PASSENGER, heli);
	ped->WarpPedIntoCar(heli);
	if (!driver) {
		heli->m_nNumPassengers++; // the function above does not count him
		heli->SetStatus(status);
	}
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
	KeepOrder(ped, 1500);
	return true;
}

int
HeliDoor(CPed *ped, CVehicle *heli, CVector &dest)
{
	static const uint32 doors[4] = { CAR_DOOR_LF, CAR_DOOR_RF, CAR_DOOR_LR, CAR_DOOR_RR };
	if (!Enabled || !Crew || !CrewPilots || !IsHeli(heli) || heli->GetUp().z < 0.7f)
		return 0;
	int me = -1;
	for (int i = 0; i < CREW_SIZE; i++)
		if (crew[i] != -1 && CrewPed(i) == ped)
			me = i;
	if (me == -1 || (ped->m_objective != OBJECTIVE_ENTER_CAR_AS_DRIVER && ped->m_objective != OBJECTIVE_ENTER_CAR_AS_PASSENGER))
		return 0;
	bool driver = ped->m_objective == OBJECTIVE_ENTER_CAR_AS_DRIVER;
	if (driver && heli->pDriver)
		return 0; // the game sorts that out
	uint32 now = CTimer::GetTimeInMilliseconds();
	Boarding &b = boarding[me];
	int32 handle = CPools::GetVehiclePool()->GetIndex(heli) + 1;
	if (b.car != handle || now - b.seen > 1500) {
		memset(&b, 0, sizeof(b));
		b.car = handle;
		b.since = now;
		b.nearest = 1000.0f;
	}

	CVector pos = ped->GetPosition();
	int best = -1;
	float bestCost = 0.0f;
	if (now < b.doorUntil && SeatFree(heli, doors[b.door], driver))
		best = b.door;
	else {
		CVector off = pos - heli->GetPosition();
		float side = DotProduct(off, heli->GetRight()), ahead = DotProduct(off, heli->GetForward());
		CBox &size = heli->GetColModel()->boundingBox;
		for (int d = 0; d < 4; d++) {
			if (!SeatFree(heli, doors[d], driver))
				continue;
			float cost = (CPed::GetPositionToOpenCarDoor(heli, doors[d]) - pos).Magnitude2D();
			bool right = doors[d] == CAR_DOOR_RF || doors[d] == CAR_DOOR_RR;
			if (right != (side > 0.0f) && Abs(side) > 0.3f && ahead > size.min.y && ahead < size.max.y)
				cost += 5.0f; // all the way round it
			if (!heli->IsRoomForPedToLeaveCar(doors[d], nil))
				cost += 40.0f;
			for (int j = 0; j < CREW_SIZE; j++)
				if (j != me && boarding[j].car == handle && now - boarding[j].seen < 500 && now < boarding[j].doorUntil && (int)boarding[j].door == d)
					cost += 12.0f;
			if (best == -1 || cost < bestCost) {
				best = d;
				bestCost = cost;
			}
		}
		b.door = best == -1 ? 0 : best;
		b.doorUntil = best == -1 ? 0 : now + 4000;
	}
	CBox &size = heli->GetColModel()->boundingBox;
	CVector off = pos - heli->GetPosition();
	bool close = Abs(DotProduct(off, heli->GetRight())) < size.max.x + 3.5f && DotProduct(off, heli->GetForward()) < size.max.y + 3.0f
		&& DotProduct(off, heli->GetForward()) > size.min.y - 2.0f && Abs(off.z) < 3.0f && heli->GetMoveSpeed().Magnitude() < 0.05f;
	if (off.Magnitude2D() < b.nearest - 1.0f || best == -1) {
		b.nearest = off.Magnitude2D();
		b.nearestAt = now;
	} else if (now - b.nearestAt > 3500 && off.Magnitude2D() < 30.0f && heli->GetMoveSpeed().Magnitude() < 0.05f)
		close = true; // caught behind something
	if (!close || best == -1)
		b.since = b.seen ? b.since + (now - b.seen) : now; // the clock stands
	b.seen = now;
	if (best == -1) {
		ped->SetMoveState(PEDMOVE_STILL); // somebody gets in there right now
		return 2;
	}
	ped->m_vehDoor = doors[best];
	dest = CPed::GetPositionToOpenCarDoor(heli, doors[best]);
	ped->m_distanceToCountSeekDone = now - b.since > 1500 ? 0.9f : 0.5f; // somebody may stand right there
	if (now - b.since > BOARD_SEAT && SitInHeli(ped, heli, driver)) {
		CrewNote(me, "did not find the door, sits in it now", heli);
		b.car = 0;
		return 2;
	}
	if (now - b.since > BOARD_HELP && (pos - dest).Magnitude2D() > 0.9f && heli->IsRoomForPedToLeaveCar(doors[best], nil)) {
		CrewNote(me, "helped to the door", heli);
		ped->Teleport(CVector(dest.x, dest.y, heli->GetPosition().z - HeliBase(heli) + 1.04f));
	}
	return 1;
}

// free air under the skids
static float
AirUnder(CVehicle *heli)
{
	CVector pos = heli->GetPosition();
	float low = pos.z - 60.0f, level;
	CColPoint point;
	CEntity *ent;
	if (CWorld::ProcessVerticalLine(pos, low, point, ent, true, false, false, true, false, false, nil))
		low = point.point.z;
	if (CWaterLevel::GetWaterLevelNoWaves(pos.x, pos.y, 0.0f, &level))
		low = Max(low, level);
	return pos.z - HeliBase(heli) - low;
}

static bool
IsAirborne(CVehicle *heli)
{
	return AirUnder(heli) > 1.2f;
}

// the highest thing at this spot
static float
RoofAt(float x, float y, CColPoint *top = nil)
{
	CColPoint point;
	CEntity *ent;
	float level = 0.0f;
	if (!CWaterLevel::GetWaterLevelNoWaves(x, y, 0.0f, &level))
		level = 0.0f;
	if (!CWorld::ProcessVerticalLine(CVector(x, y, 400.0f), -20.0f, point, ent, true, false, false, false, false, false, nil))
		return level;
	if (top)
		*top = point;
	return Max(point.point.z, level);
}

// Looks along a line. How high it gets there, and how far it is to the first thing he would fly into.
static void
LookAhead(const CVector &pos, CVector2D dir, float reach, float &highest, float &room)
{
	dir.Normalise();
	for (float d = 0.0f; d <= reach; d += 9.0f)
		for (int k = -1; k <= 1; k++) {
			float roof = RoofAt(pos.x + dir.x * d + dir.y * k * 9.0f, pos.y + dir.y * d - dir.x * k * 9.0f);
			highest = Max(highest, roof);
			if (roof > pos.z - 5.0f)
				room = Min(room, Max(d - 9.0f, 0.0f));
		}
}

// The game's own autopilot does the flying. It flies through houses, so the height has to be right before he gets there.
static void
FlyTo(CVehicle *heli, const CVector &goal, float height, float speed)
{
	CVector pos = heli->GetPosition();
	CVector2D way(goal.x - pos.x, goal.y - pos.y), move = heli->GetMoveSpeed();
	float dist = way.Magnitude(), now = move.Magnitude();
	// he gets rid of 0.002 a step, and moves twice in each step: once by the autopilot, once by the physics
	float brake = sq(now) / 0.002f + 25.0f;
	float highest = -100.0f, room = 1000.0f;
	if (dist > 1.0f)
		LookAhead(pos, way, Min(Max(brake, 40.0f), dist + 10.0f), highest, room);
	if (now > 0.08f)
		LookAhead(pos, move, Min(brake, 160.0f), highest, room);
	// and what is right beside him, the blades are wide
	float z = height;
	if (now > 0.12f)
		for (int i = 0; i < 8; i++) {
			float angle = i * TWOPI / 8, roof = RoofAt(pos.x + Cos(angle) * 9.0f, pos.y + Sin(angle) * 9.0f);
			if (roof > pos.z - 5.0f)
				z = Max(z, pos.z + 8.0f);
		}
	z = Max(z, highest + FLY_OVER);
	// The autopilot wants a hundredth of the way up or down in every step, but gets rid of only 0.001 up and 0.0015 down.
	// Left alone it shoots past, from above right into the ground.
	float up = z - pos.z;
	z = pos.z + (up > 0.0f ? Min(up, 80.0f * Sqrt(0.002f * up)) : Max(up, -70.0f * Sqrt(0.003f * -up)));
	if (room < 1000.0f)
		speed = Min(speed, Sqrt(0.002f * Max(room - 10.0f, 0.0f))); // wait until he is above it
	// the autopilot slows down by itself close to the goal
	float share = dist > 100.0f ? 1.0f : dist > 75.0f ? 0.7f : dist > 10.0f ? 0.4f : 0.2f;
	((CAutomobile*)heli)->TellHeliToGoToCoors(goal.x, goal.y, z, Clamp(speed * 100.0f / share, 0.0f, 250.0f));
	heli->AutoPilot.m_nTempAction = TEMPACT_NONE;
	heli->AutoPilot.m_nDrivingStyle = DRIVINGSTYLE_AVOID_CARS;
	heli->bEngineOn = true;
}

// flat, dry, nothing on it and nothing above it
static bool
IsPad(CVehicle *heli, const CVector &at, float &z, float room, bool peds)
{
	CColPoint top;
	top.surfaceB = SURFACE_WATER;
	z = RoofAt(at.x, at.y, &top);
	if (top.surfaceB == SURFACE_WATER || top.normal.z < 0.95f)
		return false;
	float level;
	if (CWaterLevel::GetWaterLevelNoWaves(at.x, at.y, 0.0f, &level) && level > z - 0.4f)
		return false;
	for (int i = 0; i < 12; i++) {
		float angle = i * TWOPI / (i < 4 ? 4 : 8), r = i < 4 ? 2.0f : room;
		float edge = RoofAt(at.x + Cos(angle) * r, at.y + Sin(angle) * r);
		if (edge > z + 0.6f || edge < z - (i < 4 ? 0.4f : 1.5f))
			return false;
	}
	CVector middle(at.x, at.y, z);
	float body = Min(3.0f, room * 0.6f);
	return !CWorld::TestSphereAgainstWorld(middle + CVector(0.0f, 0.0f, body + 0.2f), body, heli, false, true, peds, true, false, false)
		&& !CWorld::TestSphereAgainstWorld(middle + CVector(0.0f, 0.0f, room + 0.6f), room, heli, true, true, false, true, false, false);
}

// A few spots a tick, from close by outwards. He is not choosy for long: with every round
// he needs less room, and in the end a street below your roof will do as well.
static bool
LookForPad(CVehicle *heli, Flight &f, const CVector &me)
{
	for (int n = 0; n < 6; n++) {
		int round = f.look / 84, look = f.look++ % 84;
		float room = round < 2 ? PAD_ROOM : round == 2 ? 5.0f : 3.8f;
		float r = 12.0f + look / 12 * (round < 3 ? 5.0f : 7.5f), angle = (look % 12) * TWOPI / 12.0f + look / 12 * 0.3f, z;
		CVector at = me + CVector(Cos(angle) * r, Sin(angle) * r, 0.0f);
		if (IsPad(heli, at, z, room, true) && (Abs(z + 1.0f - me.z) < (round < 2 ? 6.0f : 10.0f) || (round >= 5 && z < me.z))) {
			// rather not at the foot of a tower, the first time round
			bool other = false;
			for (int k = 0; k < 6 && f.look < 84; k++)
				if (RoofAt(at.x + Cos(k * TWOPI / 6) * 16.0f, at.y + Sin(k * TWOPI / 6) * 16.0f) > z + 45.0f)
					other = true;
			for (int j = 0; j < CREW_SIZE; j++)
				if (&flights[j] != &f && flights[j].car && flights[j].stage == FL_LAND && (flights[j].pad - at).Magnitude2D() < 16.0f)
					other = true;
			if (other)
				continue;
			f.pad = CVector(at.x, at.y, z);
			f.room = room;
			f.blockedSince = 0;
			f.low = 1000.0f;
			return true;
		}
	}
	return false;
}

// Out of what he sits in, into the water beside it. The game's own way needs ground under the door.
static void
JumpOut(int i, CPed *ped, CVehicle *car)
{
	CrewNote(i, "jumps into the water", car);
	bool driver = car->pDriver == ped, back = car->pPassengers[1] == ped || car->pPassengers[2] == ped;
	float side = driver || car->pPassengers[1] == ped ? -1.0f : 1.0f, level;
	CVector pos = car->GetPosition() + car->GetForward() * (back ? -1.2f : 0.8f);
	for (int k = 0; k < 2; k++, side = -side) {
		CVector at = pos + car->GetRight() * side * (car->GetColModel()->boundingBox.max.x + 1.0f);
		if (k == 1 || CWorld::GetIsLineOfSightClear(pos, at, true, false, false, true, false, false)) {
			pos = at;
			break;
		}
	}
	if (CWaterLevel::GetWaterLevelNoWaves(pos.x, pos.y, 0.0f, &level))
		pos.z = Max(pos.z, level + 0.5f); // it may be down there already
	CVector speed = car->GetMoveSpeed() * 0.5f + car->GetRight() * side * 0.03f;
	if (driver) {
		car->RemoveDriver();
		car->bEngineOn = false;
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
	} else
		car->RemovePassenger(ped);
	ped->RemoveInCarAnims();
	ped->bInVehicle = false;
	ped->m_pMyVehicle = nil;
	ped->SetPedState(PED_IDLE);
	ped->m_nLastPedState = PED_NONE;
	ped->bUsesCollision = true;
	ped->ReplaceWeaponWhenExitingVehicle();
	if (ped->m_pVehicleAnim)
		ped->m_pVehicleAnim->blendDelta = -1000.0f;
	ped->m_pVehicleAnim = nil;
	ped->RestartNonPartialAnims();
	ped->SetMoveState(PEDMOVE_NONE);
	CAnimManager::BlendAnimation(ped->GetClump(), ped->m_animGroup, ANIM_STD_IDLE, 1000.0f);
	ped->Teleport(pos);
	ped->SetMoveSpeed(speed.x, speed.y, 0.0f);
	ped->SetObjectiveTimer(0);
	ped->m_objective = ped->m_prevObjective = OBJECTIVE_NONE;
}

// It goes down with him in it.
static bool
Sinks(CVehicle *car)
{
	float level;
	return !car->IsBoat() && car->bIsInWater && IsDeep(car->GetPosition(), SWIM_DEPTH, level, car->GetPosition().z);
}

// Where to come down on the water: near "goal", a boat for them or you, with a free way to swim there.
static bool
FindDitch(CVehicle *heli, Flight &f, const CVector &goal)
{
	CVector pos = heli->GetPosition();
	float best = 1000.0f;
	for (int look = 0; look < 48; look++) {
		float r = 11.0f + look / 12 * 7.0f, angle = (look % 12) * TWOPI / 12 + look / 12 * 0.26f, level;
		CVector at = goal + CVector(Cos(angle) * r, Sin(angle) * r, 0.0f);
		float cost = r + 0.25f * (at - pos).Magnitude2D();
		if (cost >= best || (at - FindPlayerCoors()).Magnitude2D() < 11.0f || !IsDeep(at, SAIL_DEPTH, level, 300.0f))
			continue;
		bool free = true;
		for (int k = 0; k < 8 && free; k++) {
			float l;
			free = IsDeep(CVector2D(at.x + Cos(k * TWOPI / 8) * 5.0f, at.y + Sin(k * TWOPI / 8) * 5.0f), SWIM_DEPTH, l, 300.0f);
		}
		at.z = level;
		if (!free || CWorld::TestSphereAgainstWorld(at + CVector(0.0f, 0.0f, 1.0f), 7.0f, heli, false, true, true, false, false, false))
			continue;
		if (!OpenWater(at, goal, 0.5f, SWIM_DEPTH))
			cost += 60.0f;
		for (int j = 0; j < CREW_SIZE; j++)
			if (&flights[j] != &f && flights[j].car && flights[j].stage == FL_LAND && (flights[j].pad - at).Magnitude2D() < 16.0f)
				cost += 200.0f;
		if (cost < best) {
			best = cost;
			f.pad = at;
		}
	}
	return best < 200.0f;
}

static void
TouchDown(CVehicle *heli, Flight &f, uint32 now)
{
	CVector pos = heli->GetPosition();
	// the skids may reach further down than the wheels it doesn't show, then it only drops the last bit
	if (f.ghost || pos.z - HeliBase(heli) - f.pad.z < 0.35f)
		heli->SetPosition(pos.x, pos.y, f.pad.z + HeliBase(heli));
	heli->bUsesCollision = true;
	f.ghost = false;
	heli->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	heli->SetTurnSpeed(0.0f, 0.0f, 0.0f);
	heli->AutoPilot.m_nCarMission = MISSION_NONE;
	heli->AutoPilot.m_nCruiseSpeed = 0;
	heli->SetStatus(STATUS_ABANDONED); // the blades run down, and it stands on the ground again
	f.stage = FL_GROUND;
	f.since = now;
}

// the pilot is gone, nobody flies through anything any more
static void
TidyFlights(void)
{
	for (int i = 0; i < CREW_SIZE; i++) {
		if (!flights[i].ghost)
			continue;
		CVehicle *heli = CPools::GetVehiclePool()->GetAt(flights[i].car - 1);
		if (heli && heli->pDriver && heli->pDriver == CrewPed(i) && flights[i].stage != FL_GROUND)
			continue;
		if (heli)
			heli->bUsesCollision = true;
		flights[i].ghost = false;
	}
}

// one of the crew has it in the air or on the way up or down
static bool
StillFlown(CVehicle *heli)
{
	int32 handle = CPools::GetVehiclePool()->GetIndex(heli) + 1;
	for (int i = 0; i < CREW_SIZE; i++)
		if (flights[i].car == handle && flights[i].stage != FL_GROUND && CrewPed(i) && heli->pDriver == CrewPed(i))
			return true;
	return false;
}

// He is far behind: a tower in the way, or you are too fast. On from somewhere behind you, when you see neither place.
static bool
CatchUpInAir(CVehicle *heli, float height)
{
	if (heli->GetIsOnScreen())
		return false;
	CVector me = FindPlayerCoors(), dir = FindPlayerSpeed();
	dir.z = 0.0f;
	if (dir.Magnitude2D() < 0.05f)
		dir = me - heli->GetPosition();
	float heading = CVector(dir.x, dir.y, 0.0f).Heading();
	for (int k = 0; k < 5; k++) {
		float angle = heading + PI + ((k + 1) / 2) * (k & 1 ? 1 : -1) * DEGTORAD(35.0f);
		CVector at = me + CVector(-Sin(angle) * 130.0f, Cos(angle) * 130.0f, 0.0f);
		float roof = RoofAt(at.x, at.y);
		for (int n = 0; n < 8; n++)
			roof = Max(roof, RoofAt(at.x + Cos(n * TWOPI / 8) * 14.0f, at.y + Sin(n * TWOPI / 8) * 14.0f));
		at.z = Max(height, roof + FLY_OVER);
		if (at.z > me.z + 90.0f || TheCamera.IsSphereVisible(at, 9.0f))
			continue;
		heli->SetPosition(at);
		heli->SetMoveSpeed(FindPlayerSpeed().x, FindPlayerSpeed().y, 0.0f);
		return true;
	}
	return false;
}

// Wedged against a house he would hang there for good: the physics put him back every step.
static void
FlyFree(int i, CAutomobile *heli, Flight &f, const CVector &goal, float height, float speed, uint32 now)
{
	CVector pos = heli->GetPosition();
	bool wants = (goal - pos).Magnitude2D() > (f.stage == FL_LAND ? 4.0f : 12.0f) || Abs(height - pos.z) > 10.0f;
	if (!wants || heli->m_aWheelSpeed[1] < 0.15f || (pos - f.wasAt).MagnitudeSqr() > sq(1.5f)) {
		f.wasAt = pos;
		f.wasAtSince = now;
	}
	if (f.ghost) {
		if (now - f.wasAtSince < 2000 && !CWorld::TestSphereAgainstWorld(pos + CVector(0.0f, 0.0f, 1.0f), 5.0f, heli, true, true, false, true, false, false)) {
			f.ghost = false;
			heli->bUsesCollision = true;
		}
	} else if (now - f.wasAtSince > 2500) {
		CrewNote(i, "wedged, goes through it", heli);
		f.ghost = true;
		heli->bUsesCollision = false;
		f.wasAtSince = now;
	}
	FlyTo(heli, goal, height, speed);
}

static void
CrewFly(int i, CPed *ped, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	CAutomobile *heli = (CAutomobile*)ped->m_pMyVehicle;
	Flight &f = flights[i];
	int32 handle = CPools::GetVehiclePool()->GetIndex(heli) + 1;
	if (f.car != handle) {
		memset(&f, 0, sizeof(f));
		f.car = handle;
		f.stage = IsAirborne(heli) ? FL_FLY : FL_GROUND;
		f.since = now;
	}
	KeepOrder(ped, 1500);
	heli->bExtendedRange = true;
	CVector me = FindPlayerCoors(), pos = heli->GetPosition();
	CVehicle *yours = FindPlayerVehicle();
	float dist = (me - pos).Magnitude2D();
	bool onFoot = !yours && !player->bIsSwimming && !player->EnteringCar();
	// on the water: they give the helicopter up like you did, and look for a boat
	CVehicle *boat = PlayerBoat();
	if (CrewSwim && !crewHolding && (player->bIsSwimming || boat || (IsHeli(yours) && yours->bIsInWater))) {
		onFoot = false;
		if (!f.wetSince)
			f.wetSince = now;
	} else
		f.wetSince = 0;
	bool ditch = f.wetSince && now - f.wetSince > (boat ? 1000 : 2000);
	// you set yours down: they come down as well, and are on the ground when you get out
	float level;
	if (IsHeli(yours) && !f.wetSince && !IsDeep(yours->GetPosition(), 1.0f, level, yours->GetPosition().z) && yours->GetMoveSpeed().Magnitude() < 0.05f && !IsAirborne(yours)) {
		if (!f.youDownSince)
			f.youDownSince = now;
	} else
		f.youDownSince = 0;
	bool youDown = f.youDownSince && now - f.youDownSince > 700, land = onFoot || youDown;

	if (heli->bHeliDestroyed || heli->m_fHealth < 250.0f || heli->GetUp().z < 0.3f) {
		heli->AutoPilot.m_nCarMission = MISSION_NONE; // it falls
		if (!IsAirborne(heli) && ped->m_objective != OBJECTIVE_LEAVE_CAR)
			Order(ped, OBJECTIVE_LEAVE_CAR, heli);
		return;
	}

	if (f.stage == FL_GROUND) {
		if (ped->m_objective == OBJECTIVE_LEAVE_CAR)
			return;
		if ((onFoot || ditch) && !crewHolding && dist < 110.0f) {
			CrewNote(i, "has landed", heli);
			if (now - f.since > 700)
				Order(ped, OBJECTIVE_LEAVE_CAR, heli); // the others follow when there is no pilot
			return;
		}
		if (crewHolding || WaitForMate(heli, now) || HelisGrounded()) {
			CrewNote(i, "waits in the helicopter", heli);
			heli->AutoPilot.m_nCarMission = MISSION_NONE;
			heli->SetStatus(STATUS_ABANDONED);
			return;
		}
		if (youDown && dist < 110.0f) {
			CrewNote(i, "waits until you take off", heli);
			heli->AutoPilot.m_nCarMission = MISSION_NONE;
			heli->SetStatus(STATUS_ABANDONED);
			heli->bEngineOn = true;
			heli->m_aWheelSpeed[1] = Max(heli->m_aWheelSpeed[1], Min(heli->m_aWheelSpeed[1] + 0.03f, 0.2f)); // the blades keep turning
			return;
		}
		heli->m_fOrientation = 0.0f; // the autopilot starts from how it stands
		f.stage = FL_FLY;
		f.since = now;
	}

	if (crewHolding && !f.holds) {
		f.hold = pos;
		if (f.stage == FL_LAND)
			f.stage = FL_FLY;
	}
	f.holds = crewHolding;

	if (f.stage == FL_LAND) {
		CrewNote(i, "lands", heli);
		float off = (f.pad - pos).Magnitude2D(), high = pos.z - HeliBase(heli) - f.pad.z, z;
		// people run away and cars drive on, so not at once
		if (high < 5.0f || (f.sea ? IsDeep(f.pad, SWIM_DEPTH, level) : IsPad(heli, f.pad, z, f.room, false)))
			f.blockedSince = 0;
		else if (!f.blockedSince)
			f.blockedSince = now;
		bool over = off < (high > 6.0f ? 3.0f : 5.0f);
		if (!over || high < f.low - 0.15f) {
			f.low = over ? high : 1000.0f;
			f.lowAt = now;
		}
		uint32 caught = now - f.lowAt; // sinks no further
		if (!(f.sea ? ditch : land) || (dist > 130.0f && !f.sea) || now - f.since > 40000 || caught > 6000 || (f.blockedSince && now - f.blockedSince > 2000)) {
			f.stage = FL_FLY;
			f.nextLook = now + (land ? 300 : 1500);
		} else if (!over || (high > 8.0f && heli->GetMoveSpeed().Magnitude2D() > 0.08f)) {
			// over it first
			float speed = off < 5.0f ? Sqrt(0.0003f * off) + 0.01f : 0.05f + Sqrt(0.0016f * (off - 5.0f));
			FlyFree(i, heli, f, f.pad, off < 12.0f ? Max(f.pad.z + 12.0f, pos.z - 6.0f) : Max(f.pad.z + 16.0f, Min(pos.z, me.z + 45.0f)), Min(speed, 0.5f), now);
			return;
		} else if (f.sea && (high < 1.5f || (high < 3.0f && caught > 900))) {
			heli->bUsesCollision = true;
			f.ghost = false;
			heli->m_aWheelSpeed[1] = Min(heli->m_aWheelSpeed[1], 0.14f);
			for (int j = 0; j < CREW_SIZE; j++) {
				CPed *mate = CrewPed(j);
				if (mate && mate != ped && !mate->DyingOrDead() && mate->InVehicle() && mate->m_pMyVehicle == heli && mate->m_nPedState == PED_DRIVING)
					JumpOut(j, mate, heli);
			}
			JumpOut(i, ped, heli); // the pilot last
			f.car = 0;
			return;
		} else if (high < 0.35f || (high < 1.7f && caught > 900)) {
			TouchDown(heli, f, now);
			return;
		} else {
			if (caught > 1500 && !f.ghost) {
				CrewNote(i, "caught on something, goes through it", heli);
				f.ghost = true;
				heli->bUsesCollision = false;
			}
			// the autopilot bobs up and down by 2 m
			float to = f.pad.z + HeliBase(heli) - 0.8f, bob = now & 0x800 ? 2.0f : 0.0f;
			// it wants to do a hundredth of the way in each step, from high up that is a dive into the ground
			heli->TellHeliToGoToCoors(f.pad.x, f.pad.y, Max(to, pos.z - Clamp(high * 0.8f, 3.0f, 18.0f)) - bob, 20);
			return;
		}
	}

	if (crewHolding) {
		CrewNote(i, "hovers, you told him to stay", heli);
		FlyFree(i, heli, f, f.hold, f.hold.z, 0.1f, now);
		return;
	}
	if (ditch && now >= f.nextLook && heli->m_aWheelSpeed[1] > 0.15f) {
		bool asDriver;
		CVehicle *free = FindBoat(i, ped, now, asDriver);
		CVector target = free ? free->GetPosition() : me;
		f.nextLook = now + 1000;
		if (FindDitch(heli, f, target) || (free && FindDitch(heli, f, me))) {
			f.stage = FL_LAND;
			f.sea = true;
			f.since = now;
			f.blockedSince = 0;
			f.low = 1000.0f;
			f.lowAt = now;
		}
	}
	if (!land)
		f.look = 0;
	if (land && dist < 130.0f && now >= f.nextLook && heli->m_aWheelSpeed[1] > 0.15f) {
		if (LookForPad(heli, f, me)) {
			f.stage = FL_LAND;
			f.sea = false;
			f.since = now;
		}
	}

	if (dist < 220.0f || f.stage != FL_FLY || !IsAirborne(heli))
		f.behindSince = now;
	else if (now - f.behindSince > 6000)
		f.behindSince = CatchUpInAir(heli, me.z + FLY_ABOVE_YOU + 20.0f) ? now : now - 5000;

	CrewNote(i, "flies", heli);
	// near you, but not in your way and not in each other's
	float r = IsHeli(yours) ? 30.0f : 15.0f, angle = i * TWOPI / CREW_SIZE;
	CVector goal = me + FindPlayerSpeed() * 40.0f + CVector(Cos(angle) * r, Sin(angle) * r, 0.0f);
	float height = me.z + (IsHeli(yours) ? 4.0f : FLY_ABOVE_YOU) + 5.0f * (i % 3);
	height += Clamp((dist - 60.0f) * 0.4f, 0.0f, 30.0f); // fewer roofs in the way up there, he catches up
	float away = (goal - pos).Magnitude2D(), speed = FindPlayerSpeed().Magnitude2D() + (away - 5.0f) * 0.009f;
	FlyFree(i, heli, f, goal, height, Clamp(speed, 0.0f, 0.95f), now);
}

// ------------------------------------------------------------- who does what

// a boat you are in or stand on
static CVehicle*
PlayerBoat(void)
{
	CPlayerPed *player = FindPlayerPed();
	CVehicle *car = FindPlayerVehicle();
	float level;
	if (car) // a seaplane in the air is not one
		return car->IsBoat() && !(car->GetModelIndex() == MI_SKIMMER && (!CWaterLevel::GetWaterLevelNoWaves(car->GetPosition().x, car->GetPosition().y, 0.0f, &level)
			|| car->GetPosition().z > level + 6.0f)) ? car : nil;
	CEntity *on = player->bIsStanding ? player->m_pCurrentPhysSurface : nil;
	return on && on->IsVehicle() && ((CVehicle*)on)->IsBoat() ? (CVehicle*)on : nil;
}

static void
SwimDuty(int i, CPed *ped, float dist, uint32 now)
{
	Swimmer &s = *SwimmerOf(ped, true);
	CPed *enemy = CrewEnemy(ped, now, SWIM_SHOOT_RANGE);
	// he cannot swim and shoot
	bool shoots = enemy && !s.blocked && (crewHolding || dist < 30.0f)
		&& CWorld::GetIsLineOfSightClear(ped->GetPosition() + CVector(0.0f, 0.0f, 0.7f), enemy->GetPosition() + CVector(0.0f, 0.0f, 0.4f), true, false, false, false, false, false);
	if (s.blocked && now > s.nextShot + 2000)
		s.blocked = false;
	if (shoots) {
		CrewNote(i, "shoots from the water");
		s.foe = CPools::GetPedPool()->GetIndex(enemy) + 1;
		s.moving = false;
		return;
	}
	s.foe = 0;
	if (crewHolding) {
		CrewNote(i, "treads water, you told him to stay");
		s.moving = false;
		return;
	}
	CrewNote(i, "swims after you");
	SwimTo(ped, FindPlayerCoors(), FindPlayerPed()->bIsSwimming ? 3.0f + 1.2f * (i & 3) : 0.0f, now);
}

static uint32 swamAt[CREW_SIZE];       // the last time he was in the water

static bool
CameOutOfWater(int i, uint32 now)
{
	return swamAt[i] && now - swamAt[i] < 120000;
}

static uint32 cutOffSince[CREW_SIZE];  // you are ashore and he is not there yet

// You are on a high bridge, or the only way is round half the island. He turns up where you do not look,
// and only when you do not see him go.
static bool
CatchUp(CPed *ped)
{
	CVector pos = ped->GetPosition(), me = FindPlayerCoors();
	if (ped->GetIsOnScreen() && CWorld::GetIsLineOfSightClear(TheCamera.GetPosition(), pos + CVector(0.0f, 0.0f, 0.6f), true, false, false, false, false, false))
		return false;
	for (int i = ThePaths.m_numCarPathNodes; i < ThePaths.m_numPathNodes; i++) {
		if (ThePaths.m_pathNodes[i].bDisabled)
			continue;
		CVector at = ThePaths.m_pathNodes[i].GetPosition();
		float dist = (at - me).Magnitude();
		if (dist < 10.0f || dist > 60.0f || Abs(at.z - me.z) > 6.0f)
			continue;
		CColPoint point;
		CEntity *ent;
		if (!CWorld::ProcessVerticalLine(at + CVector(0.0f, 0.0f, 1.5f), at.z - 2.0f, point, ent, true, false, false, false, false, false, nil))
			continue;
		at.z = point.point.z + FEET_OFFSET;
		if (!CWorld::GetIsLineOfSightClear(at, me, true, false, false, false, false, false))
			continue; // there may be a fence between the lanes
		if (TheCamera.IsSphereVisible(at, 1.0f) || CWorld::TestSphereAgainstWorld(at, 0.4f, ped, true, true, true, true, false, false))
			continue;
		if (ped->bIsSwimming)
			LeaveWater(ped);
		DropOrder(ped);
		ped->SetMoveSpeed(0.0f, 0.0f, 0.0f);
		ped->SetPosition(at);
		return true;
	}
	return false;
}

// He drives behind you on land and you are in a boat or in the air: out, if there is something better for him.
static bool
ChangesRide(int i, CPed *ped, float dist, uint32 now)
{
	static struct { uint32 next, since; bool leaves; } change[CREW_SIZE];
	CVehicle *car = ped->m_pMyVehicle;
	bool fly = CrewPilots && YouFly(), sail = CrewSwim && !fly && FindPlayerVehicle() && PlayerBoat();
	if ((!fly && !sail) || crewHolding || car == FindPlayerVehicle() || car->IsBoat() || IsHeli(car) || !IsCrewCar(car)) {
		change[i].since = 0;
		change[i].leaves = false;
		return false;
	}
	if (!change[i].since)
		change[i].since = now;
	if (now >= change[i].next || change[i].next - now > 1000) {
		change[i].next = now + 700;
		bool asDriver;
		change[i].leaves = fly ? FindAircraft(i, ped, now, asDriver) != nil
			// no boat: one like yours turns up for him, but not while he sits in there
			: FindBoat(i, ped, now, asDriver) != nil || (dist > 50.0f && now - change[i].since > 5000);
	}
	if (!change[i].leaves)
		return false;
	CrewNote(i, fly ? "gets out, there is a helicopter" : "gets out, he needs a boat", car);
	if (car->pDriver == ped) {
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
	}
	if (car->GetMoveSpeed().Magnitude() < 0.05f && ped->m_objective != OBJECTIVE_LEAVE_CAR && ped->m_nPedState == PED_DRIVING)
		Order(ped, OBJECTIVE_LEAVE_CAR, car);
	KeepOrder(ped, 1500);
	return true;
}

// true: nothing else to do for him this time
static bool
CrewAtSea(int i, CPed *ped, float dist, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	if (ped->InVehicle()) {
		CVehicle *car = ped->m_pMyVehicle;
		if (car && CrewSwim && ped->m_nPedState == PED_DRIVING && Sinks(car)) {
			JumpOut(i, ped, car); // yours too, or he drowns in there
			return true;
		}
		if (!car || car == FindPlayerVehicle())
			return false;
		if (car->pDriver != ped) {
			// nobody jumps out up there, and not just before it stands either: that stops the autopilot
			if (IsHeli(car) && (IsAirborne(car) || StillFlown(car))) {
				if (ped->m_objective == OBJECTIVE_LEAVE_CAR && ped->m_nPedState == PED_DRIVING) {
					ped->SetObjectiveTimer(0);
					ped->ClearObjective();
				}
				CrewNote(i, "flies with a mate", car);
				KeepOrder(ped, 1500);
				return true;
			}
			return false;
		}
		if (car->IsBoat() && CrewSwim) {
			CrewSail(i, ped, now);
			return true;
		}
		if (IsHeli(car) && CrewPilots && ped->m_nPedState == PED_DRIVING) {
			CrewFly(i, ped, now);
			return true;
		}
		return false;
	}
	if (!CrewSwim)
		return false;
	CVehicle *boat = PlayerBoat();
	if (DeckOf(ped)) {
		DeckDuty(i, ped, boat, now);
		noBoatSince[i] = 0;
		return true;
	}
	if (!ped->IsPedInControl())
		return false;
	bool afloat = boat || player->bIsSwimming;
	if (!ped->bIsSwimming && !afloat && !crewHolding && dist > 5.0f && !CrewEnemy(ped, now, 40.0f)) {
		// off the boat he came in
		CEntity *on = ped->m_pCurrentPhysSurface;
		if (on && on->IsVehicle() && ((CVehicle*)on)->IsBoat()) {
			CrewNote(i, "leaves the boat");
			WalkIntoWater(i, ped, FindPlayerCoors(), now);
			return true;
		}
	}
	if (ped->bIsSwimming)
		swamAt[i] = now;
	if (afloat || crewHolding || player->InVehicle() || dist < 15.0f || !CameOutOfWater(i, now))
		cutOffSince[i] = 0;
	else if (!cutOffSince[i])
		cutOffSince[i] = now;
	else if (now - cutOffSince[i] > 20000) {
		if (CatchUp(ped))
			cutOffSince[i] = 0;
		else
			cutOffSince[i] = now - 18000;
	}
	else if (CameOutOfWater(i, now) && !afloat && !crewHolding && !player->InVehicle() && dist > 15.0f && !CrewEnemy(ped, now, 40.0f)) {
		// the game lets him stand there when you are more than 30 m away
		CrewNote(i, "came ashore, runs after you");
		RunAfter(ped, player);
		if (dist > 35.0f && ped->m_leader == player)
			ped->WarpPedToNearLeaderOffScreen();
		return true;
	}
	if (!ped->bIsSwimming && (!afloat || crewHolding || dist < (boat ? 0.0f : 15.0f)
		|| (CrewEnemy(ped, now, 40.0f) && dist < 40.0f && !(boat && (dist > 25.0f || boat->GetMoveSpeed().Magnitude() > 0.12f)))))
		return false;
	if (!ped->m_leader && !crewHolding)
		ped->SetLeader(player);

	if (boat && !crewHolding && !(ped->bIsSwimming && CrewEnemy(ped, now, SWIM_SHOOT_RANGE) && dist < 30.0f)) {
		// yours if it waits for him, or else one for himself
		CVector spot;
		bool asDriver = false;
		CVehicle *ride = nil;
		if (dist < 40.0f && boat->GetMoveSpeed().Magnitude() < 0.12f && boat->GetModelIndex() != MI_SKIMMER && !Avoids(i, boat, now) && FindDeckSpot(boat, ped, spot))
			ride = boat;
		else
			ride = FindBoat(i, ped, now, asDriver);
		if (ride && GoToBoat(i, ped, ride, asDriver, now)) {
			noBoatSince[i] = 0;
			return true;
		}
		boatGoal[i] = 0;
		if (!noBoatSince[i])
			noBoatSince[i] = now;
		else if (now - noBoatSince[i] > 4000 && dist > 45.0f) {
			GetHiddenBoat(now);
			if (ped->InVehicle() || ped->m_attachedTo)
				return true;
		}
	} else
		boatGoal[i] = 0;

	if (ped->bIsSwimming) {
		SwimDuty(i, ped, dist, now);
		return true;
	}
	CrewNote(i, "goes into the water after you");
	WalkIntoWater(i, ped, FindPlayerCoors(), now);
	return true;
}

// he is dismissed, wherever he is
static void
LeaveSea(CPed *ped)
{
	CVehicle *car = ped->InVehicle() ? ped->m_pMyVehicle : nil;
	if (ped->m_attachedTo)
		LeaveDeck(ped);
	if (!car || car->pDriver != ped)
		return;
	if (car->IsBoat()) {
		car->AutoPilot.m_nCarMission = MISSION_NONE;
		car->AutoPilot.m_nCruiseSpeed = 0;
	} else if (IsAirborne(car)) {
		// up and away
		CVector dir = car->GetPosition() - FindPlayerCoors();
		dir.z = 0.0f;
		dir.Normalise();
		CVector goal = car->GetPosition() + dir * 1500.0f;
		((CAutomobile*)car)->TellHeliToGoToCoors(goal.x, goal.y, 160.0f, 70);
	} else
		Order(ped, OBJECTIVE_LEAVE_CAR, car);
}

bool
KeepVehicle(CVehicle *car)
{
	if (CrewCount() == 0 || (!car->IsBoat() && !IsHeli(car)) || car->GetStatus() == STATUS_WRECKED)
		return false;
	return (IsCrewCar(car) || CrewDeckHand(car)) && (car->GetPosition() - FindPlayerCoors()).MagnitudeSqr2D() < sq(400.0f);
}

static void
ResetSea(void)
{
	memset(swimmers, 0, sizeof(swimmers));
	memset(boatGoal, 0, sizeof(boatGoal));
	memset(sailPlan, 0, sizeof(sailPlan));
	memset(noBoatSince, 0, sizeof(noBoatSince));
	memset(sailStopped, 0, sizeof(sailStopped));
	memset(wadeUntil, 0, sizeof(wadeUntil));
	memset(shores, 0, sizeof(shores));
	memset(swamAt, 0, sizeof(swamAt));
	memset(cutOffSince, 0, sizeof(cutOffSince));
	memset(boatWatch, 0, sizeof(boatWatch));
	memset(flights, 0, sizeof(flights));
	memset(boarding, 0, sizeof(boarding));
}
}
