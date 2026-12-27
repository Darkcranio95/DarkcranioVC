// Rooms that are not on the map: a flat is put together in code from a floor plan, with textures
// and pieces of furniture taken out of the game's own files while playing. It hangs high above
// its door, in an area of its own, so nothing of the city is seen or touched.
// Included after SmartNight.inl, inside namespace SmartAI.

#include "SmartBuild.inl"
#include "SmartHomes.inl"
#include "SmartPlans.inl"

#define ROOM_AREA 19          // the game's own go up to 18
#define ROOM_Z 600.0f         // above every roof and flight path
#define ROOM_MODEL "smartroom"
#define ROOM_FADE_MS 700
#define DOOR_SHOWS 60.0f      // m, the sign before a door
#define SIGN_FADES 10.0f      // m, it comes in slowly at the end of that
#define SIGN_TALL 0.8f        // a cone standing on its tip
#define SIGN_WIDE 0.26f       // its radius at the top
#define SIGN_LOW 1.2f         // the tip over the ground, halfway through a bounce
#define SIGN_BOUNCE 0.15f     // up and down from there
#define SIGN_BOUNCE_MS 1200
#define DOOR_REACH 0.8f
#define HEAD_ROOM 0.87f       // from the middle of you to the hair
#define ROOM_LIGHT 2          // the hotel's row in timecyc.dat

enum { ROOM_NONE, ROOM_GOING_IN, ROOM_INSIDE, ROOM_GOING_OUT };

static struct {
	int stage;
	uint32 at;
	const RoomPlan *plan;
	CVector door, origin;     // where you come out again, and where the plan's 0 0 0 is
	float heading;            // facing where you come out, the flat lies the other way
	bool views;               // made with windows to look out of
	float ground;             // height of the street at the door
	int number;               // of the door, from 1
	CVector good;             // where you last stood with room for your head
	int32 building;
	int model;
} inside = { ROOM_NONE, 0, nil, CVector(0.0f, 0.0f, 0.0f), CVector(0.0f, 0.0f, 0.0f), 0.0f, false, 0.0f, 0, CVector(0.0f, 0.0f, 0.0f), -1, -1 };

int viewPass = VIEW_NONE;
float cityBelow = 0.0f;

// from the floor plan to the world, the flat is turned like the house it is in
static CVector
FromPlan(float x, float y, float z)
{
	float c = Cos(inside.heading + PI), s = Sin(inside.heading + PI);
	return inside.origin + CVector(x * c - y * s, x * s + y * c, z);
}

static CVector
ToPlan(const CVector &pos)
{
	float c = Cos(inside.heading + PI), s = Sin(inside.heading + PI);
	CVector d = pos - inside.origin;
	return CVector(d.x * c + d.y * s, d.y * c - d.x * s, d.z);
}

static void
RoomHelp(const char *english)
{
	static wchar text[200];
	AsciiToUnicode(english, text);
	CHud::SetHelpMessage(text, true);
}

// the first atomic of a model that is in memory
static RpGeometry*
RoomGeometry(const char *name)
{
	int id;
	CBaseModelInfo *mi = CModelInfo::GetModelInfo(name, &id);
	if (!mi || mi->GetModelType() != MITYPE_SIMPLE && mi->GetModelType() != MITYPE_TIME || !mi->GetRwObject())
		return nil;
	return RpAtomicGetGeometry((RpAtomic*)mi->GetRwObject());
}

static bool
RoomSource(const char *name, SourceModel &model)
{
	static uint16 *tris;
	static int space;
	RpGeometry *geo = RoomGeometry(name);
	if (!geo || !RpGeometryGetTriangles(geo) || !RpGeometryGetPreLightColors(geo) || RpGeometryGetNumTexCoordSets(geo) < 1
		|| !RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geo, 0)))
		return false;
	model.numVerts = RpGeometryGetNumVertices(geo);
	model.numTris = RpGeometryGetNumTriangles(geo);
	model.verts = (const CVector*)RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geo, 0));
	model.uvs = (const float*)RpGeometryGetVertexTexCoords(geo, rwTEXTURECOORDINATEINDEX0);
	model.colours = (const uint8*)RpGeometryGetPreLightColors(geo);
	if (model.numVerts > 65535)
		return false;
	if (space < model.numTris) {
		delete[] tris;
		tris = new uint16[model.numTris * 4];
		space = model.numTris;
	}
	const RpTriangle *t = RpGeometryGetTriangles(geo);
	for (int i = 0; i < model.numTris; i++) {
		tris[i * 4] = t[i].v[0];
		tris[i * 4 + 1] = t[i].v[1];
		tris[i * 4 + 2] = t[i].v[2];
		tris[i * 4 + 3] = t[i].matId;
	}
	model.tris = tris;
	return true;
}

// Everything the plan needs, into memory or let go of again. What others hold on to stays theirs.
static void
RoomFiles(const RoomPlan &rooms, bool wanted)
{
	static bool ours[STREAM_OFFSET_COL];
	// only the textures this one is made of
	static bool used[256];
	memset(used, 0, sizeof(used));
	used[rooms.frame] = used[rooms.pane] = used[rooms.front] = used[rooms.outer] = true;
	for (int i = 0; i < rooms.numRooms; i++) {
		const RoomDef &room = rooms.rooms[i];
		used[room.wall] = used[room.floor] = used[room.ceiling] = true;
		if (room.skirt >= 0)
			used[room.skirt] = true;
	}
	for (int i = 0; i < rooms.numBlocks; i++)
		used[rooms.blocks[i].tex] = used[rooms.blocks[i].top] = true;
	for (int i = 0; i < rooms.numThings + rooms.numTex; i++) {
		int id = -1;
		if (i < rooms.numThings) {
			if (!CModelInfo::GetModelInfo(rooms.things[i].model, &id))
				continue;
		} else {
			if (!used[i - rooms.numThings])
				continue;
			id = CTxdStore::FindTxdSlot(rooms.tex[i - rooms.numThings].txd);
			if (id < 0)
				continue;
			id += STREAM_OFFSET_TXD;
		}
		if (wanted && !(CStreaming::ms_aInfoForModel[id].m_flags & STREAMFLAGS_CANT_REMOVE)) {
			ours[id] = true;
			CStreaming::RequestModel(id, STREAMFLAGS_DONT_REMOVE);
		} else if (wanted) {
			CStreaming::RequestModel(id, 0);
		} else if (ours[id]) {
			ours[id] = false;
			CStreaming::SetModelIsDeletable(id);
		}
	}
	if (wanted)
		CStreaming::LoadAllRequestedModels(false);
}

static RwTexture*
RoomTexture(const RoomTex &tex)
{
	int slot = CTxdStore::FindTxdSlot(tex.txd);
	if (slot < 0 || !CTxdStore::GetSlot(slot)->texDict)
		return nil;
	return RwTexDictionaryFindNamedTexture(CTxdStore::GetSlot(slot)->texDict, tex.name);
}

