#define WITHD3D
#ifdef RW_D3D9
// standard headers first: windows.h min/max macros break them
#include <chrono>
#include <future>
#include <vector>
#include <string>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <direct.h>
#endif
#include "common.h"

#ifdef EXTENDED_COLOURFILTER

#ifndef LIBRW
#error "Need librw for EXTENDED_COLOURFILTER"
#endif

#include "main.h"
#include "RwHelper.h"
#include "Camera.h"
#include "MBlur.h"
#include "postfx.h"

RwRaster *CPostFX::pFrontBuffer;
RwRaster *CPostFX::pBackBuffer;
bool CPostFX::bJustInitialised;
int CPostFX::EffectSwitch = POSTFX_NORMAL;
bool CPostFX::BlurOn = false;
bool CPostFX::MotionBlurOn = false;

static RwIm2DVertex Vertex[4];
static RwIm2DVertex Vertex2[4];
static RwImVertexIndex Index[6] = { 0, 1, 2, 0, 2, 3 };

#ifdef RW_D3D9
void *colourfilterVC_PS;
void *contrast_PS;
#endif
#ifdef RW_OPENGL
int32 u_blurcolor;
int32 u_contrastAdd;
int32 u_contrastMult;
rw::gl3::Shader *colourFilterVC;
rw::gl3::Shader *contrast;
#endif
#ifdef RW_WGPU
rw::wgpu::Im2DShader *colourFilterVC;
rw::wgpu::Im2DShader *contrast;

// WGSL ports of colourfilterVC.frag / contrast.frag. The backend prepends the
// im2d vertex stage and bindings (t0/s0 = TEXTURERASTER, u_params = user
// vec4s); unlike the GL versions there is no V flip — the wgpu backbuffer
// grab (rasterRenderFast) keeps the top-left origin.
static const char *colourfilterVC_wgsl = R"(
@fragment
fn fs_main(f : VsOut) -> @location(0) vec4<f32> {
	let blurcol = u_params.p[0];
	let a = blurcol.a;
	let doublec = clamp(blurcol * 2.0, vec4<f32>(0.0), vec4<f32>(1.0));
	let dst = textureSample(t0, s0, f.uv);
	var prev = dst;
	for(var i = 0; i < 5; i = i + 1){
		var tmp = dst * (1.0 - a) + prev * doublec * a;
		tmp = tmp + prev * blurcol;
		tmp = tmp + prev * blurcol;
		prev = clamp(tmp, vec4<f32>(0.0), vec4<f32>(1.0));
	}
	return vec4<f32>(prev.rgb, 1.0);
}
)";

static const char *contrast_wgsl = R"(
@fragment
fn fs_main(f : VsOut) -> @location(0) vec4<f32> {
	let dst = textureSample(t0, s0, f.uv);
	let mult = u_params.p[0].rgb;
	let add  = u_params.p[1].rgb;
	return vec4<f32>(dst.rgb * mult + add, 1.0);
}
)";
#endif

void
CPostFX::InitOnce(void)
{
#ifdef RW_OPENGL
	u_blurcolor = rw::gl3::registerUniform("u_blurcolor");
	u_contrastAdd = rw::gl3::registerUniform("u_contrastAdd");
	u_contrastMult = rw::gl3::registerUniform("u_contrastMult");
#endif
}

