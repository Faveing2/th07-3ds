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


static const SDL_PixelFormatEnum g_TextureFormatSDLMapping[6] = {SDL_PIXELFORMAT_UNKNOWN,  SDL_PIXELFORMAT_RGBA32,
                                                                 SDL_PIXELFORMAT_RGBA5551, SDL_PIXELFORMAT_RGB565,
                                                                 SDL_PIXELFORMAT_RGB24,    SDL_PIXELFORMAT_RGBA4444};

ZunGraphics *GfxCitro3d::Init(){
    GfxCitro3d *self = new GfxCitro3d;

    gfxInitDefault();

    consoleInit(GFX_BOTTOM, &bottomScreen);
    consoleSelect(&bottomScreen);

    printf("GfxCitro3d INIT\n");

    C3D_Init(0x150000);

    self->leftTarget = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA8, GPU_RB_DEPTH24_STENCIL8);
    C3D_RenderTargetSetOutput(self->leftTarget,GFX_TOP,GFX_LEFT,DISPLAY_TRANSFER_FLAGS);

    gfxSet3D(false);

    self->shader_dvlb = DVLB_ParseFile((u32*)ff_shbin, ff_shbin_size);
    shaderProgramInit(&self->program);
    shaderProgramSetVsh(&self->program, &self->shader_dvlb->DVLE[0]);
    C3D_BindProgram(&self->program);
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);

    self->uLoc_projection = shaderInstanceGetUniformLocation(self->program.vertexShader, "projection");
    self->uLoc_modelView = shaderInstanceGetUniformLocation(self->program.vertexShader, "modelMatrix");
    self->uLoc_textureMatrix = shaderInstanceGetUniformLocation(self->program.vertexShader, "textureMatrix");
    self->uLoc_viewMatrix = shaderInstanceGetUniformLocation(self->program.vertexShader, "viewMatrix");
    self->uLoc_isScreenSpace = shaderInstanceGetUniformLocation(self->program.vertexShader, "isScreenSpace");

    Mtx_Identity(&self->projectionMatrix);
    Mtx_Identity(&self->textureMatrixMatrix);
    Mtx_Identity(&self->modelMatrix);
    Mtx_Identity(&self->viewMatrix);


    self->attrInfo = C3D_GetAttrInfo();
    AttrInfo_Init(self->attrInfo);
    AttrInfo_AddLoader(self->attrInfo, POSITION_ATTRIBUTE_INDEX, GPU_FLOAT, 4); //v0 position
    AttrInfo_AddLoader(self->attrInfo, TEX_CORDS_ATTRIBUTE_INDEX, GPU_FLOAT, 2); //v1 texCords
    AttrInfo_AddLoader(self->attrInfo, DIFFUSE_ATTRIBUTE_INDEX, GPU_UNSIGNED_BYTE, 4); // diffuse

	self->env = C3D_GetTexEnv(0);
	C3D_TexEnvInit(self->env);

    //     // OpenGL GL_TEXTURE_ENV_MODE = GL_COMBINE
    // // Explicitly select the equivalent of source 0.
    // GPU_TEVSRC source1;

    // source1 = GPU_PRIMARY_COLOR;

    // // GL_SRC0_ALPHA = texture alpha
    // // GL_SRC1_ALPHA = constant or primary color alpha
    // C3D_TexEnvSrc(
    //     self->env,
    //     C3D_Alpha,
    //     GPU_TEXTURE0,
    //     source1,
    //     GPU_PRIMARY_COLOR
    // );

    // // GL_OPERAND0_ALPHA = GL_SRC_ALPHA
    // // GL_OPERAND1_ALPHA = GL_SRC_ALPHA
    // C3D_TexEnvOpAlpha(
    //     self->env,
    //     GPU_TEVOP_A_SRC_ALPHA,
    //     GPU_TEVOP_A_SRC_ALPHA,
    //     GPU_TEVOP_A_SRC_ALPHA
    // );

    // u8 alpha_test_ref = 4;
    // C3D_AlphaTest(true, GPU_GEQUAL, alpha_test_ref);

    // C3D_TexEnvFunc(self->env, C3D_Alpha, GPU_REPLACE);

    // // GL_SRC0_RGB = texture color
    // // GL_SRC1_RGB = constant or primary color
    // C3D_TexEnvSrc(
    //     self->env,
    //     C3D_RGB,
    //     GPU_TEXTURE0,
    //     source1,
    //     GPU_PRIMARY_COLOR
    // );

    // // GL_OPERAND0_RGB = GL_SRC_COLOR
    // // GL_OPERAND1_RGB = GL_SRC_COLOR
    // C3D_TexEnvOpRgb(
    //     self->env,
    //     GPU_TEVOP_RGB_SRC_COLOR,
    //     GPU_TEVOP_RGB_SRC_COLOR,
    //     GPU_TEVOP_RGB_SRC_COLOR
    // );

    // C3D_TexEnvFunc(self->env, C3D_RGB, GPU_REPLACE);

    C3D_CullFace(GPU_CULL_NONE);

    Mtx_Identity(&self->rotationMatrix);
    Mtx_RotateZ(
        &self->rotationMatrix,
        -M_PI / 2.0f,
        false
    );

    self->vertexBuffer = static_cast<Vertex3DS*>(linearAlloc(MAX_VERTICES * sizeof(Vertex3DS)));
    if(!self->vertexBuffer){
        // Switch this to a debug later
        //g_GameErrorContext.Fatal("Failed to allocate vertex buffer, exiting");
        printf("Vertex alloc failed");
        delete self;
        return NULL;
    }

    self->vertexBufferInfo = C3D_GetBufInfo();
	BufInfo_Init(self->vertexBufferInfo);
	BufInfo_Add(self->vertexBufferInfo, self->vertexBuffer, sizeof(Vertex3DS), 3, 0x210);

    C3D_SetBufInfo(self->vertexBufferInfo);
    C3D_SetAttrInfo(self->attrInfo);

	// C3D_TexEnvSrc(self->env, C3D_Both, GPU_TEXTURE0, GPU_CONSTANT, GPU_CONSTANT);
	// C3D_TexEnvFunc(self->env, C3D_Both, GPU_REPLACE);

    self->SetFullScreen(false);
    return self;
}