static RpAtomic*
RoomAtomic(const RoomPlan &rooms, const RoomMesh &m)
{
	RpGeometry *geo = RpGeometryCreate(m.numVerts, m.numTris, rpGEOMETRYPOSITIONS | rpGEOMETRYTEXTURED | rpGEOMETRYPRELIT | rpGEOMETRYLIGHT);
	if (!geo)
		return nil;
	RwV3d *verts = RpMorphTargetGetVertices(RpGeometryGetMorphTarget(geo, 0));
	RwTexCoords *uvs = RpGeometryGetVertexTexCoords(geo, rwTEXTURECOORDINATEINDEX0);
	RwRGBA *colours = RpGeometryGetPreLightColors(geo);
	for (int i = 0; i < m.numVerts; i++) {
		const MeshVert &v = m.verts[i];
		verts[i].x = v.pos.x;
		verts[i].y = v.pos.y;
		verts[i].z = v.pos.z;
		uvs[i].u = v.u;
		uvs[i].v = v.v;
		colours[i].red = v.r;
		colours[i].green = v.g;
		colours[i].blue = v.b;
		colours[i].alpha = v.a;
	}
	RpMaterial *mats[MESH_MATS];
	for (int i = 0; i < m.numMats; i++) {
		const MeshMat &mat = m.mats[i];
		RwTexture *tex;
		RpMaterial *from = nil;
		if (mat.tex >= 0)
			tex = RoomTexture(rooms.tex[mat.tex]);
		else {
			from = RpGeometryGetMaterial(RoomGeometry(mat.model), mat.mat);
			tex = RpMaterialGetTexture(from);
		}
		mats[i] = RpMaterialCreate();
		if (from) {
			RpMaterialSetColor(mats[i], RpMaterialGetColor(from));
			*(RwSurfaceProperties*)RpMaterialGetSurfaceProperties(mats[i]) = *RpMaterialGetSurfaceProperties(from);
		}
		if (tex)
			RpMaterialSetTexture(mats[i], tex); // the room keeps it from now on
	}
	RpTriangle *tris = RpGeometryGetTriangles(geo);
	// in the order of the materials, so that what is see-through comes last
	int n = 0;
	for (int i = 0; i < m.numMats; i++) {
		for (int j = 0; j < m.numTris; j++) {
			if (m.tris[j][3] != i)
				continue;
			RpGeometryTriangleSetVertexIndices(geo, &tris[n], m.tris[j][0], m.tris[j][1], m.tris[j][2]);
			RpGeometryTriangleSetMaterial(geo, &tris[n], mats[i]);
			n++;
		}
		RpMaterialDestroy(mats[i]);
	}
	RwSphere sphere;
	RpMorphTargetCalcBoundingSphere(RpGeometryGetMorphTarget(geo, 0), &sphere);
	RpMorphTargetSetBoundingSphere(RpGeometryGetMorphTarget(geo, 0), &sphere);
	RpGeometryUnlock(geo);

	RpAtomic *atomic = RpAtomicCreate();
	if (atomic) {
		RpAtomicSetFrame(atomic, RwFrameCreate());
		RpAtomicSetGeometry(atomic, geo, 0);
	}
	RpGeometryDestroy(geo);
	return atomic;
}

// boxes for walls and furniture; the floors also as triangles, shadows only fall on those
static CColModel*
RoomCollision(const RoomPlan &rooms, const RoomMesh &m)
{
	CColModel *col = new CColModel;
	CVector lo(1000.0f, 1000.0f, 1000.0f), hi(-1000.0f, -1000.0f, -1000.0f);
	col->numBoxes = m.numBoxes;
	col->boxes = (CColBox*)RwMalloc(m.numBoxes * sizeof(CColBox));
	for (int i = 0; i < m.numBoxes; i++) {
		col->boxes[i].Set(m.boxLo[i], m.boxHi[i], SURFACE_WOOD_SOLID, 0);
		lo = CVector(Min(lo.x, m.boxLo[i].x), Min(lo.y, m.boxLo[i].y), Min(lo.z, m.boxLo[i].z));
		hi = CVector(Max(hi.x, m.boxHi[i].x), Max(hi.y, m.boxHi[i].y), Max(hi.z, m.boxHi[i].z));
	}
	col->numTriangles = rooms.numRooms * 2;
	col->vertices = (CompressedVector*)RwMalloc(rooms.numRooms * 4 * sizeof(CompressedVector));
	col->triangles = (CColTriangle*)RwMalloc(rooms.numRooms * 2 * sizeof(CColTriangle));
	for (int i = 0; i < rooms.numRooms; i++) {
		const RoomDef &room = rooms.rooms[i];
		int a = i * 4;
		col->vertices[a].Set(room.x0, room.y0, 0.0f);
		col->vertices[a + 1].Set(room.x0, room.y1, 0.0f);
		col->vertices[a + 2].Set(room.x1, room.y0, 0.0f);
		col->vertices[a + 3].Set(room.x1, room.y1, 0.0f);
		col->triangles[i * 2].Set(a, a + 1, a + 2, SURFACE_WOOD_SOLID);
		col->triangles[i * 2 + 1].Set(a + 3, a + 2, a + 1, SURFACE_WOOD_SOLID);
	}
	col->boundingBox.Set(lo, hi);
	CVector centre = (lo + hi) * 0.5f;
	col->boundingSphere.Set((hi - lo).Magnitude() * 0.5f, centre);
	return col;
}

static CSimpleModelInfo*
RoomModel(void)
{
	int id = -1;
	CSimpleModelInfo *mi = (CSimpleModelInfo*)CModelInfo::GetModelInfo(ROOM_MODEL, &id);
	if (!mi) {
		for (id = MODELINFOSIZE - 1; id > 0 && CModelInfo::GetModelInfo(id); id--);
		if (id <= 0)
			return nil;
		mi = CModelInfo::AddSimpleModel(id);
		mi->SetModelName(ROOM_MODEL);
		mi->SetTexDictionary("generic");
		mi->SetNumAtomics(1);
		float dist[3] = { 290.0f, 290.0f, 290.0f };
		mi->SetLodDistances(dist);
	}
	inside.model = id;
	// made here, the streaming must neither fetch nor drop it
	CStreaming::ms_aInfoForModel[id].m_loadState = STREAMSTATE_LOADED;
	CStreaming::ms_aInfoForModel[id].m_flags = STREAMFLAGS_DONT_REMOVE;
	return mi;
}

static void
RemoveRooms(void)
{
	CBuilding *building = inside.building == -1 ? nil : CPools::GetBuildingPool()->GetAt(inside.building);
	inside.building = -1;
	if (building) {
		CWorld::Remove(building);
		delete building;
	}
	CSimpleModelInfo *mi = inside.model == -1 ? nil : (CSimpleModelInfo*)CModelInfo::GetModelInfo(inside.model);
	if (mi && mi->GetRwObject()) {
		mi->DeleteRwObject();
		mi->DeleteCollisionModel();
	}
}

static bool
MakeRooms(const RoomPlan &rooms, const CVector &origin)
{
	RemoveRooms();
	CSimpleModelInfo *mi = RoomModel();
	if (!mi)
		return false;
	RoomFiles(rooms, true);
	seeThrough = inside.views = FlatWindows;
	float hour = CClock::GetHours() + CClock::GetMinutes() / 60.0f;
	daylight = 0.22f + 0.6f * Clamp(Min(hour - 5.5f, 21.0f - hour) / 1.5f, 0.0f, 1.0f);
	RoomMesh *m = new RoomMesh;
	m->verts = new MeshVert[MESH_VERTS];
	m->tris = new uint16[MESH_TRIS][4];
	int *map = new int[65536];
	BuildRooms(rooms, *m, RoomSource, map);
	RpAtomic *atomic = m->full ? nil : RoomAtomic(rooms, *m);
	CBuilding *building = atomic ? new CBuilding : nil;
	if (building) {
		mi->SetColModel(RoomCollision(rooms, *m), true);
		CVisibilityPlugins::SetAtomicRenderCallback(atomic, nil);
		CVisibilityPlugins::SetAtomicModelInfo(atomic, mi);
		mi->SetAtomic(0, atomic);
		mi->m_alpha = 255;
		building->SetModelIndexNoCreate(inside.model);
		building->SetPosition(origin);
		building->SetHeading(inside.heading + PI);
		building->m_level = LEVEL_GENERIC;
		building->m_area = ROOM_AREA;
		building->bStreamingDontDelete = true;
		building->bDontStream = true;
		building->CreateRwObject();
		building->GetMatrix().UpdateRW();
		building->UpdateRwFrame();
		CWorld::Add(building);
		inside.building = CPools::GetBuildingPool()->GetIndex(building);
	}
	delete[] map;
	delete[] m->tris;
	delete[] m->verts;
	delete m;
	RoomFiles(rooms, false);
	return building != nil;
}