void
CPostFX::Open(RwCamera *cam)
{
	if(pFrontBuffer)
		Close();

	uint32 width  = Pow(2.0f, int32(log2(RwRasterGetWidth (RwCameraGetRaster(cam))))+1);
	uint32 height = Pow(2.0f, int32(log2(RwRasterGetHeight(RwCameraGetRaster(cam))))+1);
	uint32 depth  = RwRasterGetDepth(RwCameraGetRaster(cam));
	pFrontBuffer = RwRasterCreate(width, height, depth, rwRASTERTYPECAMERATEXTURE);
	pBackBuffer = RwRasterCreate(width, height, depth, rwRASTERTYPECAMERATEXTURE);
	bJustInitialised = true;

	float zero, xmax, ymax;

	if(RwRasterGetDepth(RwCameraGetRaster(cam)) == 16){
		zero = HALFPX;
		xmax = width + HALFPX;
		ymax = height + HALFPX;
	}else{
		zero = -HALFPX;
		xmax = width - HALFPX;
		ymax = height - HALFPX;
	}

	RwIm2DVertexSetScreenX(&Vertex[0], zero);
	RwIm2DVertexSetScreenY(&Vertex[0], zero);
	RwIm2DVertexSetScreenZ(&Vertex[0], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex[0], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex[0], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex[0], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex[0], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex[0], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex[1], zero);
	RwIm2DVertexSetScreenY(&Vertex[1], ymax);
	RwIm2DVertexSetScreenZ(&Vertex[1], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex[1], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex[1], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex[1], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex[1], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex[1], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex[2], xmax);
	RwIm2DVertexSetScreenY(&Vertex[2], ymax);
	RwIm2DVertexSetScreenZ(&Vertex[2], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex[2], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex[2], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex[2], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex[2], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex[2], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex[3], xmax);
	RwIm2DVertexSetScreenY(&Vertex[3], zero);
	RwIm2DVertexSetScreenZ(&Vertex[3], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex[3], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex[3], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex[3], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex[3], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex[3], 255, 255, 255, 255);


	RwIm2DVertexSetScreenX(&Vertex2[0], zero + 2.0f);
	RwIm2DVertexSetScreenY(&Vertex2[0], zero + 2.0f);
	RwIm2DVertexSetScreenZ(&Vertex2[0], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex2[0], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex2[0], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex2[0], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex2[0], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex2[0], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex2[1], 2.0f);
	RwIm2DVertexSetScreenY(&Vertex2[1], ymax + 2.0f);
	RwIm2DVertexSetScreenZ(&Vertex2[1], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex2[1], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex2[1], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex2[1], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex2[1], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex2[1], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex2[2], xmax + 2.0f);
	RwIm2DVertexSetScreenY(&Vertex2[2], ymax + 2.0f);
	RwIm2DVertexSetScreenZ(&Vertex2[2], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex2[2], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex2[2], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex2[2], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex2[2], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex2[2], 255, 255, 255, 255);

	RwIm2DVertexSetScreenX(&Vertex2[3], xmax + 2.0f);
	RwIm2DVertexSetScreenY(&Vertex2[3], zero + 2.0f);
	RwIm2DVertexSetScreenZ(&Vertex2[3], RwIm2DGetNearScreenZ());
	RwIm2DVertexSetCameraZ(&Vertex2[3], RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetRecipCameraZ(&Vertex2[3], 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetU(&Vertex2[3], 1.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetV(&Vertex2[3], 0.0f, 1.0f/RwCameraGetNearClipPlane(cam));
	RwIm2DVertexSetIntRGBA(&Vertex2[3], 255, 255, 255, 255);


#ifdef RW_D3D9
#include "shaders/obj/colourfilterVC_PS.inc"
	colourfilterVC_PS = rw::d3d::createPixelShader(colourfilterVC_PS_cso);
#include "shaders/obj/contrastPS.inc"
	contrast_PS = rw::d3d::createPixelShader(contrastPS_cso);
#endif
#ifdef RW_OPENGL
	using namespace rw::gl3;

	{
#include "shaders/obj/im2d_vert.inc"
#include "shaders/obj/colourfilterVC_frag.inc"
	const char *vs[] = { shaderDecl, header_vert_src, im2d_vert_src, nil };
	const char *fs[] = { shaderDecl, header_frag_src, colourfilterVC_frag_src, nil };
	colourFilterVC = Shader::create(vs, fs);
	assert(colourFilterVC);
	}

	{
#include "shaders/obj/im2d_vert.inc"
#include "shaders/obj/contrast_frag.inc"
	const char *vs[] = { shaderDecl, header_vert_src, im2d_vert_src, nil };
	const char *fs[] = { shaderDecl, header_frag_src, contrast_frag_src, nil };
	contrast = Shader::create(vs, fs);
	assert(contrast);
	}

#endif
#ifdef RW_WGPU
	colourFilterVC = rw::wgpu::createIm2DShader(colourfilterVC_wgsl);
	assert(colourFilterVC);
	contrast = rw::wgpu::createIm2DShader(contrast_wgsl);
	assert(contrast);
#endif
}

void
CPostFX::Close(void)
{
	if(pFrontBuffer){
		RwRasterDestroy(pFrontBuffer);
		pFrontBuffer = nil;
	}
	if(pBackBuffer){
		RwRasterDestroy(pBackBuffer);
		pBackBuffer = nil;
	}
#ifdef RW_D3D9
	if(colourfilterVC_PS){
		rw::d3d::destroyPixelShader(colourfilterVC_PS);
		colourfilterVC_PS = nil;
	}
	if(contrast_PS){
		rw::d3d::destroyPixelShader(contrast_PS);
		contrast_PS = nil;
	}
#endif
#ifdef RW_OPENGL
	if(colourFilterVC){
		colourFilterVC->destroy();
		colourFilterVC = nil;
	}
	if(contrast){
		contrast->destroy();
		contrast = nil;
	}
#endif
#ifdef RW_WGPU
	if(colourFilterVC){
		rw::wgpu::destroyIm2DShader(colourFilterVC);
		colourFilterVC = nil;
	}
	if(contrast){
		rw::wgpu::destroyIm2DShader(contrast);
		contrast = nil;
	}
#endif
}

void
CPostFX::RenderOverlayBlur(RwCamera *cam, int32 r, int32 g, int32 b, int32 a)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pFrontBuffer);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

	RwIm2DVertexSetIntRGBA(&Vertex[0], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex[1], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex[2], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex[3], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex2[0], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex2[1], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex2[2], r*2, g*2, b*2, 30);
	RwIm2DVertexSetIntRGBA(&Vertex2[3], r*2, g*2, b*2, 30);

	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, BlurOn ? Vertex2 : Vertex, 4, Index, 6);


	RwIm2DVertexSetIntRGBA(&Vertex2[0], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex[0], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex2[1], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex[1], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex2[2], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex[2], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex2[3], r, g, b, a);
	RwIm2DVertexSetIntRGBA(&Vertex[3], r, g, b, a);

	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDONE);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDONE);

	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Vertex, 4, Index, 6);
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, BlurOn ? Vertex2 : Vertex, 4, Index, 6);
}

