// New, not in the game: see Drawing.h.
#include "Mods/Drawing.h"
#include "Game/CBridge.h"
#include "Game/Camera.h"
#include "Game/PacManTEWindow.h"
#include "Mods/ModFolder.h"
#include "NamcoWorks/System/Importers/Font.h"
#include "NamcoWorks/System/Importers/ImageImporter.h"
#include "NamcoWorks/System/Importers/Momonga.h"
#include "NamcoWorks/System/Rendering/Renderer.h"
#include "NamcoWorks/System/Text/TextRenderer.h"
#include <cmath>
#include <cstring>
#include <map>

using NamcoWorks::System::Importers::Font;
using NamcoWorks::System::Importers::ImageData;
using NamcoWorks::System::Importers::Momonga::MomongaSprite;
using NamcoWorks::System::Rendering::Renderer;
using NamcoWorks::System::Rendering::VertexFormat;
using NamcoWorks::System::Text::TextRenderer;
using NamcoWorksApi::Types::Color;
using NamcoWorksApi::Types::String;
using NamcoWorksApi::Types::nwRectT;

// a player's own picture, in the upper left part of a texture whose sides are powers of two
struct OwnPicture
{
    ImageData *m_pImage;    // null for one that could not be read
    int m_nWidth;
    int m_nHeight;
};

static std::map<std::string, OwnPicture> s_OwnPictures;

// the middle of a cell for a whole number
void Drawing::GetPlace(float x, float y, const Style &style, float &screenX, float &screenY)
{
    const CBridge *bridge = CBridge::GetInstance();
    int cameraX = 0, cameraY = 0;
    if (!style.m_bInView)
        Camera::GetOffset(cameraX, cameraY);
    float size = (float)bridge->m_nTileSize;
    screenX = (float)(bridge->m_nMazeX - cameraX) + (x - 0.5f) * size;
    screenY = (float)(bridge->m_nMazeY - cameraY) + (y - 0.5f) * size;
}

void Drawing::DrawText(const char *text, float x, float y, const Style &style)
{
    Font *font = PacManTEWindow::GetInstance()->GetPooledResourceFont(style.m_bSmall ? ResourcesPool::FONT_SMALL : ResourcesPool::FONT_LARGE);
    if (font == nullptr)
        return;
    enum { CENTERED = 0x20002 };
    float screenX, screenY;
    GetPlace(x, y, style, screenX, screenY);
    int size = CBridge::GetInstance()->m_nTileSize;
    TextRenderer writer(font, 0x7fffffff, 1.0f, 1.0f, 1.0f, 1.0f);
    writer.m_Color = Color((int)style.m_uColor);
    int width = size * Camera::COLUMNS * 2;
    int height = size * 4;
    writer.DrawString(String(text), nwRectT<int>((int)screenX - width / 2, (int)screenY - height / 2, width, height), CENTERED, nullptr);
}

void Drawing::DrawBox(float x, float y, float width, float height, const Style &style)
{
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    float left, top, right, bottom;
    GetPlace(x - 0.5f, y - 0.5f, style, left, top);
    GetPlace(x - 0.5f + width, y - 0.5f + height, style, right, bottom);
    renderer->PushColor();
    renderer->SetColor(Color((int)style.m_uColor));
    int pixelsWide = (int)std::lround(right) - (int)std::lround(left);
    int pixelsHigh = (int)std::lround(bottom) - (int)std::lround(top);
    if (0.0f < width && 0.0f < height)      // small ones are still seen
        renderer->FillRect((int)std::lround(left), (int)std::lround(top), pixelsWide < 1 ? 1 : pixelsWide, pixelsHigh < 1 ? 1 : pixelsHigh);
    renderer->PopColor();
}

// from the folder "pictures", when it is asked for the first time
static const OwnPicture &GetOwnPicture(const std::string &name)
{
    auto known = s_OwnPictures.find(name);
    if (known != s_OwnPictures.end())
        return known->second;
    OwnPicture &picture = s_OwnPictures[name];
    picture = { nullptr, 0, 0 };
    enum { LARGEST = 2048 };
    std::string data;
    unsigned char *pixels = nullptr;
    unsigned int width = 0, height = 0, bytes = 0;
    bool alpha = false;
    if (!ModFolder::ReadOwnFile("pictures", name, data) || data.size() < 8 || !IsFilePNG((unsigned char *)&data[0]) ||
        !DecompressPNG((unsigned char *)&data[0], (unsigned int)data.size(), &pixels, &bytes, &width, &height, &alpha))
        return picture;
    if (0 < width && width <= LARGEST && 0 < height && height <= LARGEST) {
        int textureWidth = ImageData::NormalizeImageDimension((int)width);
        int textureHeight = ImageData::NormalizeImageDimension((int)height);
        ImageData *image = new ImageData(textureWidth, textureHeight, Color(0));
        image->m_nTextureWidth = textureWidth;
        image->m_nTextureHeight = textureHeight;
        image->m_bAutoMipmaps = false;
        image->m_nMinFiltering = 1;     // smooth
        delete[] image->m_pPixels;
        image->m_pPixels = new unsigned char[(size_t)textureWidth * (size_t)textureHeight * 4]();
        for (unsigned int row = 0; row < height; row++)     // from the bottom up, both of them
            memcpy(image->m_pPixels + ((size_t)textureHeight - height + row) * (size_t)textureWidth * 4, pixels + (size_t)row * width * 4, (size_t)width * 4);
        Renderer::m_pKernelModuleInst->CreateTexture(image);
        picture = { image, (int)width, (int)height };
    }
    delete[] pixels;
    return picture;
}