static void
MovePlayer(CPlayerPed *player, const CVector &pos, float heading)
{
	player->Teleport(pos);
	player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	player->m_fRotationCur = player->m_fRotationDest = heading;
	player->SetHeading(heading);
	TheCamera.SetCameraDirectlyBehindForFollowPed_CamOnAString();
}

// Numpad * and then a number: into that flat, also straight from another one. The numpad fires
// and looks round too, so the game doesn't get to see it meanwhile.
static struct {
	bool on, told;
	int number, digits;
	uint32 at;                // of the last key
	int jump;                 // the flat to go to when this one is left, from 1
} typed;

// also when the game itself took you elsewhere: dead, arrested, another save
static void
LeaveRooms(void)
{
	if (inside.stage == ROOM_NONE)
		return;
	if (inside.stage != ROOM_GOING_IN)
		CTimeCycle::StopExtraColour(false);
	inside.stage = ROOM_NONE;
	typed.jump = 0;
	cityBelow = 0.0f;
	RemoveRooms();
}

static bool
CanGoIn(CPlayerPed *player)
{
	return player && !player->bInVehicle && player->IsPedInControl() && player->bIsStanding && !player->DyingOrDead()
		&& CGame::currArea == AREA_MAIN_MAP && player->m_pWanted->GetWantedLevel() == 0
		&& !CTheScripts::IsPlayerOnAMission() && !CCutsceneMgr::IsRunning() && !CReplay::IsPlayingBack()
		&& TheCamera.GetScreenFadeStatus() == FADE_0;
}

static void
GoInside(const RoomPlan &rooms, const CVector &spot, const CVector &back, float heading, uint32 now)
{
	// spot is on the ground before the door, heading the way out
	inside.plan = &rooms;
	inside.stage = ROOM_GOING_IN;
	inside.at = now + ROOM_FADE_MS;
	inside.door = back;
	inside.heading = heading;
	inside.origin = CVector(spot.x, spot.y, ROOM_Z);
	inside.origin = FromPlan(-rooms.in.x, 0.75f, 0.0f);
	inside.ground = spot.z;
	TheCamera.Fade(0.5f, FADE_OUT);
}

static CVector
DoorSpot(const FlatDoor &door, float away)
{
	float a = DEGTORAD(door.out);
	return CVector(door.x - Sin(a) * away, door.y + Cos(a) * away, door.z);
}

static void
GoInAt(int i, uint32 now)
{
	const FlatDoor &door = flatDoors[i];
	inside.number = i + 1;
	GoInside(*DoorPlan(door), DoorSpot(door, 0.0f), DoorSpot(door, 0.6f) + CVector(0.0f, 0.0f, FEET_OFFSET + 0.1f), DEGTORAD(door.out), now);
}

// homes and places of work each have a switch
static bool
AtWork(const FlatDoor &door)
{
	return door.home.plan >= 0 && homeStyles[door.home.style].trade != TRADE_NONE;
}

static bool
DoorOpens(const FlatDoor &door)
{
	return AtWork(door) ? Workplaces : Flats;
}

static const char*
DoorName(const FlatDoor &door)
{
	return AtWork(door) ? homeStyles[door.home.style].name : "Flat";
}

static int nextDoor;          // of the two debug commands

static int
TakeNextDoor(void)
{
	for (int i = 0; i < ARRAY_SIZE(flatDoors); i++) {
		int n = nextDoor++ % ARRAY_SIZE(flatDoors);
		if (DoorOpens(flatDoors[n]))
			return n;
	}
	return 0;
}

void
RoomTest(void)
{
	if (inside.stage == ROOM_INSIDE) {
		inside.stage = ROOM_GOING_OUT;
		inside.at = CTimer::GetTimeInMilliseconds() + ROOM_FADE_MS;
		TheCamera.Fade(0.5f, FADE_OUT);
	} else if (inside.stage == ROOM_NONE) {
		// all of them one after the other, each in its own house: you come out at its door
		if (Enabled && CanGoIn(FindPlayerPed()))
			GoInAt(TakeNextDoor(), CTimer::GetTimeInMilliseconds());
		else
			RoomHelp("Room test: stand still on foot, no mission, no police after you.");
	}
}

// Signs before the doors. Not the game's own markers: it has room for 32 of those, and missions need them.
#define MAX_SIGNS 40
#define SIGN_SIDES 16
#define SIGN_VERTS (1 + 2 * SIGN_SIDES)
#define SIGN_INDICES (SIGN_SIDES * 9)

struct DoorSign {
	CVector pos;              // the tip
	float seen;               // 1 near, 0 where it begins to show
	bool work;
};

static DoorSign doorSigns[MAX_SIGNS];
static int numSigns;
static uint32 signsFrame;     // they are put up again every frame

static void
PutUpSign(const FlatDoor &door, int number, float dist, uint32 now)
{
	if (numSigns >= MAX_SIGNS)
		return;
	DoorSign &sign = doorSigns[numSigns++];
	float turn = TWOPI * ((now + number * 170) % SIGN_BOUNCE_MS) / SIGN_BOUNCE_MS; // neighbours not in step
	sign.pos = CVector(door.x, door.y, door.z + SIGN_LOW + SIGN_BOUNCE * Sin(turn));
	sign.seen = Clamp((DOOR_SHOWS - dist) / SIGN_FADES, 0.0f, 1.0f);
	sign.work = AtWork(door);
}

// ring 0 is the tip, then the middle and the top
static void
SignPoint(int i, CVector &out, float &alpha)
{
	if (i == 0) {
		out = CVector(0.0f, 0.0f, 0.0f);
		alpha = 0.9f;
		return;
	}
	bool top = i > SIGN_SIDES;
	float a = TWOPI * ((i - 1) % SIGN_SIDES) / SIGN_SIDES, up = top ? 1.0f : 0.5f;
	out = CVector(Cos(a) * SIGN_WIDE * up, Sin(a) * SIGN_WIDE * up, SIGN_TALL * up);
	alpha = top ? 0.2f : 0.65f; // you look through two sides of it
}

void
DrawDoorSigns(void)
{
	if (numSigns == 0 || viewPass != VIEW_NONE || CTimer::GetFrameCounter() - signsFrame > 1)
		return;
	static RwIm3DVertex verts[SIGN_VERTS];
	static RwImVertexIndex indices[SIGN_INDICES];
	static bool ready;
	if (!ready) {
		RwImVertexIndex *to = indices;
		for (int i = 0; i < SIGN_SIDES; i++) {
			int a = 1 + i, b = 1 + (i + 1) % SIGN_SIDES, c = a + SIGN_SIDES, d = b + SIGN_SIDES;
			*to++ = 0; *to++ = b; *to++ = a;
			*to++ = a; *to++ = b; *to++ = d;
			*to++ = a; *to++ = d; *to++ = c;
		}
		ready = true;
	}
	void *cull;
	RwRenderStateGet(rwRENDERSTATECULLMODE, &cull);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATECULLMODE, (void*)rwCULLMODECULLNONE);
	for (int k = 0; k < numSigns; k++) {
		const DoorSign &sign = doorSigns[k];
		for (int i = 0; i < SIGN_VERTS; i++) {
			CVector p;
			float alpha;
			SignPoint(i, p, alpha);
			p += sign.pos;
			// pink for a home, blue for work
			RwIm3DVertexSetRGBA(&verts[i], sign.work ? 97 : 252, sign.work ? 194 : 138, sign.work ? 247 : 242, (uint8)(alpha * sign.seen * 255.0f));
			RwIm3DVertexSetPos(&verts[i], p.x, p.y, p.z);
		}
		if (RwIm3DTransform(verts, SIGN_VERTS, nil, 0)) {
			RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRILIST, indices, SIGN_INDICES);
			RwIm3DEnd();
		}
	}
	RwRenderStateSet(rwRENDERSTATECULLMODE, cull);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
}

