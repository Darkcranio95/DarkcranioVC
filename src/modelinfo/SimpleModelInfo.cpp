#include "common.h"
#include <ctype.h>

#include "General.h"
#include "Camera.h"
#include "Renderer.h"
#include "ModelInfo.h"
#include "AnimManager.h"
#include "custompipes.h"
#include "RwHelper.h"

void
CSimpleModelInfo::DeleteRwObject(void)
{
	int i;
	RwFrame *f;
	for(i = 0; i < m_numAtomics; i++)
		if(m_atomics[i]){
			f = RpAtomicGetFrame(m_atomics[i]);
			RpAtomicDestroy(m_atomics[i]);
			RwFrameDestroy(f);
			m_atomics[i] = nil;
			RemoveTexDictionaryRef();
			if(GetAnimFileIndex() != -1)
				CAnimManager::RemoveAnimBlockRef(GetAnimFileIndex());
		}
}

RwObject*
CSimpleModelInfo::CreateInstance(void)
{
	RpAtomic *atomic;
	if(m_atomics[0] == nil)
		return nil;
	atomic = RpAtomicClone(m_atomics[0]);
	RpAtomicSetFrame(atomic, RwFrameCreate());
	return (RwObject*)atomic;
}

RwObject*
CSimpleModelInfo::CreateInstance(RwMatrix *matrix)
{
	RpAtomic *atomic;
	RwFrame *frame;

	if(m_atomics[0] == nil)
		return nil;
	atomic = RpAtomicClone(m_atomics[0]);
	frame = RwFrameCreate();
	*RwFrameGetMatrix(frame) = *matrix;
	RpAtomicSetFrame(atomic, frame);
	return (RwObject*)atomic;
}

void
CSimpleModelInfo::Init(void)
{
	m_atomics[0] = nil;
	m_atomics[1] = nil;
	m_atomics[2] = nil;
	m_numAtomics = 0;
	m_firstDamaged  = 0;
	m_wetRoadReflection    = 0;
	m_isDamaged     = 0;
	m_isBigBuilding = 0;
	m_noFade        = 0;
	m_drawLast      = 0;
	m_additive      = 0;
	m_isSubway      = 0;
	m_ignoreLight   = 0;
	m_noZwrite      = 0;
	m_noShadows     = 0;
	m_ignoreDrawDist  = 0;
	m_isCodeGlass     = 0;
	m_isArtistGlass   = 0;
}

#ifdef LIBRW
// Some fences on the map have their wire on one side only, and are gone when you walk round them.
// They get the other side here: the same triangles once more, turned round.
static bool
IsWire(RpMaterial *material)
{
	static const char *names[] = { "fence", "fnce", "wire", "mesh", "rail", "barb", "chainlink" };
	static const char *solid[] = { "trailer", "barber", "window", "winmesh", "railwin", "wood", "wud", "_wd", "post", "wall" };
	RwTexture *tex = RpMaterialGetTexture(material);
	if(tex == nil)
		return false;
	char name[33];
	int len;
	for(len = 0; len < 32 && RwTextureGetName(tex)[len]; len++)
		name[len] = tolower((uint8)RwTextureGetName(tex)[len]);
	name[len] = '\0';
	// solid ones have a back of their own or none to be seen
	for(int i = 0; i < ARRAY_SIZE(solid); i++)
		if(strstr(name, solid[i]))
			return false;
	for(int i = 0; i < ARRAY_SIZE(names); i++)
		if(strstr(name, names[i]))
			return true;
	return false;
}

// is more than a bit of it without a back?
static bool
IsOneSided(rw::Geometry *geo, int material)
{
	const rw::V3d *verts = geo->morphTargets[0].vertices;
	int all = 0, single = 0;
	for(int i = 0; i < geo->numTriangles && all < 300; i++){
		if(geo->triangles[i].matId != material)
			continue;
		const uint16 *a = geo->triangles[i].v;
		CVector a0(verts[a[0]]), an = CrossProduct(CVector(verts[a[1]]) - a0, CVector(verts[a[2]]) - a0);
		CVector am = (a0 + CVector(verts[a[1]]) + CVector(verts[a[2]])) * (1.0f/3.0f);
		float size = an.Magnitude();
		if(size < 0.0001f)
			continue;
		an *= 1.0f/size;
		float reach = Sqrt(size)*1.2f + 0.3f;
		bool back = false;
		for(int j = 0; j < geo->numTriangles && !back; j++){
			if(geo->triangles[j].matId != material)
				continue;
			const uint16 *b = geo->triangles[j].v;
			CVector b0(verts[b[0]]), bn = CrossProduct(CVector(verts[b[1]]) - b0, CVector(verts[b[2]]) - b0);
			CVector d = (b0 + CVector(verts[b[1]]) + CVector(verts[b[2]])) * (1.0f/3.0f) - am;
			back = DotProduct(an, bn) < -0.95f*bn.Magnitude() && Abs(DotProduct(d, an)) < 0.12f && d.MagnitudeSqr() < SQR(reach);
		}
		all++;
		if(!back)
			single++;
	}
	return single*4 > all;
}

