#pragma once

#include <citro3d.h>
#include <tex3ds.h>

#include "AnmManager.hpp"
#include "ZunGraphics.hpp"
#include <vector>
#include <memory>

#define FOG_TABLES 16

struct Vertex3DS
{
    f32 x, y, z, w;
    f32 u, v;
    u8 r,g,b,a;
};

static_assert(sizeof(Vertex3DS) == 28);
static_assert(offsetof(Vertex3DS, x) == 0);
static_assert(offsetof(Vertex3DS, u) == 16);
static_assert(offsetof(Vertex3DS, r) == 24);

struct fogLut
{
    C3D_FogLut table;
    f32 fogNear;
    f32 fogFar;
    f32 depthNear;
    f32 depthFar;
};

struct Texture3ds
{
    std::vector<u32> texels; // ARGB8888 Not using this rn
    C3D_Tex texObject;
    i32 width, height;
    PixelFormat format;
    PixelDataType type;
    std::vector<u8> data;
    inline ZunColor GetPixel(i32 x, i32 y);

    // Add a deconstructor to make sure that the vram allocation is removed
};

class GfxCitro3d : public ZunGraphics
{
  public:
    static ZunGraphics *Init();

    ~GfxCitro3d() override
    {
        Exit();
    }

    void Exit() override;

    RendererType GetType() override
    {
        return RENDERER_OPENGLES;
    }

    void SetFogRange(f32 nearPlane, f32 farPlane) override;
    void SetFogColor(ZunColor color) override;
    void SetColorOp(TextureOpComponent component, ColorOp op) override;
    void SetTextureFactor(ZunColor factor) override;
    void SetTransformMatrix(TransformMatrix type, const ZunMatrix &matrix) override;
    void SetTextureFilter() override;

    void GetViewport(ZunViewport &viewport) override;
    void SetViewport(const ZunViewport &viewport) override;

    void Enable(Capabilities cap) override;
    void Disable(Capabilities cap) override;

    void SetBlendMode(BlendMode srcMode, BlendMode dstMode) override;
    void SetDepthMask(bool enable) override;
    void SetDepthFunc(DepthFunc func) override;

    void SetTextureArg(TextureArg arg) override;

    void SetClearDepth(f32 depth) override;
    void SetClearColor(ZunColor color) override;
    void SetAlphaTestRef(u8 ref) override;
    void Clear(u32 clearBits) override;

    GfxTextureHandle CreateTexture() override;
    void BindTexture(GfxTextureHandle handle) override;
    void DeleteTexture(GfxTextureHandle handle) override;
    void SetTextureImage(u32 width, u32 height, PixelFormat fmt, PixelDataType type,
                         const void *data) override;
    void SetTextureSubImage(i32 xoffset, i32 yoffset, i32 width, i32 height,
                            const void *data) override;

    void ReadPixels(i32 x, i32 y, i32 width, i32 height, void *pixels) override;
    void DrawPrimitive(PrimitiveType type, i32 startVertex, i32 primitiveCount) override;
    void DrawPrimitiveUP(PrimitiveType type, i32 primitiveCount, const void *vertexData,
                         i32 vertexStride) override;
    void SetFullScreen(bool enable) override;

    void SwapBuffers() override;

  private:
    std::vector<std::unique_ptr<Texture3ds>> textures3ds;
    std::vector<u32> freeTextures3ds;

    Texture3ds *boundTexture3ds = nullptr;

    int uLoc_projection, uLoc_modelView, uLoc_textureMatrix, uLoc_viewMatrix, uLoc_isScreenSpace;

    DVLB_s* shader_dvlb;
    shaderProgram_s program;
    C3D_AttrInfo* attrInfo;
    C3D_TexEnv* env;

    u32 C3D_clearcolor = 0x00000000;
    f32 C3D_cleardepth = 0xFFFFFF;

    bool useTexCoord = false;
    bool useScreenSpace = false;
    bool useDiffuse = false;

    f32 depthNear3ds, depthFar3ds;
    i32 viewport3ds[4];

    fogLut fogLuts[FOG_TABLES];
    i32 fogTableAppliedIdx = -1;
    i32 fogLutIndex = 0;

    f32 fogNear = 0;
    f32 fogFar = 0;

    bool use3d = false;
    bool first_draw=true;

    void *vertexData;
    std::size_t vertexStride;
    void *texCoordData;
    std::size_t texCoordStride;
    void *diffuseData;
    std::size_t diffuseStride;

    Vertex3DS* vertexBuffer;
    C3D_BufInfo* vertexBufferInfo; 

    u32 vertexWriteOffset;

    C3D_Mtx modelMatrix;
    C3D_Mtx viewMatrix;
    C3D_Mtx textureMatrixMatrix;
    C3D_Mtx rotationMatrix;
    C3D_Mtx projectionMatrix;
    C3D_Mtx projectionMatrixLeft;
    C3D_Mtx projectionMatrixRight;

    f32 targetY = 0.0f;
    f32 targetX = 0.0f;
    f32 screenW = 0.0f;
    f32 screenH = 0.0f;
    f32 scalex = 0.5f;
    f32 scaley = 0.5f;

    GPU_TEVSRC TexSrc;
    GPU_COMBINEFUNC alphaFunc;
    GPU_COMBINEFUNC colorFunc;

    bool fullscreen = true;
    f32 screenOffset = 40.0f;
    f32 resY = 400.0f;

    C3D_RenderTarget* leftTarget;
    C3D_RenderTarget* rightTarget;

    std::size_t vertexCapacity;
    i32 vertexCount;
    void Flush()
    {
        if (g_AnmManager && g_AnmManager->spritesToDraw != 0)
        {
            g_AnmManager->Flush();
        }
    }
};