// the doors in the city: a sign you see from far, and in you go by walking at the door
static void
UpdateDoors(uint32 now)
{
	numSigns = 0;
	signsFrame = CTimer::GetFrameCounter();
	static uint32 told;
	CPlayerPed *player = FindPlayerPed();
	if (!Enabled || !player || player->bInVehicle || player->DyingOrDead() || CGame::currArea != AREA_MAIN_MAP
		|| CTheScripts::IsPlayerOnAMission() || CCutsceneMgr::IsRunning())
		return;
	for (int i = 0; i < ARRAY_SIZE(flatDoors); i++) {
		const FlatDoor &door = flatDoors[i];
		// hundreds of them, every frame: away with the far ones first
		if (Abs(player->GetPosition().x - door.x) > DOOR_SHOWS || Abs(player->GetPosition().y - door.y) > DOOR_SHOWS || !DoorOpens(door))
			continue;
		CVector spot = DoorSpot(door, 0.0f), d = player->GetPosition() - spot;
		if (d.Magnitude2D() > DOOR_SHOWS || Abs(d.z) > 10.0f)
			continue;
		PutUpSign(door, i, d.Magnitude2D(), now);
		float a = DEGTORAD(door.out);
		CVector out(-Sin(a), Cos(a), 0.0f);
		CPad *pad = CPad::GetPad(0);
		if (d.Magnitude2D() > DOOR_REACH || Abs(d.z - FEET_OFFSET) > 1.0f || DotProduct(player->GetForward(), out) > -0.7f
			|| pad->GetPedWalkLeftRight() == 0 && pad->GetPedWalkUpDown() == 0)
			continue;
		if (CanGoIn(player))
			GoInAt(i, now);
		else if (player->m_pWanted->GetWantedLevel() > 0 && (told == 0 || now - told > 8000)) {
			told = now;
			RoomHelp("Not with the police after you.");
		}
		return;
	}
}

// debug menu: from one door to the next
void
NextDoor(void)
{
	CPlayerPed *player = FindPlayerPed();
	if (inside.stage != ROOM_NONE || !CanGoIn(player)) {
		RoomHelp("Doors: stand still on foot, no mission, no police after you.");
		return;
	}
	int n = TakeNextDoor();
	const FlatDoor &door = flatDoors[n];
	CVector spot = DoorSpot(door, 2.5f) + CVector(0.0f, 0.0f, FEET_OFFSET + 0.1f);
	CTimer::Suspend();
	CStreaming::LoadScene(spot);
	CStreaming::LoadSceneCollision(spot);
	CTimer::Resume();
	MovePlayer(player, spot, CGeneral::LimitRadianAngle(DEGTORAD(door.out) + PI));
	static char text[100];
	sprintf(text, "%s, door %d of %d", DoorName(door), n + 1, (int)ARRAY_SIZE(flatDoors));
	RoomHelp(text);
}

void
TypeNumber(CKeyboardState &keys, bool menu)
{
	static bool star, held[10], hidden;
	int16 *digit[10] = { &keys.NUM0, &keys.NUM1, &keys.NUM2, &keys.NUM3, &keys.NUM4, &keys.NUM5, &keys.NUM6, &keys.NUM7, &keys.NUM8, &keys.NUM9 };
	uint32 now = CTimer::GetTimeInMilliseconds();
	if (menu || !FlatJump || !Enabled)
		typed.on = false;
	else if (keys.MUL && !star) {
		typed.on = true;
		typed.told = false;
		typed.number = typed.digits = 0;
		typed.at = now;
	}
	star = keys.MUL != 0;
	bool any = false;
	for (int i = 0; i < 10; i++) {
		bool down = *digit[i] != 0;
		if (down && !held[i] && typed.on && typed.digits < 3) {
			typed.number = typed.number * 10 + i;
			typed.digits++;
			typed.told = false;
			typed.at = now;
		}
		held[i] = down;
		any = any || down;
	}
	// the last one has to be let go of first
	hidden = typed.on || hidden && any;
	if (hidden)
		for (int i = 0; i < 10; i++)
			*digit[i] = 0;
}

static void
JumpTo(int number, uint32 now)
{
	CPlayerPed *player = FindPlayerPed();
	const int all = ARRAY_SIZE(flatDoors);
	static char text[100];
	if (number < 1 || number > all) {
		sprintf(text, "No flat %d, they go from 1 to %d.", number, all);
		RoomHelp(text);
	} else if (!DoorOpens(flatDoors[number - 1])) {
		sprintf(text, "Flat %d is switched off in the ini.", number);
		RoomHelp(text);
	} else if (inside.stage == ROOM_INSIDE) {
		nextDoor = number;
		typed.jump = number;
		inside.stage = ROOM_GOING_OUT;
		inside.at = now + ROOM_FADE_MS;
		TheCamera.Fade(0.5f, FADE_OUT);
	} else if (inside.stage == ROOM_NONE && CanGoIn(player)) {
		nextDoor = number;
		GoInAt(number - 1, now);
	} else if (inside.stage == ROOM_NONE)
		RoomHelp("Flat jump: stand still on foot, no mission, no police after you.");
}

static void
UpdateNumber(uint32 now)
{
	if (!typed.on)
		return;
	if (now < typed.at) // another save
		typed.on = false;
	else if (typed.digits == 0 && now - typed.at > 4000) {
		typed.on = false;
		RoomHelp("Flat jump: no number.");
	} else if (typed.digits == 3 || typed.number * 10 > (int)ARRAY_SIZE(flatDoors) || typed.digits > 0 && now - typed.at > 900) {
		typed.on = false;
		JumpTo(typed.number, now);
	} else if (!typed.told) {
		typed.told = true;
		static char text[60];
		if (typed.digits > 0)
			sprintf(text, "Go to flat %d...", typed.number);
		else
			sprintf(text, "Go to flat: type 1 to %d on the numpad.", (int)ARRAY_SIZE(flatDoors));
		RoomHelp(text);
	}
}

static CColModel*
RoomBoxes(void)
{
	return inside.building == -1 || inside.model == -1 ? nil : CModelInfo::GetModelInfo(inside.model)->GetColModel();
}

// No jump at what is too high to stand on under this ceiling.
bool
RoomToJump(CPed *ped)
{
	CColModel *col = inside.stage == ROOM_NONE || inside.stage == ROOM_GOING_IN ? nil : RoomBoxes();
	if (!col)
		return true;
	const RoomPlan &rooms = *inside.plan;
	CVector from = ToPlan(ped->GetPosition()), ahead = ToPlan(ped->GetPosition() + ped->GetForward()) - from;
	float feet = from.z - FEET_OFFSET;
	for (int i = 0; i < col->numBoxes; i++) {
		const CColBox &box = col->boxes[i];
		if (box.max.z < feet + 0.25f || box.max.z > feet + 1.6f || box.max.z + FEET_OFFSET + HEAD_ROOM < rooms.height)
			continue;
		// what is under a window is part of the wall
		CVector mid = (box.min + box.max) * 0.5f;
		bool stands = false;
		for (int j = 0; j < rooms.numRooms && !stands; j++)
			stands = mid.x > rooms.rooms[j].x0 && mid.x < rooms.rooms[j].x1 && mid.y > rooms.rooms[j].y0 && mid.y < rooms.rooms[j].y1;
		if (!stands)
			continue;
		for (float d = 0.0f; d < 2.6f; d += 0.2f) {
			CVector p = from + ahead * d;
			if (p.x > box.min.x - 0.35f && p.x < box.max.x + 0.35f && p.y > box.min.y - 0.35f && p.y < box.max.y + 0.35f)
				return false;
		}
	}
	return true;
}