void GfxCitro3d::Exit(){

}

void GfxCitro3d::SetFullScreen(bool enable){
    if(enable){
        this->scalex = 0.625;
        this->scaley = 0.5f;
        this->fullscreen = true;
    }else{
        this->scalex = 0.5f;
        this->scaley = 0.5f;
        this->fullscreen = false;
        this->screenOffset = 40.0f;
    }
}

void GfxCitro3d::SetFogRange(f32 nearPlane, f32 farPlane){

}

void GfxCitro3d::SetColorOp(TextureOpComponent component, ColorOp op){
    const GPU_COMBINEFUNC opEnums[3] {GPU_MODULATE, GPU_ADD, GPU_REPLACE};

    switch(component){
        case COMPONENT_ALPHA:
            this->alphaFunc = opEnums[op];
        break;
        default:
            this->colorFunc = opEnums[op];
        break;
    }
}

void GfxCitro3d::SetFogColor(ZunColor color){

}

void GfxCitro3d::SetTextureFactor(ZunColor factor){
    // // The original code has this bit shifting code so i'll keep it in, I'm not exactly sure why the factor must be bitshifted.
    u8 tfactorColor[4] = {factor.bytes.r,factor.bytes.g,factor.bytes.b,factor.bytes.a};

    printf("Texture factor (%i,%i,%i,%i)\n", tfactorColor[0], tfactorColor[1], tfactorColor[2], tfactorColor[3]);

    u32 color;
    std::memcpy(&color, tfactorColor, sizeof(color));

    C3D_TexEnvColor(this->env, color);

    // We must specify that the texture state has been modified
    C3D_DirtyTexEnv(this->env);
}