void
CPostFX::RenderOverlaySniper(RwCamera *cam, int32 r, int32 g, int32 b, int32 a)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pFrontBuffer);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);

	RwIm2DVertexSetIntRGBA(&Vertex[0], r, g, b, 80);
	RwIm2DVertexSetIntRGBA(&Vertex[1], r, g, b, 80);
	RwIm2DVertexSetIntRGBA(&Vertex[2], r, g, b, 80);
	RwIm2DVertexSetIntRGBA(&Vertex[3], r, g, b, 80);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Vertex, 4, Index, 6);
}

float CPostFX::Intensity = 1.0f;

void
CPostFX::RenderOverlayShader(RwCamera *cam, int32 r, int32 g, int32 b, int32 a)
{
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pBackBuffer);

	if(EffectSwitch == POSTFX_MOBILE){
		float mult[3], add[3];
		mult[0] = (r-64)/256.0f + 1.4f;
		mult[1] = (g-64)/256.0f + 1.4f;
		mult[2] = (b-64)/256.0f + 1.4f;
		add[0] = r/1536.f - 0.05f;
		add[1] = g/1536.f - 0.05f;
		add[2] = b/1536.f - 0.05f;
#ifdef RW_D3D9
		rw::d3d::d3ddevice->SetPixelShaderConstantF(10, mult, 1);
		rw::d3d::d3ddevice->SetPixelShaderConstantF(11, add, 1);

		rw::d3d::im2dOverridePS = contrast_PS;
#endif
#ifdef RW_OPENGL
		rw::gl3::im2dOverrideShader = contrast;
		contrast->use();
		glUniform3fv(contrast->uniformLocations[u_contrastMult], 1, mult);
		glUniform3fv(contrast->uniformLocations[u_contrastAdd], 1, add);
#endif
#ifdef RW_WGPU
		float params[8] = { mult[0], mult[1], mult[2], 0.0f,
		                    add[0], add[1], add[2], 0.0f };
		rw::wgpu::setIm2DShaderParams(contrast, params, sizeof(params));
		rw::wgpu::im2dOverrideShader = contrast;
#endif
	}else{
		float f = Intensity;
		float blurcolors[4];
		blurcolors[0] = r*f/255.0f;
		blurcolors[1] = g*f/255.0f;
		blurcolors[2] = b*f/255.0f;
		blurcolors[3] = 30/255.0f;
#ifdef RW_D3D9
		rw::d3d::d3ddevice->SetPixelShaderConstantF(10, blurcolors, 1);
		rw::d3d::im2dOverridePS = colourfilterVC_PS;
#endif
#ifdef RW_OPENGL
		rw::gl3::im2dOverrideShader = colourFilterVC;
		colourFilterVC->use();
		glUniform4fv(colourFilterVC->uniformLocations[u_blurcolor], 1, blurcolors);
#endif
#ifdef RW_WGPU
		rw::wgpu::setIm2DShaderParams(colourFilterVC, blurcolors, sizeof(blurcolors));
		rw::wgpu::im2dOverrideShader = colourFilterVC;
#endif
	}
	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Vertex, 4, Index, 6);