// and if you got up there all the same, back to where you last stood right
static void
MindYourHead(CPlayerPed *player)
{
	float over = ToPlan(player->GetPosition()).z + HEAD_ROOM - inside.plan->height;
	bool fits = over < 0.0f;
	if (fits && player->bIsStanding)
		inside.good = player->GetPosition();
	else if (!fits && player->bIsStanding) {
		player->SetPosition(inside.good);
		player->SetMoveSpeed(0.0f, 0.0f, 0.0f);
	} else if (!fits) {
		// a jump ends at the ceiling
		CVector speed = player->GetMoveSpeed();
		player->SetPosition(player->GetPosition() - CVector(0.0f, 0.0f, over));
		player->SetMoveSpeed(speed.x, speed.y, Min(speed.z, 0.0f));
	}
}

// The camera stays under the ceiling whatever it follows, near enough not to look through it.
void
KeepCameraIn(CVector &pos)
{
	if (inside.stage != ROOM_INSIDE && inside.stage != ROOM_GOING_OUT)
		return;
	float top = ROOM_Z + inside.plan->height;
	pos.z = Min(pos.z, top - 0.12f);
	float clip = Max(top - pos.z, 0.05f);
	if (clip < RwCameraGetNearClipPlane(TheCamera.m_pRwCamera))
		RwCameraSetNearClipPlane(TheCamera.m_pRwCamera, clip);
}

static float
FrontWidth(const RoomPlan &rooms)
{
	for (int i = 0; i < rooms.numGaps; i++)
		if (rooms.gaps[i].kind == GAP_FRONT)
			return Max(rooms.gaps[i].width, 1.2f);
	return 1.2f;
}

// every frame, before anything that may give up early
static void
UpdateRooms(uint32 now)
{
	numSigns = 0;
	if (CReplay::IsPlayingBack())
		return;
	if (inside.stage == ROOM_NONE) {
		UpdateDoors(now);
		return;
	}
	CPlayerPed *player = FindPlayerPed();
	if (!player || CGame::currArea != (inside.stage == ROOM_GOING_IN ? AREA_MAIN_MAP : ROOM_AREA)) {
		LeaveRooms();
		return;
	}
	if (player->DyingOrDead()) {
		if (inside.stage == ROOM_GOING_IN) {
			LeaveRooms();
			TheCamera.Fade(0.5f, FADE_IN);
		}
		return; // the game brings you to the hospital
	}
	if (inside.stage == ROOM_INSIDE) {
		CVector pos = ToPlan(player->GetPosition()), out_ = FromPlan(0.0f, -1.0f, 0.0f) - inside.origin;
		CPad *pad = CPad::GetPad(0);
		bool walks = pad->GetPedWalkLeftRight() != 0 || pad->GetPedWalkUpDown() != 0;
		// into the front door, or somehow out through a wall
		bool out = pos.y < 0.6f && Abs(pos.x - inside.plan->in.x) < FrontWidth(*inside.plan) * 0.5f && DotProduct(player->GetForward(), out_) > 0.7f && walks || pos.z < -5.0f;
		if (out && player->IsPedInControl())
			RoomTest();
		else
			MindYourHead(player);
		return;
	}
	player->SetMoveSpeed(0.0f, 0.0f, player->GetMoveSpeed().z);
	if (now < inside.at)
		return;
	if (inside.stage == ROOM_GOING_IN) {
		CTimer::Suspend();
		// from far away: the street has to be there for the windows
		CVector street(inside.door);
		if ((player->GetPosition() - street).Magnitude2D() > 30.0f) {
			CStreaming::LoadScene(street);
			CStreaming::LoadSceneCollision(street);
		}
		bool made = MakeRooms(*inside.plan, inside.origin);
		CTimer::Resume();
		if (made) {
			inside.stage = ROOM_INSIDE;
			CGame::currArea = ROOM_AREA;
			CTimeCycle::StartExtraColour(ROOM_LIGHT, false);
			cityBelow = ROOM_Z - inside.ground;
			MovePlayer(player, FromPlan(inside.plan->in.x, inside.plan->in.y, FEET_OFFSET + 0.02f), CGeneral::LimitRadianAngle(inside.heading + PI));
			inside.good = player->GetPosition();
			static char text[150], where[40];
			const HighView *high = HighViewOf(inside.number);
			where[0] = '\0';
			if (high)
				sprintf(where, " on floor %d of %d", high->floor, high->floors);
			sprintf(text, "%s%s, door %d of %d. Walk into the front door behind you to leave.", DoorName(flatDoors[inside.number - 1]), where, inside.number, (int)ARRAY_SIZE(flatDoors));
			RoomHelp(text);
		} else {
			inside.stage = ROOM_NONE;
			RemoveRooms();
			RoomHelp("Room test: could not make the room.");
		}
	} else if (typed.jump != 0) {
		// on to the next one in the dark, by way of the street before it
		int number = typed.jump;
		CVector street = DoorSpot(flatDoors[number - 1], 0.6f) + CVector(0.0f, 0.0f, FEET_OFFSET + 0.1f);
		CGame::currArea = AREA_MAIN_MAP;
		CTimer::Suspend();
		CStreaming::LoadScene(street);
		CStreaming::LoadSceneCollision(street);
		CTimer::Resume();
		MovePlayer(player, street, DEGTORAD(flatDoors[number - 1].out));
		LeaveRooms();
		GoInAt(number - 1, now);
		inside.at = now;
		return;
	} else {
		CGame::currArea = AREA_MAIN_MAP;
		CStreaming::LoadScene(inside.door);
		CStreaming::LoadSceneCollision(inside.door);
		MovePlayer(player, inside.door, inside.heading);
		LeaveRooms();
	}
	TheCamera.Fade(0.5f, FADE_IN);
}

// ------------------------------------------------------------- out of the windows
// Main.cpp draws the city first, with the camera down there, and then the flat over it. Every
// window has a place of its own in the outer wall of a real house, viewSpots: the flat is moved
// there and turned round for it, so nobody outside can walk into the room. What is on your side
// of the glass is cut off, the wall of that house too, and what is beside it: the next window may
// look out somewhere else. Windows next to each other with the same place are drawn together.

#define CITY_VIEWS 8
#define FLAT_CORNERS 12

struct CityView {
	ViewRect rect;
	float closest;            // m ahead, the nearest of its glass
	const int16 *spot;        // see WindowSpot
	CVector lo, hi, out;      // corners of the glass and the way out, on the floor plan
};

static struct {
	CVector eye, right, front, up; // to put them back exactly
	CVector source, camFront, camUp;
	float nearClip, farClip, fog;
	int colours;
	int num;
	CityView views[CITY_VIEWS];
} view;

ViewRect viewRect;
static CVector viewCuts[VIEW_CUTS]; // of the one being drawn
static float viewAhead;

static CVector
TurnBy(const CVector &v, float angle)
{
	float c = Cos(angle), s = Sin(angle);
	return CVector(v.x * c - v.y * s, v.x * s + v.y * c, v.z);
}

static float
SpotTurn(const int16 *spot)
{
	return DEGTORAD(spot[3] * 0.01f);
}

// where the flat's floor plan has its 0 0 0 down in the city
static CVector
SpotOrigin(const int16 *spot)
{
	return FromPlan(spot[0] * 0.01f, spot[1] * 0.01f, spot[2] * 0.01f - cityBelow);
}

// from up here to the same place down there
static CVector
ToCity(const int16 *spot, const CVector &pos)
{
	return SpotOrigin(spot) + TurnBy(pos - inside.origin, SpotTurn(spot));
}