static void
GiveWireABack(RpGeometry *geometry)
{
	rw::Geometry *geo = geometry;
	rw::MeshHeader *old = geo->meshHeader;
	if(geo->flags & rw::Geometry::NATIVE || old == nil || geo->numMorphTargets < 1 || geo->morphTargets[0].vertices == nil)
		return;
	bool strips = old->flags == rw::MeshHeader::TRISTRIP;
	bool twice[64];
	uint32 total = 0;
	bool any = false;
	if(old->numMeshes > ARRAY_SIZE(twice))
		return;
	rw::Mesh *from = old->getMeshes();
	for(int i = 0; i < old->numMeshes; i++){
		twice[i] = from[i].numIndices >= 3 && from[i].material && IsWire(from[i].material) &&
			IsOneSided(geo, geo->matList.findIndex(from[i].material));
		any = any || twice[i];
		total += from[i].numIndices;
		if(twice[i])
			total += from[i].numIndices + (strips ? 3 : 0);
	}
	if(!any)
		return;
	geo->meshHeader = nil;
	rw::MeshHeader *header = geo->allocateMeshes(old->numMeshes, total, 0);
	header->flags = old->flags;
	rw::Mesh *to = header->getMeshes();
	uint16 *next = to[0].indices;
	total = 0;
	for(int i = 0; i < old->numMeshes; i++){
		const uint16 *src = from[i].indices;
		uint32 n = from[i].numIndices, num = n;
		to[i].material = from[i].material;
		to[i].indices = next;
		memcpy(next, src, n*sizeof(uint16));
		if(twice[i] && strips){
			// joined on, from an odd place, so it winds the other way
			next[num++] = src[n-1];
			next[num++] = src[0];
			if((num & 1) == 0)
				next[num++] = src[0];
			memcpy(&next[num], src, n*sizeof(uint16));
			num += n;
		}else if(twice[i])
			for(uint32 j = 0; j + 2 < n; j += 3){
				next[num++] = src[j];
				next[num++] = src[j+2];
				next[num++] = src[j+1];
			}
		to[i].numIndices = num;
		next += num;
		total += num;
	}
	header->totalIndices = total;
	RwFree(old);
}

// The pavement before the houses at -1116 -697 in Little Haiti: in the game's own model all
// its corners sit on one point of the texture, so 25 m of it are one flat colour.
static void
FixPavement(RpGeometry *geometry)
{
	rw::Geometry *geo = geometry;
	if(geo->flags & rw::Geometry::NATIVE || geo->numMorphTargets < 1 || geo->morphTargets[0].vertices == nil || geo->numTexCoordSets < 1)
		return;
	rw::V3d *verts = geo->morphTargets[0].vertices;
	rw::TexCoords *uv = geo->texCoords[0];
	int first = -1;
	// somebody may have a repaired model
	for(int pass = 0; pass < 2; pass++)
		for(int i = 0; i < geo->numTriangles; i++){
			rw::Material *mat = geo->matList.materials[geo->triangles[i].matId];
			if(mat->texture == nil || strcasecmp(mat->texture->name, "paveb256") != 0)
				continue;
			for(int k = 0; k < 3; k++){
				int v = geo->triangles[i].v[k];
				if(first == -1)
					first = v;
				if(pass == 0){
					if(Abs(uv[v].u - uv[first].u) > 0.01f || Abs(uv[v].v - uv[first].v) > 0.01f)
						return;
				}else{
					// 5 m a tile like the pavements around. The first tenth of the texture is a
					// kerb, the 2 m from the street side to the wall stay clear of that.
					uv[v].u = 0.95f - (verts[v].x*0.141f - verts[v].y*0.990f + 7.22f)*0.2f;
					uv[v].v = (verts[v].x*0.990f + verts[v].y*0.141f)*0.2f;
				}
			}
		}
}
#endif