static bool DrawOwnPicture(const char *name, float x, float y, const Drawing::Style &style)
{
    const OwnPicture &picture = GetOwnPicture(name);
    if (picture.m_pImage == nullptr)
        return false;
    Renderer *renderer = Renderer::m_pKernelModuleInst;
    float size = (float)CBridge::GetInstance()->m_nTileSize;
    float width = 0.0f < style.m_fSize ? style.m_fSize * size : (float)picture.m_nWidth;
    float height = width * (float)picture.m_nHeight / (float)picture.m_nWidth;
    float angle = style.m_fAngle * 6.2831853f / 360.0f;
    VertexFormat::VT_V2FC4BT2F corners[4];
    for (int i = 0; i < 4; i++) {
        float across = i % 2 == 0 ? -0.5f : 0.5f;
        float down = i < 2 ? -0.5f : 0.5f;
        float cornerX = across * width;
        float cornerY = down * height;
        corners[i].x = x + cornerX * std::cos(angle) - cornerY * std::sin(angle);
        corners[i].y = y + cornerX * std::sin(angle) + cornerY * std::cos(angle);
        corners[i].u = (across + 0.5f) * (float)picture.m_nWidth / (float)picture.m_pImage->m_nTextureWidth;
        corners[i].v = 1.0f - (down + 0.5f) * (float)picture.m_nHeight / (float)picture.m_pImage->m_nTextureHeight;
        corners[i].color[0] = (unsigned char)(style.m_uColor >> 16);
        corners[i].color[1] = (unsigned char)(style.m_uColor >> 8);
        corners[i].color[2] = (unsigned char)style.m_uColor;
        corners[i].color[3] = (unsigned char)(style.m_uColor >> 24);
    }
    unsigned short indices[6] = { 0, 2, 1, 2, 3, 1 };
    const int unit = 0;
    renderer->SetTexture(unit, picture.m_pImage);
    renderer->SetRasterPrimitivesType(NamcoWorks::System::Rendering::PRIMITIVE_TRIANGLES);
    int cornerCount = 4;
    int indexCount = 6;
    renderer->UploadRasterPoints(corners, cornerCount, indices, indexCount);
    return true;
}

bool Drawing::DrawPicture(const char *name, float x, float y, const Style &style)
{
    float screenX, screenY;
    GetPlace(x, y, style, screenX, screenY);
    if (strchr(name, '.') != nullptr)
        return DrawOwnPicture(name, screenX, screenY, style);
    CBridge *bridge = CBridge::GetInstance();
    for (MomongaSprite *sprite : { bridge->m_pObjects, bridge->m_pFruits, bridge->m_pPellets }) {
        int frame = sprite->GetFrameByName(name);
        if (frame < 0)
            continue;
        Renderer *renderer = Renderer::m_pKernelModuleInst;
        renderer->PushColor();
        renderer->SetColor(Color((int)style.m_uColor));
        int width = sprite->GetFrameWidth(frame);
        int height = sprite->GetFrameHeight(frame);
        if (0.0f < style.m_fSize && 0 < width) {
            float scale = style.m_fSize * (float)bridge->m_nTileSize / (float)width;
            // its place is that of its middle, which is not scaled with it
            int x = (int)(screenX + (float)sprite->GetFramePosX(frame) * (1.0f - scale));
            int y = (int)(screenY + (float)sprite->GetFramePosY(frame) * (1.0f - scale));
            sprite->PaintFrame(frame, x, y, (int)((float)width * scale), (int)((float)height * scale), 0, 0, width, height, 0);
        } else {
            sprite->PaintFrame(frame, (int)screenX, (int)screenY, 0);
        }
        renderer->PopColor();
        return true;
    }
    return false;
}

std::vector<std::string> Drawing::GetPictureNames()
{
    CBridge *bridge = CBridge::GetInstance();
    std::vector<std::string> names;
    for (MomongaSprite *sprite : { bridge->m_pObjects, bridge->m_pFruits, bridge->m_pPellets }) {
        for (int i = 0; i < sprite->m_nFrames; i++) {
            if (sprite->m_ppFrameNames != nullptr && sprite->m_ppFrameNames[i] != nullptr)
                names.push_back(sprite->m_ppFrameNames[i]);
        }
    }
    return names;
}

void Drawing::Forget()
{
    for (auto &item : s_OwnPictures) {
        if (item.second.m_pImage != nullptr && Renderer::m_pKernelModuleInst != nullptr)
            Renderer::m_pKernelModuleInst->DestroyTexture(item.second.m_pImage);
        delete item.second.m_pImage;
    }
    s_OwnPictures.clear();
}