static void
SetView(const CVector &pos, const CVector &right, const CVector &front, const CVector &up)
{
	TheCamera.GetMatrix().GetPosition() = pos;
	TheCamera.GetMatrix().GetRight() = right;
	TheCamera.GetMatrix().GetForward() = front;
	TheCamera.GetMatrix().GetUp() = up;
	RwFrame *frame = RwCameraGetFrame(TheCamera.m_pRwCamera);
	*RwMatrixGetPos(RwFrameGetMatrix(frame)) = pos;
	*RwMatrixGetRight(RwFrameGetMatrix(frame)) = right;
	*RwMatrixGetAt(RwFrameGetMatrix(frame)) = front;
	*RwMatrixGetUp(RwFrameGetMatrix(frame)) = up;
	RwMatrixUpdate(RwFrameGetMatrix(frame));
	RwFrameUpdateObjects(frame);
	TheCamera.CalculateDerivedValues();
}

static void
ViewColours(bool city)
{
	if (city)
		CTimeCycle::StopExtraColour(false);
	else
		CTimeCycle::StartExtraColour(ROOM_LIGHT, false);
	// not a step on in time
	CTimeCycle::m_CurrentStoredValue = (view.colours - 1) & 0xF;
	CTimeCycle::Update();
}

// Makes the rectangle smaller to what is seen of it through a gap, false if that is nothing.
static bool
SeenThrough(const GapDef &gap, ViewRect &r, float &closest)
{
	CVector corners[2][FLAT_CORNERS], eye = TheCamera.GetPosition();
	int num = 4, now = 0;
	for (int k = 0; k < 4; k++) {
		float d = k == 0 || k == 3 ? -gap.width * 0.5f : gap.width * 0.5f;
		CVector p = FromPlan(gap.x + (gap.alongX ? d : 0.0f), gap.y + (gap.alongX ? 0.0f : d), k < 2 ? gap.low : gap.high) - eye;
		corners[0][k] = CVector(DotProduct(p, TheCamera.GetRight()), DotProduct(p, TheCamera.GetForward()), DotProduct(p, TheCamera.GetUp()));
	}
	for (int side = 0; side < 5 && num > 0; side++) {
		const CVector *from = corners[now];
		CVector *to = corners[now ^ 1];
		float in[FLAT_CORNERS];
		int kept = 0;
		for (int k = 0; k < num; k++)
			switch (side) {
			case 0: in[k] = from[k].y - 0.02f; break;
			case 1: in[k] = from[k].x - r.x0 * from[k].y; break;
			case 2: in[k] = r.x1 * from[k].y - from[k].x; break;
			case 3: in[k] = from[k].z - r.z0 * from[k].y; break;
			default: in[k] = r.z1 * from[k].y - from[k].z; break;
			}
		for (int k = 0; k < num; k++) {
			int next = (k + 1) % num;
			if (in[k] >= 0.0f)
				to[kept++] = from[k];
			if ((in[k] < 0.0f) != (in[next] < 0.0f))
				to[kept++] = from[k] + (from[next] - from[k]) * (in[k] / (in[k] - in[next]));
		}
		num = kept;
		now ^= 1;
	}
	if (num < 3)
		return false;
	ViewRect s = { r.x1, r.x0, r.z1, r.z0 };
	closest = 1000.0f;
	for (int k = 0; k < num; k++) {
		const CVector &p = corners[now][k];
		s.x0 = Min(s.x0, p.x / p.y);
		s.x1 = Max(s.x1, p.x / p.y);
		s.z0 = Min(s.z0, p.z / p.y);
		s.z1 = Max(s.z1, p.z / p.y);
		closest = Min(closest, p.y);
	}
	r = s;
	return r.x1 - r.x0 > 0.001f && r.z1 - r.z0 > 0.001f;
}

static bool
HasGap(const RoomDef &room, const GapDef &gap)
{
	if (gap.alongX)
		return gap.x > room.x0 && gap.x < room.x1 && (Abs(gap.y - room.y0) < 0.1f || Abs(gap.y - room.y1) < 0.1f);
	return gap.y > room.y0 && gap.y < room.y1 && (Abs(gap.x - room.x0) < 0.1f || Abs(gap.x - room.x1) < 0.1f);
}

// the way out of a window, on the floor plan
static CVector
GapOut(const GapDef &gap)
{
	const RoomPlan &rooms = *inside.plan;
	float side = 1.0f;
	for (int i = 0; i < rooms.numRooms; i++) {
		const RoomDef &room = rooms.rooms[i];
		if (HasGap(room, gap))
			side = gap.alongX ? gap.y - (room.y0 + room.y1) * 0.5f : gap.x - (room.x0 + room.x1) * 0.5f;
	}
	side = side < 0.0f ? -1.0f : 1.0f;
	return gap.alongX ? CVector(0.0f, side, 0.0f) : CVector(side, 0.0f, 0.0f);
}

static void
GapCorners(const GapDef &gap, CVector &lo, CVector &hi)
{
	CVector half(gap.alongX ? gap.width * 0.5f : 0.0f, gap.alongX ? 0.0f : gap.width * 0.5f, 0.0f);
	lo = CVector(gap.x, gap.y, gap.low) - half;
	hi = CVector(gap.x, gap.y, gap.high) + half;
}

static bool
SamePlace(const int16 *a, const int16 *b)
{
	return memcmp(a, b, sizeof(viewSpots[0][0])) == 0;
}

static bool
SameWall(const CVector &a, const CVector &outA, const CVector &b, const CVector &outB)
{
	return DotProduct(outA, outB) > 0.9f && Abs(DotProduct(a - b, outA)) < 0.05f;
}

// The glass, seen from the camera up here: the way out and the four edges, inwards. A finger
// wider than it is, the frame covers that.
static void
GlassCuts(const CityView &v, CVector *normals, float *ahead)
{
	const float more = 0.04f;
	CVector eye = view.eye, wide = v.hi - v.lo;
	wide.z = 0.0f;
	wide = wide * (more / Max(wide.Magnitude(), 0.01f));
	CVector lo = v.lo - wide, hi = v.hi + wide, corner[4];
	corner[0] = FromPlan(lo.x, lo.y, lo.z - more) - eye;
	corner[1] = FromPlan(hi.x, hi.y, lo.z - more) - eye;
	corner[2] = FromPlan(hi.x, hi.y, hi.z + more) - eye;
	corner[3] = FromPlan(lo.x, lo.y, hi.z + more) - eye;
	CVector mid = (corner[0] + corner[2]) * 0.5f;
	normals[0] = FromPlan(v.out.x, v.out.y, 0.0f) - inside.origin;
	ahead[0] = DotProduct(normals[0], mid);
	for (int i = 0; i < 4; i++) {
		CVector n = CrossProduct(corner[i], corner[(i + 1) & 3]);
		float size = n.Magnitude();
		// right in the wall you see nothing of it anyway
		n = size > 0.0001f ? n * (1.0f / size) : normals[0];
		normals[i + 1] = DotProduct(n, mid) < 0.0f ? n * -1.0f : n;
		ahead[i + 1] = 0.0f;
	}
}