#ifdef RW_D3D9
	rw::d3d::im2dOverridePS = nil;
#endif
#ifdef RW_OPENGL
	rw::gl3::im2dOverrideShader = nil;
#endif
#ifdef RW_WGPU
	rw::wgpu::im2dOverrideShader = nil;
#endif
}

void
CPostFX::RenderMotionBlur(RwCamera *cam, uint32 blur)
{
	if(blur == 0)
		return;

	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, pFrontBuffer);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	RwIm2DVertexSetIntRGBA(&Vertex[0], 255, 255, 255, blur);
	RwIm2DVertexSetIntRGBA(&Vertex[1], 255, 255, 255, blur);
	RwIm2DVertexSetIntRGBA(&Vertex[2], 255, 255, 255, blur);
	RwIm2DVertexSetIntRGBA(&Vertex[3], 255, 255, 255, blur);

	RwIm2DRenderIndexedPrimitive(rwPRIMTYPETRILIST, Vertex, 4, Index, 6);
}

bool
CPostFX::NeedBackBuffer(void)
{
	// Current frame -- needed for non-blur effect
	switch(EffectSwitch){
	case POSTFX_OFF:
	case POSTFX_SIMPLE:
		// no actual rendering here
		return false;
	case POSTFX_NORMAL:
		if(MotionBlurOn)
			return false;
		else
			return true;
	case POSTFX_MOBILE:
		return true;
	}
	return false;
}

bool
CPostFX::NeedFrontBuffer(int32 type)
{
	// Last frame -- needed for motion blur
	if(CMBlur::Drunkness > 0.0f)
		return true;

	switch(EffectSwitch){
	case POSTFX_OFF:
	case POSTFX_SIMPLE:
		return false;
	case POSTFX_NORMAL:
		if(MotionBlurOn)
			return true;
		else
			return false;
	case POSTFX_MOBILE:
		return false;
	}
	return false;
}

void
CPostFX::GetBackBuffer(RwCamera *cam)
{
	RwRasterPushContext(pBackBuffer);
	RwRasterRenderFast(RwCameraGetRaster(cam), 0, 0);
	RwRasterPopContext();
}

void
CPostFX::Render(RwCamera *cam, uint32 red, uint32 green, uint32 blue, uint32 blur, int32 type, uint32 bluralpha)
{
	PUSH_RENDERGROUP("CPostFX::Render");

	if(pFrontBuffer == nil)
		Open(cam);
	assert(pFrontBuffer);
	assert(pBackBuffer);

	if(type == MOTION_BLUR_LIGHT_SCENE){
		SmoothColor(red, green, blue, blur);
		red = AvgRed;
		green = AvgGreen;
		blue = AvgBlue;
		blur = AvgAlpha;
	} else if(type == MOTION_BLUR_SNIPER){
		red = AvgRed;
		green = AvgGreen;
		blue = AvgBlue;
	}

	if(NeedBackBuffer())
		GetBackBuffer(cam);

	DefinedState();

	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERNEAREST);
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);

	switch(EffectSwitch){
	case POSTFX_OFF:
	case POSTFX_SIMPLE:
		if(type == MOTION_BLUR_SNIPER && !bJustInitialised)
			RenderOverlaySniper(cam, red, green, blue, blur);
		break;
	case POSTFX_NORMAL:
		if(MotionBlurOn){
			if(!bJustInitialised)
				RenderOverlayBlur(cam, red, green, blue, blur);
		}else{
			RenderOverlayShader(cam, red, green, blue, blur);
		}
		break;
	case POSTFX_MOBILE:
		RenderOverlayShader(cam, red, green, blue, blur);
		break;
	}

	if(!bJustInitialised)
		RenderMotionBlur(cam, 175.0f * CMBlur::Drunkness);

	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, nil);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);

	if(NeedFrontBuffer(type)){
		RwRasterPushContext(pFrontBuffer);
		RwRasterRenderFast(RwCameraGetRaster(cam), 0, 0);
		RwRasterPopContext();
		bJustInitialised = false;
	}else
		bJustInitialised = true;

	POP_RENDERGROUP();
}

