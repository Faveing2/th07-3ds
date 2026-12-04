#include <3ds.h>
#include <citro3d.h>
#include <citro2d.h>
#include <tex3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include "GfxCitro3d.hpp"
#include "GameWindow.hpp"
#include "Supervisor.hpp"
#include "utils.hpp"
#include <vector>
#include <algorithm>

// Compiled vertex shader
#include "ff_shbin.h"

// Amnmanage has a vertex buffer of 98304 so I'm copying that (I guess strickly there could be more than this since sometimes the backend draw calll is used, however in practice I never see the vertex buffer fill up)
#define MAX_VERTICES 98304

static PrintConsole bottomScreen;

#define POSITION_ATTRIBUTE_INDEX 0
#define TEX_CORDS_ATTRIBUTE_INDEX 1
#define DIFFUSE_ATTRIBUTE_INDEX 2

#define DISPLAY_TRANSFER_FLAGS \
	(GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | \
	GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB8) | \
	GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

ZunGraphics *GfxCitro3d::Init(){
    GfxCitro3d *self = new GfxCitro3d;

    return self;
}

void GfxCitro3d::Exit(){

}

void GfxCitro3d::SetFogRange(f32 nearPlane, f32 farPlane){

}

void GfxCitro3d::SetColorOp(TextureOpComponent component, ColorOp op){

}

void GfxCitro3d::SetFogColor(ZunColor color){

}

void GfxCitro3d::SetTextureFactor(ZunColor factor){

}

void GfxCitro3d::SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix){

}

void GfxCitro3d::SetTextureFilter(){

}

void GfxCitro3d::GetViewport(ZunViewport &viewport){

}

void GfxCitro3d::SetViewport(const ZunViewport &viewport){

}

void GfxCitro3d::Enable(Capabilities cap){

}

void GfxCitro3d::Disable(Capabilities cap){

}

void GfxCitro3d::SetBlendMode(BlendMode srcMode, BlendMode dstMode){

}

void GfxCitro3d::SetDepthMask(bool enable){

}

void GfxCitro3d::SetDepthFunc(DepthFunc func){

}

void GfxCitro3d::SetTextureArg(TextureArg arg){

}

void GfxCitro3d::SetClearDepth(f32 depth){

}

void GfxCitro3d::SetClearColor(ZunColor color){
    
}

void GfxCitro3d::SetAlphaTestRef(u8 ref){

}

void GfxCitro3d::Clear(u32 clearBits){

}

GfxTextureHandle GfxCitro3d::CreateTexture(){
    return GfxTextureHandle(0);
}

void GfxCitro3d::BindTexture(GfxTextureHandle handle){

}

void GfxCitro3d::DeleteTexture(GfxTextureHandle handle){

}

void GfxCitro3d::SetTextureImage(u32 width, u32 height, PixelFormat fmt, PixelDataType type, const void *data){

}

void GfxCitro3d::SetTextureSubImage(i32 xoffset, i32 yoffset, i32 width, i32 height, const void *data){

}

void GfxCitro3d::ReadPixels(i32 x, i32 y, i32 width, i32 height, void *pixels){

}

void GfxCitro3d::DrawPrimitive(PrimitiveType type, i32 startVertex, i32 primitiveCount){

}

void GfxCitro3d::DrawPrimitiveUP(PrimitiveType type, i32 primitiveCount, const void *vertexData, i32 vertexStride){

}

void GfxCitro3d::SwapBuffers(){

}