void GfxCitro3d::SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix){

    C3D_Mtx tempMtx;

    // Matricies need to be transposed since ZunMatrix and C3D_Mtx are stored differently
    switch (type)
    {
    case MATRIX_MODEL:
        for (int i = 0; i < 4; i++)
        {
            this->modelMatrix.r[i].x = matrix.m[0][i];
            this->modelMatrix.r[i].y = matrix.m[1][i];
            this->modelMatrix.r[i].z = matrix.m[2][i];
            this->modelMatrix.r[i].w = matrix.m[3][i];
        }
        break;
    case MATRIX_VIEW:
        for (int i = 0; i < 4; i++)
        {
            this->viewMatrix.r[i].x = matrix.m[0][i];
            this->viewMatrix.r[i].y = matrix.m[1][i];
            this->viewMatrix.r[i].z = matrix.m[2][i];
            this->viewMatrix.r[i].w = matrix.m[3][i];
        }
        break;
    case MATRIX_PROJECTION:
        for (int i = 0; i < 4; i++)
        {
            // Using precalculated projection matrix
            tempMtx.r[i].x = matrix.m[0][i];
            tempMtx.r[i].y = matrix.m[1][i];
            tempMtx.r[i].z = matrix.m[2][i];
            tempMtx.r[i].w = matrix.m[3][i];
        }

        //Rotate the projection by 90 degrees
        Mtx_Multiply(
            &this->projectionMatrix,
            &this->rotationMatrix,
            &tempMtx
        );
        break;
    case MATRIX_TEXTURE:
        for (int i = 0; i < 4; i++)
        {
            this->textureMatrixMatrix.r[i].x = matrix.m[0][i];
            this->textureMatrixMatrix.r[i].y = matrix.m[1][i];
            this->textureMatrixMatrix.r[i].z = matrix.m[2][i];
            this->textureMatrixMatrix.r[i].w = matrix.m[3][i];
        }
        break;
    // case MATRIX_PROJECTION_LEFT:
    //     for (int i = 0; i < 4; i++)
    //     {
    //         // Using precalculated projection matrix
    //         tempMtx.r[i].x = matrix.m[0][i];
    //         tempMtx.r[i].y = matrix.m[1][i];
    //         tempMtx.r[i].z = matrix.m[2][i];
    //         tempMtx.r[i].w = matrix.m[3][i];

    //         //printf("(%f,%f,%f,%f)\n", this->projectionMatrixLeft.r[i].x, this->projectionMatrixLeft.r[i].y, this->projectionMatrixLeft.r[i].z, this->projectionMatrixLeft.r[i].w); 
    //     }

    //     //Rotate the projection by 90 degrees
    //     Mtx_Multiply(
    //         &this->projectionMatrixLeft,
    //         &this->rotationMatrix,
    //         &tempMtx
    //     );
    //     break;
    // case MATRIX_PROJECTION_RIGHT:
    //     for (int i = 0; i < 4; i++)
    //     {
    //         // Using precalculated projection matrix
    //         tempMtx.r[i].x = matrix.m[0][i];
    //         tempMtx.r[i].y = matrix.m[1][i];
    //         tempMtx.r[i].z = matrix.m[2][i];
    //         tempMtx.r[i].w = matrix.m[3][i];
    //     }

    //     //Rotate the projection by 90 degrees
    //     Mtx_Multiply(
    //         &this->projectionMatrixRight,
    //         &this->rotationMatrix,
    //         &tempMtx
    //     );
    //     break;
    }
}

void GfxCitro3d::SetTextureFilter(){

}

void GfxCitro3d::GetViewport(ZunViewport &viewport){
    viewport.x = this->viewport3ds[0];
    viewport.y = this->viewport3ds[1];
    viewport.width = this->viewport3ds[2];
    viewport.height = this->viewport3ds[3];
}

