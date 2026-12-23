#ifndef __GTA_CUTSCENESHADOW_H__
#define __GTA_CUTSCENESHADOW_H__
#include "ShadowCamera.h"

// Real-time ped shadows. Each one needs its own render targets, so they are made once and then handed from ped to ped.
#define PED_SHADOW_POOL_SIZE 24		// peds with a real-time shadow at once (slot 0 is the player), the rest get the simple one
#define PED_SHADOW_BLUR_PASSES 2	// softening filter, 0 = off

class CCutsceneShadow
{
public:
	enum
	{
		RASTER = 0,
		RESAMPLE,
		BLUR,
		GRADIENT,
	};

	CShadowCamera m_Camera;
	bool          m_bResample;
	CShadowCamera m_ResampleCamera;
	int32         m_nBlurPasses;
	CShadowCamera m_BlurCamera;
	bool          m_bGradient;
	CShadowCamera m_GradientCamera;
	
	union
	{
		RwObject *m_pObject;
		RpAtomic *m_pAtomic;
		RpClump  *m_pClump;
	};
	
	int32    m_nRwObjectType;
	RpLight *m_pLight;
	RwSphere m_BoundingSphere;
	RwSphere m_BaseSphere;
	
	CCutsceneShadow();
	~CCutsceneShadow();
	
	RwSphere GetBaseSphere()
	{
		return m_BaseSphere;
	}

	bool Create(RwObject *object, int32 rasterSize, bool resample, int32 blurPasses, bool gradient);
	bool SetObject(RwObject *object);	// reuse the render targets for another clump
	RwFrame *SetLightProperties(float angleY, float angleX, bool setLight);
	bool IsInitialized();
	void Destroy();
	RwRaster *Update();
	RwTexture *UpdateForCutscene();
	CShadowCamera *GetShadowCamera(int32 camType = RASTER);
	RwTexture *GetShadowRwTexture();
	void DrawBorderAroundTexture(RwRGBA  const& color);
};

namespace PedShadowPool
{
	CCutsceneShadow *Get(const void *owner, RwObject *object, bool isPlayer);	// nil if all are in use
	void Release(const void *owner);
	void Shutdown(void);	// must run before RenderWare is closed
}

#endif // __GTA_CUTSCENESHADOW_H__