// Can you see through both at one spot of the picture, and which one is nearer there? 0 no,
// 1 the first, 2 the second.
static int
WhichInFront(const CityView &a, const CityView &b)
{
	float x0 = Max(a.rect.x0, b.rect.x0), x1 = Min(a.rect.x1, b.rect.x1), z0 = Max(a.rect.z0, b.rect.z0), z1 = Min(a.rect.z1, b.rect.z1);
	if (x0 >= x1 || z0 >= z1)
		return 0;
	CVector na[VIEW_CUTS], nb[VIEW_CUTS];
	float da[VIEW_CUTS], db[VIEW_CUTS];
	GlassCuts(a, na, da);
	GlassCuts(b, nb, db);
	const int steps = 12;
	for (int i = 0; i < steps * steps; i++) {
		CVector d = TheCamera.GetForward() + TheCamera.GetRight() * (x0 + (x1 - x0) * (i % steps + 0.5f) / steps)
			+ TheCamera.GetUp() * (z0 + (z1 - z0) * (i / steps + 0.5f) / steps);
		bool in = true;
		for (int k = 1; k < VIEW_CUTS && in; k++)
			in = DotProduct(d, na[k]) > 0.0f && DotProduct(d, nb[k]) > 0.0f;
		float ta = DotProduct(d, na[0]), tb = DotProduct(d, nb[0]);
		if (in && ta > 0.001f && tb > 0.001f)
			return da[0] / ta < db[0] / tb ? 1 : 2;
	}
	return 0;
}

static void
AddWindow(int number, ViewRect r)
{
	const RoomPlan &rooms = *inside.plan;
	float closest;
	if (!SeenThrough(rooms.gaps[number], r, closest))
		return;
	int window = 0;
	for (int i = 0; i < number; i++)
		if (rooms.gaps[i].kind >= GAP_WINDOW)
			window++;
	const int16 *spot = WindowSpot(inside.number, window);
	CVector out = GapOut(rooms.gaps[number]), lo, hi;
	GapCorners(rooms.gaps[number], lo, hi);
	for (int i = 0; i < view.num; i++) {
		CityView &v = view.views[i];
		if (!SamePlace(v.spot, spot) || !SameWall(v.lo, v.out, lo, out))
			continue;
		// both and the wall in between, unless another one with a place of its own is there
		CVector from(Min(v.lo.x, lo.x), Min(v.lo.y, lo.y), Min(v.lo.z, lo.z)), to(Max(v.hi.x, hi.x), Max(v.hi.y, hi.y), Max(v.hi.z, hi.z));
		bool alone = true;
		for (int k = 0, w = 0; k < rooms.numGaps; k++) {
			if (rooms.gaps[k].kind < GAP_WINDOW)
				continue;
			const int16 *other = WindowSpot(inside.number, w++);
			if (rooms.gaps[k].kind != GAP_VIEW || SamePlace(other, spot))
				continue;
			CVector a, b;
			GapCorners(rooms.gaps[k], a, b);
			if (SameWall(a, GapOut(rooms.gaps[k]), lo, out) && a.x < to.x + 0.06f && b.x > from.x - 0.06f && a.y < to.y + 0.06f && b.y > from.y - 0.06f)
				alone = false;
		}
		if (!alone)
			continue;
		v.lo = from;
		v.hi = to;
		v.rect.x0 = Min(v.rect.x0, r.x0);
		v.rect.x1 = Max(v.rect.x1, r.x1);
		v.rect.z0 = Min(v.rect.z0, r.z0);
		v.rect.z1 = Max(v.rect.z1, r.z1);
		v.closest = Min(v.closest, closest);
		return;
	}
	if (view.num == CITY_VIEWS)
		return;
	CityView &v = view.views[view.num++];
	v.rect = r;
	v.closest = closest;
	v.spot = spot;
	v.lo = lo;
	v.hi = hi;
	v.out = out;
}

// from room to room through the open doorways
static void
LookAround(int number, const ViewRect &r, int from, int depth)
{
	const RoomPlan &rooms = *inside.plan;
	CVector eye = ToPlan(TheCamera.GetPosition());
	for (int i = 0; i < rooms.numGaps; i++) {
		const GapDef &gap = rooms.gaps[i];
		if (i == from || gap.kind == GAP_FRONT || gap.kind == GAP_WINDOW || !HasGap(rooms.rooms[number], gap))
			continue;
		if (gap.kind == GAP_VIEW) {
			AddWindow(i, r);
			continue;
		}
		if (depth == 0)
			continue;
		ViewRect s = r;
		float closest, off = Abs(gap.alongX ? eye.y - gap.y : eye.x - gap.x), along = Abs(gap.alongX ? eye.x - gap.x : eye.y - gap.y);
		// standing in the doorway you see it all
		if ((off > 0.4f || along > gap.width * 0.5f + 0.2f) && !SeenThrough(gap, s, closest))
			continue;
		for (int k = 0; k < rooms.numRooms; k++)
			if (k != number && HasGap(rooms.rooms[k], gap))
				LookAround(k, s, i, depth - 1);
	}
}

static float
ViewSize(const ViewRect &r)
{
	return (r.x1 - r.x0) * (r.z1 - r.z0);
}

// how many times the city is to be drawn, 0: no window in sight
int
OpenViews(bool canCut)
{
	view.num = 0;
	if (cityBelow == 0.0f || !inside.views || inside.building == -1 || CGame::currArea != ROOM_AREA || CReplay::IsPlayingBack())
		return 0;
	const RoomPlan &rooms = *inside.plan;
	RwV2d half = *RwCameraGetViewWindow(TheCamera.m_pRwCamera);
	ViewRect all = { -half.x, half.x, -half.y, half.y };
	CVector eye = ToPlan(TheCamera.GetPosition());
	bool in = false;
	for (int i = 0; i < rooms.numRooms && !in; i++) {
		const RoomDef &room = rooms.rooms[i];
		if (eye.x < room.x0 || eye.x > room.x1 || eye.y < room.y0 || eye.y > room.y1)
			continue;
		in = true;
		LookAround(i, all, -1, 5);
	}
	if (!in)
		for (int i = 0; i < rooms.numGaps; i++)
			if (rooms.gaps[i].kind == GAP_VIEW)
				AddWindow(i, all);
	if (view.num == 0)
		return 0;
	if (!canCut)
		// one picture for all of them, right for the biggest
		for (; view.num > 1; view.num--) {
			CityView &a = view.views[0], &b = view.views[view.num - 1];
			if (ViewSize(b.rect) > ViewSize(a.rect)) {
				a.spot = b.spot;
				a.lo = b.lo;
				a.hi = b.hi;
				a.out = b.out;
			}
			a.rect.x0 = Min(a.rect.x0, b.rect.x0);
			a.rect.x1 = Max(a.rect.x1, b.rect.x1);
			a.rect.z0 = Min(a.rect.z0, b.rect.z0);
			a.rect.z1 = Max(a.rect.z1, b.rect.z1);
			a.closest = Min(a.closest, b.closest);
		}
	view.eye = TheCamera.GetPosition();
	// what is seen through two of them, round a corner, belongs to the nearer one: that comes last
	for (int n = 0; n < view.num; n++)
		for (int i = 0; i < view.num; i++)
			for (int k = i + 1; k < view.num; k++)
				if (WhichInFront(view.views[i], view.views[k]) == 1) {
					CityView v = view.views[i];
					view.views[i] = view.views[k];
					view.views[k] = v;
				}
	view.nearClip = RwCameraGetNearClipPlane(TheCamera.m_pRwCamera);
	view.farClip = RwCameraGetFarClipPlane(TheCamera.m_pRwCamera);
	view.fog = RwCameraGetFogDistance(TheCamera.m_pRwCamera);
	view.colours = CTimeCycle::m_CurrentStoredValue;
	view.right = TheCamera.GetRight();
	view.front = TheCamera.GetForward();
	view.up = TheCamera.GetUp();
	const CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	view.source = cam.Source;
	view.camFront = cam.Front;
	view.camUp = cam.Up;
	viewPass = VIEW_CITY;
	CGame::currArea = AREA_MAIN_MAP;
	ViewColours(true);
	return view.num;
}