void GfxCitro3d::SetViewport(const ZunViewport &viewport){
    viewport3ds[0] = viewport.x;
    viewport3ds[1] = viewport.y;
    viewport3ds[2] = viewport.width;
    viewport3ds[3] = viewport.height;

    u32 x = viewport.x;
    u32 y = viewport.y;
    u32 width = viewport.width;
    u32 height = viewport.height;

    // const f32 scalex = 0.5f; //0.625f; (For full screen) // x scale
    // const f32 scaley = 0.5f;

    f32 screenX = 0;

    if(this->fullscreen){
        screenX = (f32)x * this->scalex;
    }else{
        screenX = this->screenOffset + (f32)x * this->scalex;
    }
    // const f32 screenX = (f32)x * this->scalex;
    const f32 screenY = (f32)y * this->scaley;
    const f32 screenW = (f32)width * this->scalex;
    const f32 screenH = (f32)height * this->scaley;

    this->targetX = screenY;
    this->targetY = this->resY - (screenX + screenW);
    this->screenH = screenH;
    this->screenW = screenW;
}

void GfxCitro3d::Enable(Capabilities cap){

}

void GfxCitro3d::Disable(Capabilities cap){

}

void GfxCitro3d::SetBlendMode(BlendMode srcMode, BlendMode dstMode){
    if (srcMode == BLEND_ALPHA){
        C3D_AlphaBlend(
            GPU_BLEND_ADD, GPU_BLEND_ADD, 
            GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA, 
            GPU_SRC_ALPHA, GPU_ONE_MINUS_SRC_ALPHA
        );
    }else{
        C3D_AlphaBlend(
            GPU_BLEND_ADD, GPU_BLEND_ADD, 
            GPU_SRC_ALPHA, GPU_ONE, 
            GPU_SRC_ALPHA, GPU_ONE
        );
    }
}

void GfxCitro3d::SetDepthMask(bool enable){

}

void GfxCitro3d::SetDepthFunc(DepthFunc func){
    switch (func)
    {
    case DEPTH_FUNC_LEQUAL:
        C3D_DepthTest(false, GPU_LEQUAL, GPU_WRITE_ALL);
        break;
    case DEPTH_FUNC_ALWAYS:
        C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_ALL);
        break;
    }
}

void GfxCitro3d::SetTextureArg(TextureArg arg){
    switch (arg)
    {
    case TEX_ARG_DIFFUSE:
        this->TexSrc = GPU_PRIMARY_COLOR;
        break;
    case TEX_ARG_TEXTURE:
        this->TexSrc = GPU_TEXTURE0;
        break;
    case TEX_ARG_TFACTOR:
        this->TexSrc = GPU_CONSTANT;
        break;
    default:
        break;
    }
}

void GfxCitro3d::SetClearDepth(f32 depth){

}

void GfxCitro3d::SetClearColor(ZunColor color){
    
}

void GfxCitro3d::SetAlphaTestRef(u8 ref){
    C3D_AlphaTest(true, GPU_GEQUAL, ref);
}

void GfxCitro3d::Clear(u32 clearBits){
    //printf("CLEAR\n");
    C3D_ClearBits mask = (C3D_ClearBits)0;

    if (clearBits & CLEAR_COLOR_BUFFER){
        mask = (C3D_ClearBits)(mask | C3D_CLEAR_COLOR);
    }
    if (clearBits & CLEAR_DEPTH_BUFFER)
        mask = (C3D_ClearBits)(mask | C3D_CLEAR_DEPTH);
    
    C3D_RenderTargetClear(this->leftTarget,(C3D_ClearBits)clearBits, this->C3D_clearcolor,this->C3D_cleardepth);
}

// GfxTextureHandle GfxCitro3d::CreateTexture(){
//     std::unique_ptr<Texture3ds> texture = std::unique_ptr<Texture3ds>(new Texture3ds());