int CPostFX::PrevRed[NUMAVERAGE], CPostFX::AvgRed;
int CPostFX::PrevGreen[NUMAVERAGE], CPostFX::AvgGreen;
int CPostFX::PrevBlue[NUMAVERAGE], CPostFX::AvgBlue;
int CPostFX::PrevAlpha[NUMAVERAGE], CPostFX::AvgAlpha;
int CPostFX::Next;
int CPostFX::NumValues;

// This is rather annoying...the blur color can flicker slightly
// which becomes very visible when amplified by the shader
void
CPostFX::SmoothColor(uint32 red, uint32 green, uint32 blue, uint32 alpha)
{
	PrevRed[Next] = red;
	PrevGreen[Next] = green;
	PrevBlue[Next] = blue;
	PrevAlpha[Next] = alpha;
	Next = (Next+1) % NUMAVERAGE;
	NumValues = Min(NumValues+1, NUMAVERAGE);

	AvgRed = 0;
	AvgGreen = 0;
	AvgBlue = 0;
	AvgAlpha = 0;
	for(int i = 0; i < NumValues; i++){
		AvgRed += PrevRed[i];
		AvgGreen += PrevGreen[i];
		AvgBlue += PrevBlue[i];
		AvgAlpha += PrevAlpha[i];
	}
	AvgRed /= NumValues;
	AvgGreen /= NumValues;
	AvgBlue /= NumValues;
	AvgAlpha /= NumValues;
}

#endif

// PrintScreen screenshot: saves a PNG to userfiles\screenshots, then shows the
// picture shrinking into a postcard which holds and flies off to the right.
#ifdef RW_D3D9

#include "main.h"
#include "FileMgr.h"
#include "Frontend.h"
#include "Sprite2d.h"
#include "RwHelper.h"
#include "src/lodepng/lodepng.h"

#define SHOT_SHRINK_MS 300.0f
#define SHOT_HOLD_MS 300.0f
#define SHOT_FLY_MS 450.0f
#define SHOT_CARD_HEIGHT 0.5f	// final card height, part of the screen height
#define SHOT_TILT_DEGREES 6.0f	// final lean to the left

// txd\screenshot_frame.png: width/height and where the picture goes in it
#define SHOT_CARD_ASPECT (1280.0f/964.0f)
#define SHOT_WIN_X 0.07367f
#define SHOT_WIN_Y 0.27404f
#define SHOT_WIN_W 0.85391f
#define SHOT_WIN_H 0.63813f

static bool shotRequested;
static bool shotStarted;
static bool shotFrameTried;
static RwRaster *shotPicture;	// the grabbed frame
static RwRaster *shotFrame;	// postcard around it
static std::chrono::steady_clock::time_point shotStart;
static std::vector<std::future<void>> shotWriters;

void
ScreenshotRequest(void)
{
	shotRequested = true;
}

static void
ScreenshotDropPicture(void)
{
	if(shotPicture){
		RwRasterDestroy(shotPicture);
		shotPicture = nil;
	}
}

// runs on its own thread, compressing a big picture takes a while
static void
ScreenshotWrite(std::vector<uint8> pixels, uint32 width, uint32 height, std::string path)
{
	uint8 *png = nil;
	size_t size = 0;
	if(lodepng_encode24(&png, &size, pixels.data(), width, height) == 0){
		FILE *file = std::fopen(path.c_str(), "wb");
		if(file){
			std::fwrite(png, 1, size, file);
			std::fclose(file);
		}
	}
	std::free(png);
}

static std::string
ScreenshotPath(void)
{
	std::string dir = CFileMgr::GetRootDirName();
	dir += "userfiles";
	_mkdir(dir.c_str());
	dir += "\\screenshots";
	_mkdir(dir.c_str());

	const auto now = std::chrono::system_clock::now();
	const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
	const int ms = (int)(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() % 1000);
	char date[32], name[64];
	std::strftime(date, sizeof(date), "%Y-%m-%d_%H-%M-%S", std::localtime(&seconds));
	sprintf(name, "\\screenshot_%s-%03d.png", date, ms);
	return dir + name;
}