void
CSimpleModelInfo::SetAtomic(int n, RpAtomic *atomic)
{
#ifdef LIBRW
	if(gBackfaceCulling)
		GiveWireABack(RpAtomicGetGeometry(atomic));
	if(strcasecmp(m_name, "miamiland180") == 0)
		FixPavement(RpAtomicGetGeometry(atomic));
#endif
	AddTexDictionaryRef();
	m_atomics[n] = atomic;
	if(GetAnimFileIndex() != -1)
		CAnimManager::AddAnimBlockRef(GetAnimFileIndex());
	RpGeometry *geo = RpAtomicGetGeometry(atomic);
	if(m_ignoreLight)
		RpGeometrySetFlags(geo, RpGeometryGetFlags(geo) & ~rpGEOMETRYLIGHT);
	if(RpGeometryGetFlags(geo) & rpGEOMETRYNORMALS &&
	   RpGeometryGetNumTriangles(geo) > 200)
		debug("%s has %d polys\n", m_name, RpGeometryGetNumTriangles(geo));

#ifdef EXTENDED_PIPELINES
	if(m_wetRoadReflection)
		CustomPipes::AttachGlossPipe(atomic);
	else
		CustomPipes::AttachWorldPipe(atomic);
#endif
}

void
CSimpleModelInfo::SetLodDistances(float *dist)
{
	float k = dist[0] <= 100.0f ? 2.0f : 1.0f; // small objects only
	m_lodDistances[0] = dist[0] * k;
	m_lodDistances[1] = dist[1] * k;
	m_lodDistances[2] = dist[2] * k;
}

void
CSimpleModelInfo::IncreaseAlpha(void)
{
	if(m_alpha >= 0xEF)
		m_alpha = 0xFF;
	else
		m_alpha += 0x10;
}

float
CSimpleModelInfo::GetLodDistance(int i)
{
	return m_lodDistances[i] * TheCamera.LODDistMultiplier;
}

float
CSimpleModelInfo::GetNearDistance(void)
{
	return m_lodDistances[2] * TheCamera.LODDistMultiplier;
}

float
CSimpleModelInfo::GetLargestLodDistance(void)
{
	float d;
	if(m_firstDamaged == 0 || m_isDamaged)
		d = m_lodDistances[m_numAtomics-1];
	else
		d = m_lodDistances[m_firstDamaged-1];
	return d * TheCamera.LODDistMultiplier;
}

RpAtomic*
CSimpleModelInfo::GetAtomicFromDistance(float dist)
{
	int i;
	i = 0;
	if(m_isDamaged)
		i = m_firstDamaged;
	for(; i < m_numAtomics; i++)
		if(dist < m_lodDistances[i] * TheCamera.LODDistMultiplier)
			return m_atomics[i];
	return nil;
}

RpAtomic*
CSimpleModelInfo::GetFirstAtomicFromDistance(float dist)
{
	if(dist < m_lodDistances[0] * TheCamera.LODDistMultiplier)
		return m_atomics[0];
	return nil;
}

void
CSimpleModelInfo::FindRelatedModel(int32 minID, int32 maxID)
{
	int i;
	CBaseModelInfo *mi;
	for(i = minID; i <= maxID; i++){
		mi = CModelInfo::GetModelInfo(i);
		if(mi && mi != this &&
		   !CGeneral::faststrcmp(GetModelName()+3, mi->GetModelName()+3)){
			assert(mi->IsSimple());
			this->SetRelatedModel((CSimpleModelInfo*)mi);
			return;
		}
	}
}

#define NEAR_DRAW_DIST 0.0f	// 100.0f in liberty city

void
CSimpleModelInfo::SetupBigBuilding(int32 minID, int32 maxID)
{
	CSimpleModelInfo *related;
	if(m_lodDistances[0] > LOD_DISTANCE && GetRelatedModel() == nil){
		m_isBigBuilding = 1;
		FindRelatedModel(minID, maxID);
		related = GetRelatedModel();
		if(related){
			m_lodDistances[2] = related->GetLargestLodDistance()/TheCamera.LODDistMultiplier;
			if(m_drawLast){
				m_drawLast = false;
				debug("%s was draw last\n", GetModelName());
			}
		}else
			m_lodDistances[2] = NEAR_DRAW_DIST;
	}
}