//     u32 id;
//     if (!this->freeTextures3ds.empty())
//     {
//         id = this->freeTextures3ds.back();
//         this->freeTextures3ds.pop_back();
//         this->textures3ds[id] = std::move(texture);
//     }
//     else
//     {
//         id = this->textures3ds.size();
//         this->textures3ds.push_back(std::move(texture));
//     }

//     printf("Creating texture %i\n", id);

//     return {id};
// }

GfxTextureHandle GfxCitro3d::CreateTexture()
{
    if (this->textures3ds.empty())
        this->textures3ds.emplace_back(nullptr);

    std::unique_ptr<Texture3ds> texture =
        std::make_unique<Texture3ds>();

    u32 id;

    if (!this->freeTextures3ds.empty()) {
        id = this->freeTextures3ds.back();
        this->freeTextures3ds.pop_back();
        this->textures3ds[id] = std::move(texture);
    } else {
        id = static_cast<u32>(this->textures3ds.size());
        this->textures3ds.push_back(std::move(texture));
    }

    return GfxTextureHandle(id);
}

void GfxCitro3d::BindTexture(GfxTextureHandle handle){
    if (handle >= this->textures3ds.size())
        return;
    if (!this->textures3ds[handle.id])
        return;
    this->boundTexture3ds = this->textures3ds[handle.id].get();
    //C3D_TexBind(0, &this->boundTexture3ds->texObject);
}

void GfxCitro3d::DeleteTexture(GfxTextureHandle handle){
    if (handle.id >= textures3ds.size())
        return;
    if (!textures3ds[handle.id])
        return;
    C3D_TexDelete(&textures3ds[handle.id]->texObject);
    textures3ds[handle.id].reset();
    freeTextures3ds.push_back(handle.id);
}

inline GPU_TEXCOLOR Get3DSPixelFormat(PixelFormat fmt, PixelDataType type)
{
    switch (type)
    {
    case PIXEL_UNSIGNED_BYTE:
        if (fmt == PIXEL_RGB){
            return GPU_RGB8;
        }else{
            return GPU_RGBA8;
        }
    case PIXEL_UNSIGNED_SHORT_4_4_4_4:
        return GPU_RGBA4;
    case PIXEL_UNSIGNED_SHORT_5_5_5_1:
        return GPU_RGBA5551;
    case PIXEL_UNSIGNED_SHORT_5_6_5:
        return GPU_RGB565;
    }
}

static std::size_t BytesPerPixel(GPU_TEXCOLOR format)
{
    switch (format)
    {
        case GPU_RGB8:
            return 3;

        case GPU_RGBA8:
            return 4;

        case GPU_RGBA4:
        case GPU_RGBA5551:
        case GPU_RGB565:
            return 2;

        default:
            return 0;
    }
}

static unsigned MortonIndex8(unsigned x, unsigned y)
{
    return ((x & 1) << 0) |
           ((y & 1) << 1) |
           ((x & 2) << 1) |
           ((y & 2) << 2) |
           ((x & 4) << 2) |
           ((y & 4) << 3);
}

std::vector<u8> SwizzleTexture(const void* source,u32 width,u32 height,GPU_TEXCOLOR format){

    u32 paddedWidth;
    u32 paddedHeight;

    const std::size_t bytesPerPixel = BytesPerPixel(format);

    if (!source || bytesPerPixel == 0 || width == 0 || height == 0)
        return {};

    // Round each dimension up to the next multiple of 2.
    paddedWidth = BitCeil(width);
    paddedHeight = BitCeil(height);

    const u8* input = (const u8*)(source);

    std::vector<u8> output((std::size_t)(paddedWidth) * paddedHeight * bytesPerPixel,0);

    const u32 tilesAcross = paddedWidth / 8;

    for (u32 y = 0; y < height; ++y)
    {
        for (u32 x = 0; x < width; ++x)
        {
            const u32 tileX = x / 8;
            const u32 tileY = y / 8;

            const u32 localX = x % 8;
            const u32 localY = y % 8;

            const u32 tileIndex = tileY * tilesAcross + tileX;

            const u32 pixelIndex = tileIndex * 64 + MortonIndex8(localX, localY);

            const std::size_t sourceOffset = ((std::size_t)(y) * width + x) * bytesPerPixel;

            const std::size_t outputOffset = (std::size_t)(pixelIndex) * bytesPerPixel;

            // For some reason this pixel format is reversed?
            if (format == GPU_RGBA8){
                const u8* src = input + sourceOffset;
                u8* dst = output.data() + outputOffset;

                dst[0] = src[3];
                dst[1] = src[2];
                dst[2] = src[1];
                dst[3] = src[0];
            }else{
            std::memcpy(output.data() + outputOffset, input + sourceOffset, bytesPerPixel);
            }
        }
    }

    return output;
}