static void
ScreenshotSave(IDirect3DSurface9 *surface, const D3DSURFACE_DESC &desc)
{
	IDirect3DDevice9 *device = rw::d3d::d3ddevice;
	IDirect3DSurface9 *memory = nil;
	if(FAILED(device->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &memory, nil)))
		return;

	D3DLOCKED_RECT locked;
	if(SUCCEEDED(device->GetRenderTargetData(surface, memory)) &&
	   SUCCEEDED(memory->LockRect(&locked, nil, D3DLOCK_READONLY))){
		std::vector<uint8> pixels(desc.Width * desc.Height * 3);
		uint8 *out = pixels.data();
		for(uint32 y = 0; y < desc.Height; y++){
			const uint8 *in = (const uint8*)locked.pBits + y * locked.Pitch;
			for(uint32 x = 0; x < desc.Width; x++, in += 4, out += 3){
				out[0] = in[2];
				out[1] = in[1];
				out[2] = in[0];
			}
		}
		memory->UnlockRect();

		// forget the writers that are done
		for(size_t i = 0; i < shotWriters.size(); )
			if(shotWriters[i].wait_for(std::chrono::seconds(0)) == std::future_status::ready)
				shotWriters.erase(shotWriters.begin() + i);
			else
				i++;
		shotWriters.push_back(std::async(std::launch::async, ScreenshotWrite,
			std::move(pixels), (uint32)desc.Width, (uint32)desc.Height, ScreenshotPath()));
	}
	memory->Release();
}

// Copies the finished frame into a texture (this also resolves anti aliasing)
static void
ScreenshotGrab(void)
{
	IDirect3DDevice9 *device = rw::d3d::d3ddevice;
	IDirect3DSurface9 *back = nil;
	if(FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)))
		return;
	D3DSURFACE_DESC desc;
	back->GetDesc(&desc);

	ScreenshotDropPicture();
	shotPicture = RwRasterCreate(desc.Width, desc.Height, 32, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT888);
	if(shotPicture){
		rw::d3d::D3dRaster *native = GETD3DRASTEREXT(shotPicture);
		IDirect3DSurface9 *surface = nil;
		((IDirect3DTexture9*)native->texture)->GetSurfaceLevel(0, &surface);
		if(surface && SUCCEEDED(device->StretchRect(back, nil, surface, nil, D3DTEXF_NONE))){
			D3DSURFACE_DESC copy;
			surface->GetDesc(&copy);
			ScreenshotSave(surface, copy);
			shotStarted = false;
#ifdef AUDIO_OAL
			ScreenshotShutterPlay(CFileMgr::GetRootDirName(), FrontEndMenuManager.m_PrefsSfxVolume / 127.0f);
#endif
		}else
			ScreenshotDropPicture();
		if(surface)
			surface->Release();
	}
	back->Release();
}

static void
ScreenshotLoadFrame(void)
{
	shotFrameTried = true;
	std::string path = CFileMgr::GetRootDirName();
	path += "txd\\screenshot_frame.png";
	FILE *file = std::fopen(path.c_str(), "rb");
	if(file == nil)
		return;
	std::fclose(file);

	rw::Image *image = rw::readPNG(path.c_str());
	if(image){
		shotFrame = rw::Raster::createFromImage(image);
		image->destroy();
	}
}

// draws rect turned counterclockwise by angle around the pivot
static void
ScreenshotQuad(RwRaster *raster, const CRect &rect, float u0, float v0, float u1, float v1,
	const CVector2D &pivot, float angle, const CRGBA &colour)
{
	static RwIm2DVertex vertices[4];
	CSprite2d::SetVertices(vertices, rect, colour, colour, colour, colour, u0, v0, u1, v0, u0, v1, u1, v1);

	const float s = Sin(angle), c = Cos(angle);
	const float xs[4] = { rect.left, rect.right, rect.right, rect.left };
	const float ys[4] = { rect.top, rect.top, rect.bottom, rect.bottom };
	for(int i = 0; i < 4; i++){
		const float dx = xs[i] - pivot.x;
		const float dy = ys[i] - pivot.y;
		RwIm2DVertexSetScreenX(&vertices[i], pivot.x + dx * c + dy * s);
		RwIm2DVertexSetScreenY(&vertices[i], pivot.y - dx * s + dy * c);
	}
	RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
	RwIm2DRenderPrimitive(rwPRIMTYPETRIFAN, vertices, 4);
}