void
OpenView(int number)
{
	const CityView &v = view.views[number];
	viewRect = v.rect;
	float clip = Clamp(v.closest * 0.9f, Min(view.nearClip, 0.1f), 20.0f);
	RwCameraSetNearClipPlane(TheCamera.m_pRwCamera, clip);
	RwCameraSetFarClipPlane(TheCamera.m_pRwCamera, CTimeCycle::GetFarClip());
	RwCameraSetFogDistance(TheCamera.m_pRwCamera, CTimeCycle::GetFogStart());
	CDraw::SetNearClipZ(clip);
	CDraw::SetFarClipZ(CTimeCycle::GetFarClip());
	float turn = SpotTurn(v.spot), ahead[VIEW_CUTS];
	// worked out up here, it only turns with the camera
	GlassCuts(v, viewCuts, ahead);
	viewAhead = ahead[0];
	for (int i = 0; i < VIEW_CUTS; i++)
		viewCuts[i] = TurnBy(viewCuts[i], turn);
	CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	cam.Source = ToCity(v.spot, view.source);
	cam.Front = TurnBy(view.camFront, turn);
	cam.Up = TurnBy(view.camUp, turn);
	SetView(ToCity(v.spot, view.eye), TurnBy(view.right, turn), TurnBy(view.front, turn), TurnBy(view.up, turn));
	// nothing counts as seen that is not behind the glass
	const float more = 0.01f;
	float x0 = viewRect.x0 - more, x1 = viewRect.x1 + more, z0 = viewRect.z0 - more, z1 = viewRect.z1 + more;
	CVector *planes = TheCamera.m_vecFrustumNormals;
	planes[0] = CVector(1.0f, -x1, 0.0f);
	planes[1] = CVector(-1.0f, x0, 0.0f);
	planes[2] = CVector(0.0f, z0, -1.0f);
	planes[3] = CVector(0.0f, -z1, 1.0f);
	for (int i = 0; i < 4; i++)
		planes[i].Normalise();
}

// what is being drawn, cut out along the edges of its glass
void
ViewCuts(CVector *normals, float *ahead)
{
	for (int i = 0; i < VIEW_CUTS; i++) {
		normals[i] = viewCuts[i];
		ahead[i] = i ? 0.0f : viewAhead;
	}
}

void
CloseViews(void)
{
	CCam &cam = TheCamera.Cams[TheCamera.ActiveCam];
	cam.Source = view.source;
	cam.Front = view.camFront;
	cam.Up = view.camUp;
	SetView(view.eye, view.right, view.front, view.up);
	RwCameraSetNearClipPlane(TheCamera.m_pRwCamera, view.nearClip);
	RwCameraSetFarClipPlane(TheCamera.m_pRwCamera, view.farClip);
	RwCameraSetFogDistance(TheCamera.m_pRwCamera, view.fog);
	CDraw::SetNearClipZ(view.nearClip);
	CDraw::SetFarClipZ(view.farClip);
	CGame::currArea = ROOM_AREA;
	ViewColours(false);
	viewPass = VIEW_ROOM;
}

// From above, the two edges of what is to be drawn, 1 m ahead. Only that much of the map is gone through.
void
ViewEdges(CVector &left, CVector &right)
{
	CVector2D ahead(TheCamera.CamFrontXNorm, TheCamera.CamFrontYNorm), side(TheCamera.GetRight().x, TheCamera.GetRight().y);
	const float most = 3.0f;
	float lo = most, hi = -most;
	for (int k = 0; k < 4; k++) {
		CVector d = TheCamera.GetForward() + TheCamera.GetRight() * (k & 1 ? viewRect.x1 : viewRect.x0) + TheCamera.GetUp() * (k & 2 ? viewRect.z1 : viewRect.z0);
		float on = d.x * ahead.x + d.y * ahead.y, off = d.x * side.x + d.y * side.y;
		if (on < 0.1f) {
			lo = -most;
			hi = most;
			break;
		}
		lo = Min(lo, off / on);
		hi = Max(hi, off / on);
	}
	lo = Clamp(lo - 0.05f, -most, most);
	hi = Clamp(hi + 0.05f, -most, most);
	left = CVector(ahead.x + side.x * lo, ahead.y + side.y * lo, 0.0f);
	right = CVector(ahead.x + side.x * hi, ahead.y + side.y * hi, 0.0f);
}

// Is that in sight through one of the windows? Asked between two pictures, for the last one.
bool
SeenOutside(const CVector &center, float radius)
{
	for (int i = 0; i < view.num; i++) {
		const int16 *spot = view.views[i].spot;
		CVector here = inside.origin + TurnBy(center - SpotOrigin(spot), -SpotTurn(spot));
		if (TheCamera.IsSphereVisible(here, radius, &TheCamera.GetCameraMatrix()))
			return true;
	}
	return false;
}

bool
NearWindows(CEntity *entity)
{
	return cityBelow != 0.0f && entity->GetPosition().z < ROOM_Z * 0.5f && (entity->GetPosition() - inside.door).Magnitude2D() < 170.0f;
}

bool
Unseen(CEntity *entity)
{
	bool up = entity->GetPosition().z > ROOM_Z * 0.5f;
	return viewPass == VIEW_CITY ? up : viewPass == VIEW_ROOM && !up;
}

// ------------------------------------------------------------- the bank
// El Banco Corrupto Grande is all there in the game: hall, stairs, vault, the alarm and the way in
// and out, in main.scm. The door opens when "The Job" is done. Whoever does a later mission without
// it, from the debug menu, would never get in: then it opens as well. The rest is up to the script.

#define BANK_JOB 24            // "The Job", as in the debug menu; 75 and up are odd jobs and races
#define BANK_ODD_JOBS 75
#define BANK_OPEN 1004         // the script's variable
#define BANK_DOOR 131020       // where it asks for that
#define BANK_ALARM 49438       // the script with the alarm and the money, runs from then on

int debugMission = 0;          // started from the debug menu

static bool
BankOpened(void)
{
	return *CTheScripts::GetPointerToScriptVariable(BANK_OPEN) == 1;
}

// only with the main.scm these numbers are from
static bool
BankKnown(void)
{
	static const uint8 door[] = { 0x38, 0x00, 0x02, 0xEC, 0x03, 0x04, 0x01 }, alarm[] = { 0xA4, 0x03, 'A', 'M', 'B', 'B', 'A', 'N', 'K' };
	return memcmp(&CTheScripts::ScriptSpace[BANK_DOOR], door, sizeof(door)) == 0
		&& memcmp(&CTheScripts::ScriptSpace[BANK_ALARM], alarm, sizeof(alarm)) == 0;
}

static bool
OpenTheBank(void)
{
	if (!BankKnown() || BankOpened())
		return false;
	*CTheScripts::GetPointerToScriptVariable(BANK_OPEN) = 1;
	for (CRunningScript *script = CTheScripts::pActiveScripts; script; script = script->GetNext())
		if (!CGeneral::faststricmp(script->m_abScriptName, "ambbank"))
			return true;
	CTheScripts::StartNewScript(BANK_ALARM);
	return true;
}

// debug menu
void
OpenBank(void)
{
	RoomHelp(OpenTheBank() ? "The bank is open now, as after The Job." : BankKnown() ? "The bank is open already." : "This main.scm is not the one the bank is known from.");
}

static void
UpdateBank(uint32 now)
{
	static int passed;
	static uint32 last, idle;
	if (now - last < 1000 && now >= last)
		return;
	if (now < last) // another save
		debugMission = 0;
	last = now;
	bool done = CStats::MissionsPassed > passed;
	passed = CStats::MissionsPassed;
	const char *name = CStats::LastMissionPassedName;
	if (done && debugMission > BANK_JOB && debugMission < BANK_ODD_JOBS || !strncmp(name, "CAP_1", 6) || !strncmp(name, "FIN_1", 6))
		OpenTheBank();
	// over, passed or not
	if (CTheScripts::IsPlayerOnAMission() || debugMission == 0)
		idle = now;
	else if (done || now - idle > 15000)
		debugMission = 0;
}