static SDL_PixelFormatEnum GetSDLSourceFormat(PixelFormat fmt,PixelDataType type){

    switch (type)
    {
    case PIXEL_UNSIGNED_BYTE:
        if (fmt == PIXEL_RGB){
            return SDL_PIXELFORMAT_RGB24;
        }else{
            return SDL_PIXELFORMAT_RGBA32;
        }
    case PIXEL_UNSIGNED_SHORT_4_4_4_4:
        return SDL_PIXELFORMAT_RGBA4444;
    case PIXEL_UNSIGNED_SHORT_5_5_5_1:
        return SDL_PIXELFORMAT_RGBA5551;
    case PIXEL_UNSIGNED_SHORT_5_6_5:
        return SDL_PIXELFORMAT_RGB565;
    default:
        return SDL_PIXELFORMAT_UNKNOWN;
    }
}

void GfxCitro3d::SetTextureImage(u32 width, u32 height, PixelFormat fmt, PixelDataType type, const void *data){
    u32 paddedwidth;
    u32 paddedheight;

    //printf("Uploading texture, \n");

    const void* source = data;
    std::vector<u8> converted;

    if(!data){
        return;
    }

    if (this->boundTexture3ds)
    {
        GPU_TEXCOLOR textureFormat = Get3DSPixelFormat(fmt, type);

        // Basically now I'm converting any pixel formats to RGBA8 so that it can be minmapped
        if(textureFormat != GPU_RGBA8 && textureFormat != GPU_RGB8){
            SDL_PixelFormatEnum sourceFormat = GetSDLSourceFormat(fmt, type);

            const int sourcePitch = width * SDL_BYTESPERPIXEL(sourceFormat);
            const int destinationPitch = width * SDL_BYTESPERPIXEL(SDL_PIXELFORMAT_RGBA32);

            converted.resize(static_cast<size_t>(destinationPitch) * height);

            SDL_ConvertPixels(width, height, sourceFormat, data, sourcePitch, SDL_PIXELFORMAT_RGBA32, converted.data(), destinationPitch);

            textureFormat = GPU_RGBA8;

            source = converted.data();
        }

        paddedwidth = BitCeil(width);
        paddedheight = BitCeil(height);

        this->boundTexture3ds->width = width;
        this->boundTexture3ds->height = height;
        this->boundTexture3ds->format = fmt;
        this->boundTexture3ds->type = type;

        std::vector<u8> swizzled = SwizzleTexture(
            source,
            width,
            height,
            textureFormat
        );

        //printf("Uploading texture\n");

        C3D_TexDelete(&this->boundTexture3ds->texObject);

        C3D_TexInit(&this->boundTexture3ds->texObject, paddedwidth, paddedheight, textureFormat);
        C3D_TexSetFilter(&this->boundTexture3ds->texObject, GPU_LINEAR, GPU_LINEAR);
        //C3D_TexSetWrap(&this->boundTexture3ds->texObject, GPU_REPEAT, GPU_REPEAT);

        C3D_TexUpload(&this->boundTexture3ds->texObject, swizzled.data());
        C3D_TexFlush(&this->boundTexture3ds->texObject);

        // C3D_TexInitMipmap(&this->boundTexture3ds->texObject, paddedwidth, paddedheight, textureFormat);
        // C3D_TexSetFilter(&this->boundTexture3ds->texObject, GPU_LINEAR, GPU_LINEAR);
        // C3D_TexSetFilterMipmap(&this->boundTexture3ds->texObject,GPU_LINEAR);
        // C3D_TexSetWrap(&this->boundTexture3ds->texObject, GPU_REPEAT, GPU_REPEAT);

        // C3D_TexUpload(&this->boundTexture3ds->texObject, swizzled.data());
        // C3D_TexGenerateMipmap(&this->boundTexture3ds->texObject, GPU_TEXFACE_2D);
        // C3D_TexFlush(&this->boundTexture3ds->texObject);
    }
}