static void
ScreenshotDraw(void)
{
	if(!shotStarted){
		shotStart = std::chrono::steady_clock::now();
		shotStarted = true;
	}
	const float ms = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - shotStart).count();
	if(ms >= SHOT_SHRINK_MS + SHOT_HOLD_MS + SHOT_FLY_MS){
		ScreenshotDropPicture();
		return;
	}
	if(!shotFrameTried)
		ScreenshotLoadFrame();

	const float width = (float)RwRasterGetWidth(RwCameraGetRaster(Scene.camera));
	const float height = (float)RwRasterGetHeight(RwCameraGetRaster(Scene.camera));

	// where the card and the picture end up, in the middle of the screen
	const float cardH = height * SHOT_CARD_HEIGHT;
	const float cardW = cardH * SHOT_CARD_ASPECT;
	const float winW = cardW * SHOT_WIN_W;
	const float winH = cardH * SHOT_WIN_H;
	const float winX = (width - cardW) * 0.5f + cardW * SHOT_WIN_X;
	const float winY = (height - cardH) * 0.5f + cardH * SHOT_WIN_Y;

	float t = Min(ms / SHOT_SHRINK_MS, 1.0f);
	t = t * t * (3.0f - 2.0f * t);

	// the picture starts as the full screen and shrinks into the window
	float x = winX * t;
	float y = winY * t;
	const float w = width + (winW - width) * t;
	const float h = height + (winH - height) * t;

	// and then flies out on the right side (the extra is for the tilted corner)
	float fly = Clamp((ms - SHOT_SHRINK_MS - SHOT_HOLD_MS) / SHOT_FLY_MS, 0.0f, 1.0f);
	x += (width - (width - cardW) * 0.5f + cardH * 0.2f) * fly * fly * fly;

	// trim the picture instead of squashing it when the screen is not 16:9
	float cropU = 0.0f, cropV = 0.0f;
	const float screenAspect = width / height;
	const float winAspect = winW / winH;
	if(screenAspect > winAspect)
		cropU = (1.0f - winAspect / screenAspect) * 0.5f * t;
	else
		cropV = (1.0f - screenAspect / winAspect) * 0.5f * t;

	DefinedState();
	RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void*)FALSE);
	RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void*)TRUE);
	RwRenderStateSet(rwRENDERSTATESRCBLEND, (void*)rwBLENDSRCALPHA);
	RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void*)rwBLENDINVSRCALPHA);
	RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void*)rwFILTERLINEAR);
	RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void*)rwTEXTUREADDRESSCLAMP);

	// the card is sized around the picture, so it closes in from the screen edges
	const float kx = w / SHOT_WIN_W;
	const float ky = h / SHOT_WIN_H;
	const float cardX = x - SHOT_WIN_X * kx;
	const float cardY = y - SHOT_WIN_Y * ky;
	// card and picture lean over together while shrinking
	const CVector2D pivot(cardX + kx * 0.5f, cardY + ky * 0.5f);
	const float angle = DEGTORAD(SHOT_TILT_DEGREES) * t;
	const CRGBA white(255, 255, 255, 255);
	if(shotFrame)
		ScreenshotQuad(shotFrame, CRect(cardX, cardY, cardX + kx, cardY + ky), 0.0f, 0.0f, 1.0f, 1.0f, pivot, angle, white);
	else{
		// frame file is missing: plain black border
		const float border = h * 0.025f;
		ScreenshotQuad(nil, CRect(x - border, y - border, x + w + border, y + h + border),
			0.0f, 0.0f, 1.0f, 1.0f, pivot, angle, CRGBA(0, 0, 0, 255));
	}
	ScreenshotQuad(shotPicture, CRect(x, y, x + w, y + h), cropU, cropV, 1.0f - cropU, 1.0f - cropV, pivot, angle, white);

	DefinedState();
}

// Call after the frame's last camera update and before it is shown
void
ScreenshotEndOfFrame(void)
{
	if(shotRequested){
		shotRequested = false;
		ScreenshotGrab();	// before the old card is drawn again
	}
	if(shotPicture && RwCameraBeginUpdate(Scene.camera)){
		ScreenshotDraw();
		RwCameraEndUpdate(Scene.camera);
	}
}

void
ScreenshotShutdown(void)
{
	shotWriters.clear();	// waits for files still being written
	ScreenshotDropPicture();
	if(shotFrame){
		RwRasterDestroy(shotFrame);
		shotFrame = nil;
	}
	shotFrameTried = false;
}

#else

void ScreenshotRequest(void) {}
void ScreenshotEndOfFrame(void) {}
void ScreenshotShutdown(void) {}

#endif