void GfxCitro3d::SetTextureSubImage(i32 xoffset, i32 yoffset, i32 width, i32 height, const void *data){

}

void GfxCitro3d::ReadPixels(i32 x, i32 y, i32 width, i32 height, void *pixels){

}

void GfxCitro3d::DrawPrimitive(PrimitiveType type, i32 startVertex, i32 primitiveCount){
    printf("DRAW");
}

void GfxCitro3d::DrawPrimitiveUP(PrimitiveType type, i32 primitiveCount, const void *vertexData, i32 vertexStride){
    GPU_Primitive_t C3DPrim = GPU_TRIANGLES;
    this->useTexCoord = false;
    this->useScreenSpace = false;
    bool useRhw = false;
    i32 count = 0;

    if (type == PRIM_TRIANGLES)
    {
        count = primitiveCount * 3;
        C3DPrim = GPU_TRIANGLES;
    }
    else if (type == PRIM_TRIANGLE_STRIP)
    {
        count = primitiveCount + 2;
        C3DPrim = GPU_TRIANGLE_STRIP;
    }
    else if (type == PRIM_TRIANGLE_FAN)
    {
        count = primitiveCount + 2;
        C3DPrim = GPU_TRIANGLE_FAN;
    }

    C3D_TexBind(0, &this->boundTexture3ds->texObject);

    // C3D_DirtyTexEnv(this->env);
    switch(vertexStride){
        case sizeof(VertexTex1DiffuseXyzrhw):
            useRhw = true;
            this->useScreenSpace = true;
            memset(&projectionMatrix, 0, sizeof(projectionMatrix));
            Mtx_Identity(&this->projectionMatrix);
            Mtx_OrthoTilt(&this->projectionMatrix, this->viewport3ds[0], this->viewport3ds[0] + this->viewport3ds[2], this->viewport3ds[1] + this->viewport3ds[3], this->viewport3ds[1], 0.0f, 1.0f, true);
            this->useTexCoord = true;
            break;
        case sizeof(VertexTex1DiffuseXyz):
            useRhw = false;
            this->useScreenSpace = false;
            this->useTexCoord = true;
            break;
        case sizeof(VertexDiffuseXyzrhw):
            useRhw = true;
            this->useScreenSpace = true;
            memset(&projectionMatrix, 0, sizeof(projectionMatrix));
            Mtx_Identity(&this->projectionMatrix);
            Mtx_OrthoTilt(&this->projectionMatrix, this->viewport3ds[0], this->viewport3ds[0] + this->viewport3ds[2], this->viewport3ds[1] + this->viewport3ds[3], this->viewport3ds[1], 0.0f, 1.0f, true);            
            this->useTexCoord = false;
            break;
    }

    if(!this->useTexCoord){
        C3D_TexEnvSrc(this->env, C3D_Both, this->TexSrc, GPU_CONSTANT, GPU_CONSTANT);
        C3D_TexEnvFunc(this->env, C3D_Both, GPU_REPLACE);
    }else{
        C3D_TexEnvSrc(this->env, C3D_Both, GPU_TEXTURE0, this->TexSrc, GPU_CONSTANT);
        C3D_TexEnvFunc(this->env, C3D_RGB, this->colorFunc);
        C3D_TexEnvFunc(this->env, C3D_Alpha, this->alphaFunc);
    }

    C3D_DirtyTexEnv(this->env);

    if((this->vertexWriteOffset + count) >= MAX_VERTICES){
        //g_GameErrorContext.Log("Vertex buffer is full, skipping draw\n");
        return;
    }

    u32 firstVertex = this->vertexWriteOffset;

    const u8* base_pos = (const u8*)(vertexData);
    const u8* base_tex;
    const u8* base_diffuse;
    int position_values = 3;
    if(useRhw){
        position_values = 4;
        base_tex = (const u8*)(vertexData) + 4*sizeof(f32)+ 4;
        base_diffuse = (const u8*)(vertexData) + 4*sizeof(f32);
    }else{
        base_tex = (const u8*)(vertexData) + 3*sizeof(f32) + 4;
        base_diffuse = (const u8*)(vertexData) + 3*sizeof(f32);
    }

    for(int i = 0; i < count; i++){
        if(this->useTexCoord){
            const u8* vertex_pos = base_pos + i * vertexStride;
            std::memcpy(&this->vertexBuffer[firstVertex+i].x, vertex_pos, position_values*sizeof(f32));

            const u8* vertex_tex = base_tex + i * vertexStride;
            std::memcpy(&this->vertexBuffer[firstVertex+i].u, vertex_tex, 2*sizeof(f32));

            const u8* vertex_diffuse = base_diffuse + i * vertexStride;
            std::memcpy(&this->vertexBuffer[firstVertex+i].r, vertex_diffuse, 4*sizeof(u8));
        }else{
            const u8* vertex_pos = base_pos + i * vertexStride;
            std::memcpy(&this->vertexBuffer[firstVertex+i].x, vertex_pos, position_values*sizeof(f32));

            vertexBuffer[firstVertex+i].u = 0.0f;
            vertexBuffer[firstVertex+i].v = 0.0f;

            const u8* vertex_diffuse = base_diffuse + i * vertexStride;
            std::memcpy(&this->vertexBuffer[firstVertex+i].r, vertex_diffuse, 4*sizeof(u8));
        }
        //printf("(%f,%f,%f)\n", this->vertexBuffer[firstVertex+i].x,this->vertexBuffer[firstVertex+i].y,this->vertexBuffer[firstVertex+i].z);
    }

    this->vertexWriteOffset += count;

    C3D_FrameDrawOn(this->leftTarget);  
    C3D_SetViewport(this->targetX,this->targetY,this->screenH,this->screenW);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,this->uLoc_projection,&this->projectionMatrix);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,this->uLoc_modelView,&this->modelMatrix);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,this->uLoc_viewMatrix,&this->viewMatrix);
    C3D_FVUnifMtx4x4(GPU_VERTEX_SHADER,this->uLoc_textureMatrix,&this->textureMatrixMatrix);
    C3D_BoolUnifSet(GPU_VERTEX_SHADER,this->uLoc_isScreenSpace,this->useScreenSpace);
    C3D_DrawArrays(C3DPrim, firstVertex, count);
}

void GfxCitro3d::SwapBuffers(){
    //printf("SWAP\n");
    //printf("buf usage %f\n",(float)this->vertexWriteOffset/MAX_VERTICES);
    C3D_FrameEnd(0);

    float slider = osGet3DSliderState();

    // if(slider > 0.0f){
    //     this->Enable3d(true);
    // }else{
    //     this->Enable3d(false);
    // }

    // game engine is not calling clear between every frame so I must manually clear the previous frame
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
    C3D_RenderTargetClear(
        this->leftTarget,
        C3D_CLEAR_ALL,
        0x000000FF, // background color
        0
    );

    this->first_draw = false;
    this->vertexWriteOffset = 0;
}