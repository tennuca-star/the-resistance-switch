// rml_backend.h — Integracao nativa da RmlUi 6.1 sobre o SDL_Renderer do motor.
//
// Arquitetura (v0.19.0 — Prova de Conceito HTML/CSS dentro do C++):
//  - RenderInterface sobre SDL_RenderGeometry (SDL 2.28+ no Switch, 2.30+ no host),
//    compartilhando o mesmo SDL_Renderer* g_ren sem quebrar nenhuma tela existente.
//  - Zero alocacoes por frame em RenderGeometry (buffer m_vtxScratch reutilizado).
//  - Suporte completo a transform (CSS translate/scale/rotate) + scissor clipping.
//  - Carregamento de texturas via stb_image (ja presente no motor — sem SDL2_image no Switch).
//  - Deteccao automatica de blend premultiplied (GPU no Switch) vs straight-alpha
//    (SDL_RENDERER_SOFTWARE no host com SDL_VIDEODRIVER=dummy) -> previews 100% fieis.
//  - Escala nativa em dp: 1280x720 (dp=1.0) no portatil e 1920x1080 (dp=1.5) no Dock!
#pragma once

#include <RmlUi/Core.h>
#include <SDL2/SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#ifndef STBI_INCLUDE_STB_IMAGE_H
#include "stb_image.h"
#endif

namespace rml_bridge {

class FileInterfaceRomfs final : public Rml::FileInterface {
public:
    explicit FileInterfaceRomfs(std::string prefix) : m_prefix(std::move(prefix)) {}

    void SetPrefix(std::string prefix) { m_prefix = std::move(prefix); }

    Rml::FileHandle Open(const Rml::String& path) override {
        std::string full = resolve(path);
        FILE* fp = std::fopen(full.c_str(), "rb");
        return reinterpret_cast<Rml::FileHandle>(fp);
    }

    void Close(Rml::FileHandle file) override {
        if (file) std::fclose(reinterpret_cast<FILE*>(file));
    }

    size_t Read(void* buffer, size_t size, Rml::FileHandle file) override {
        if (!file) return 0;
        return std::fread(buffer, 1, size, reinterpret_cast<FILE*>(file));
    }

    bool Seek(Rml::FileHandle file, long offset, int origin) override {
        if (!file) return false;
        return std::fseek(reinterpret_cast<FILE*>(file), offset, origin) == 0;
    }

    size_t Tell(Rml::FileHandle file) override {
        if (!file) return 0;
        long pos = std::ftell(reinterpret_cast<FILE*>(file));
        return pos < 0 ? 0 : size_t(pos);
    }

    size_t Length(Rml::FileHandle file) override {
        if (!file) return 0;
        FILE* fp = reinterpret_cast<FILE*>(file);
        long cur = std::ftell(fp);
        std::fseek(fp, 0, SEEK_END);
        long end = std::ftell(fp);
        std::fseek(fp, cur, SEEK_SET);
        return end < 0 ? 0 : size_t(end);
    }

private:
    std::string resolve(const Rml::String& path) const {
        if (path.rfind("romfs:/", 0) == 0) {
            if (m_prefix == "romfs:/") return path;
            return m_prefix + path.substr(7);
        }
        if (!path.empty() && path[0] == '/') return path;
        if (!m_prefix.empty() && path.rfind(m_prefix, 0) == 0) return path;
        return m_prefix + path;
    }

    std::string m_prefix;
};

class SystemInterfaceEngine final : public Rml::SystemInterface {
public:
    using LogFn = void (*)(const std::string&);
    using TimeFn = double (*)();

    SystemInterfaceEngine(TimeFn timeFn, LogFn logFn) : m_timeFn(timeFn), m_logFn(logFn) {}

    double GetElapsedTime() override {
        return m_timeFn ? m_timeFn() : double(SDL_GetTicks()) * 0.001;
    }

    bool LogMessage(Rml::Log::Type type, const Rml::String& message) override {
        if (type == Rml::Log::LT_ERROR || type == Rml::Log::LT_ASSERT || type == Rml::Log::LT_WARNING) {
            std::string tag = (type == Rml::Log::LT_WARNING) ? "[rmlui:warn] " : "[rmlui:err] ";
            if (m_logFn) m_logFn(tag + message);
            else std::fprintf(stderr, "%s%s\n", tag.c_str(), message.c_str());
        }
        return true;
    }

private:
    TimeFn m_timeFn = nullptr;
    LogFn m_logFn = nullptr;
};

class RenderInterfaceSDL final : public Rml::RenderInterface {
public:
    explicit RenderInterfaceSDL(SDL_Renderer* renderer) : m_ren(renderer) {
        m_premulBlend = SDL_ComposeCustomBlendMode(
            SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD,
            SDL_BLENDFACTOR_ONE, SDL_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_BLENDOPERATION_ADD);

        // Testa na pratica se o renderer aceita blend premultiplied (Switch GPU: sim;
        // SDL_RENDERER_SOFTWARE em previews headless: pode rejeitar).
        m_usePremul = false;
        if (m_ren && m_premulBlend != SDL_BLENDMODE_INVALID) {
            SDL_Texture* probe = SDL_CreateTexture(m_ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 1, 1);
            if (probe) {
                if (SDL_SetTextureBlendMode(probe, m_premulBlend) == 0) {
                    SDL_BlendMode check = SDL_BLENDMODE_INVALID;
                    if (SDL_GetTextureBlendMode(probe, &check) == 0 && check == m_premulBlend)
                        m_usePremul = true;
                }
                SDL_DestroyTexture(probe);
            }
        }
        m_vtxScratch.reserve(512);
    }

    void BeginFrame() {
        if (!m_ren) return;
        SDL_SetRenderDrawBlendMode(m_ren, m_usePremul ? m_premulBlend : SDL_BLENDMODE_BLEND);
        m_hasTransform = false;
        m_scissorEnabled = false;
        SDL_RenderSetClipRect(m_ren, nullptr);
    }

    void EndFrame() {
        if (!m_ren) return;
        if (m_scissorEnabled) {
            SDL_RenderSetClipRect(m_ren, nullptr);
            m_scissorEnabled = false;
        }
        SDL_SetRenderDrawBlendMode(m_ren, SDL_BLENDMODE_BLEND);
    }

    Rml::CompiledGeometryHandle CompileGeometry(Rml::Span<const Rml::Vertex> vertices,
                                                Rml::Span<const int> indices) override {
        auto* geom = new CompiledGeom();
        geom->vertices.assign(vertices.begin(), vertices.end());
        geom->indices.assign(indices.begin(), indices.end());
        return reinterpret_cast<Rml::CompiledGeometryHandle>(geom);
    }

    void ReleaseGeometry(Rml::CompiledGeometryHandle geometry) override {
        delete reinterpret_cast<CompiledGeom*>(geometry);
    }

    void RenderGeometry(Rml::CompiledGeometryHandle handle,
                        Rml::Vector2f translation,
                        Rml::TextureHandle texture) override {
        if (!m_ren || !handle) return;
        const auto* geom = reinterpret_cast<const CompiledGeom*>(handle);
        const size_t n = geom->vertices.size();
        if (n == 0 || geom->indices.empty()) return;

        m_vtxScratch.resize(n);
        for (size_t i = 0; i < n; i++) {
            const Rml::Vertex& v = geom->vertices[i];
            float px = v.position.x + translation.x;
            float py = v.position.y + translation.y;
            if (m_hasTransform) {
                Rml::Vector4f tp = m_transform * Rml::Vector4f(px, py, 0.f, 1.f);
                if (tp.w != 0.f && tp.w != 1.f) {
                    px = tp.x / tp.w;
                    py = tp.y / tp.w;
                } else {
                    px = tp.x;
                    py = tp.y;
                }
            }
            m_vtxScratch[i].position.x = px;
            m_vtxScratch[i].position.y = py;
            m_vtxScratch[i].tex_coord.x = v.tex_coord.x;
            m_vtxScratch[i].tex_coord.y = v.tex_coord.y;

            const auto& c = v.colour;
            if (!m_usePremul && c.alpha > 0 && c.alpha < 255) {
                // RmlUi fornece cores de vertice premultiplied; no renderer software
                // (straight alpha) convertemos de volta para evitar bordas escurecidas.
                int r = (int(c.red) * 255) / int(c.alpha);
                int g = (int(c.green) * 255) / int(c.alpha);
                int b = (int(c.blue) * 255) / int(c.alpha);
                m_vtxScratch[i].color = {
                    Uint8(r > 255 ? 255 : r),
                    Uint8(g > 255 ? 255 : g),
                    Uint8(b > 255 ? 255 : b),
                    c.alpha
                };
            } else {
                m_vtxScratch[i].color = {c.red, c.green, c.blue, c.alpha};
            }
        }

        SDL_Texture* tex = reinterpret_cast<SDL_Texture*>(texture);
        if (tex && !m_hasTransform && n == 4 && geom->indices.size() == 6) {
            const auto& v0 = m_vtxScratch[0];
            const auto& v1 = m_vtxScratch[1];
            const auto& v2 = m_vtxScratch[2];
            const auto& v3 = m_vtxScratch[3];
            const bool sameColor =
                v0.color.r == v1.color.r && v0.color.g == v1.color.g &&
                v0.color.b == v1.color.b && v0.color.a == v1.color.a &&
                v0.color.r == v2.color.r && v0.color.g == v2.color.g &&
                v0.color.b == v2.color.b && v0.color.a == v2.color.a &&
                v0.color.r == v3.color.r && v0.color.g == v3.color.g &&
                v0.color.b == v3.color.b && v0.color.a == v3.color.a;
            const bool alignedRect =
                std::fabs(v0.position.y - v1.position.y) < 0.01f &&
                std::fabs(v2.position.y - v3.position.y) < 0.01f &&
                std::fabs(v0.position.x - v3.position.x) < 0.01f &&
                std::fabs(v1.position.x - v2.position.x) < 0.01f &&
                v1.position.x > v0.position.x && v2.position.y > v0.position.y &&
                std::fabs(v0.tex_coord.y - v1.tex_coord.y) < 0.001f &&
                std::fabs(v2.tex_coord.y - v3.tex_coord.y) < 0.001f &&
                std::fabs(v0.tex_coord.x - v3.tex_coord.x) < 0.001f &&
                std::fabs(v1.tex_coord.x - v2.tex_coord.x) < 0.001f &&
                v1.tex_coord.x >= v0.tex_coord.x && v2.tex_coord.y >= v0.tex_coord.y &&
                v0.tex_coord.x >= -0.001f && v0.tex_coord.y >= -0.001f &&
                v1.tex_coord.x <= 1.001f && v2.tex_coord.y <= 1.001f;
            if (sameColor && alignedRect) {
                if (v0.color.a == 0) return;
                const bool modCol = (v0.color.r != 255 || v0.color.g != 255 || v0.color.b != 255);
                const bool modAlp = (v0.color.a != 255);
                if (modCol) SDL_SetTextureColorMod(tex, v0.color.r, v0.color.g, v0.color.b);
                if (modAlp) SDL_SetTextureAlphaMod(tex, v0.color.a);

                SDL_FRect dst{v0.position.x, v0.position.y,
                              v1.position.x - v0.position.x, v2.position.y - v0.position.y};
                const bool fullUV =
                    std::fabs(v0.tex_coord.x) < 0.001f && std::fabs(v0.tex_coord.y) < 0.001f &&
                    std::fabs(v1.tex_coord.x - 1.f) < 0.001f && std::fabs(v2.tex_coord.y - 1.f) < 0.001f;
                if (fullUV) {
                    SDL_RenderCopyF(m_ren, tex, nullptr, &dst);
                } else {
                    int tw = 0, th = 0;
                    SDL_QueryTexture(tex, nullptr, nullptr, &tw, &th);
                    SDL_Rect src{
                        int(std::lround(v0.tex_coord.x * tw)),
                        int(std::lround(v0.tex_coord.y * th)),
                        std::max(1, int(std::lround((v1.tex_coord.x - v0.tex_coord.x) * tw))),
                        std::max(1, int(std::lround((v2.tex_coord.y - v0.tex_coord.y) * th)))
                    };
                    SDL_RenderCopyF(m_ren, tex, &src, &dst);
                }
                if (modCol) SDL_SetTextureColorMod(tex, 255, 255, 255);
                if (modAlp) SDL_SetTextureAlphaMod(tex, 255);
                return;
            }
        }
        SDL_RenderGeometry(m_ren, tex, m_vtxScratch.data(), int(n),
                           geom->indices.data(), int(geom->indices.size()));
    }

    void EnableScissorRegion(bool enable) override {
        if (!m_ren) return;
        m_scissorEnabled = enable;
        SDL_RenderSetClipRect(m_ren, enable ? &m_scissor : nullptr);
    }

    void SetScissorRegion(Rml::Rectanglei region) override {
        m_scissor.x = region.Left();
        m_scissor.y = region.Top();
        m_scissor.w = region.Width();
        m_scissor.h = region.Height();
        if (m_scissorEnabled && m_ren) SDL_RenderSetClipRect(m_ren, &m_scissor);
    }

    void SetTransform(const Rml::Matrix4f* transform) override {
        if (transform) {
            m_transform = *transform;
            m_hasTransform = true;
        } else {
            m_hasTransform = false;
        }
    }

    Rml::TextureHandle LoadTexture(Rml::Vector2i& texture_dimensions,
                                   const Rml::String& source) override {
        if (!m_ren) return {};
        Rml::FileInterface* fi = Rml::GetFileInterface();
        Rml::FileHandle fh = fi ? fi->Open(source) : 0;
        if (!fh) return {};

        size_t len = fi->Length(fh);
        if (len == 0) { fi->Close(fh); return {}; }
        std::vector<unsigned char> buf(len);
        size_t rd = fi->Read(buf.data(), len, fh);
        fi->Close(fh);
        if (rd != len) return {};

        int w = 0, h = 0, ch = 0;
        unsigned char* px = stbi_load_from_memory(buf.data(), int(len), &w, &h, &ch, 4);
        if (!px || w <= 0 || h <= 0) {
            if (px) stbi_image_free(px);
            return {};
        }

        if (m_usePremul) {
            const size_t total = size_t(w) * size_t(h) * 4;
            for (size_t i = 0; i < total; i += 4) {
                const int a = px[i + 3];
                px[i + 0] = static_cast<unsigned char>((int(px[i + 0]) * a) / 255);
                px[i + 1] = static_cast<unsigned char>((int(px[i + 1]) * a) / 255);
                px[i + 2] = static_cast<unsigned char>((int(px[i + 2]) * a) / 255);
            }
        }

        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormatFrom(
            px, w, h, 32, w * 4, SDL_PIXELFORMAT_RGBA32);
        SDL_Texture* tex = surf ? SDL_CreateTextureFromSurface(m_ren, surf) : nullptr;
        if (surf) SDL_FreeSurface(surf);
        stbi_image_free(px);

        if (!tex) return {};
        SDL_SetTextureBlendMode(tex, m_usePremul ? m_premulBlend : SDL_BLENDMODE_BLEND);
        texture_dimensions = {w, h};
        return reinterpret_cast<Rml::TextureHandle>(tex);
    }

    Rml::TextureHandle GenerateTexture(Rml::Span<const Rml::byte> source,
                                       Rml::Vector2i dims) override {
        if (!m_ren || dims.x <= 0 || dims.y <= 0) return {};
        const size_t expected = size_t(dims.x) * size_t(dims.y) * 4;
        if (source.size() < expected) return {};

        std::vector<unsigned char> unpremul;
        const void* pixelPtr = source.data();
        if (!m_usePremul) {
            unpremul.assign(source.data(), source.data() + expected);
            for (size_t i = 0; i < expected; i += 4) {
                const int a = unpremul[i + 3];
                if (a > 0 && a < 255) {
                    int r = (int(unpremul[i + 0]) * 255) / a;
                    int g = (int(unpremul[i + 1]) * 255) / a;
                    int b = (int(unpremul[i + 2]) * 255) / a;
                    unpremul[i + 0] = static_cast<unsigned char>(r > 255 ? 255 : r);
                    unpremul[i + 1] = static_cast<unsigned char>(g > 255 ? 255 : g);
                    unpremul[i + 2] = static_cast<unsigned char>(b > 255 ? 255 : b);
                }
            }
            pixelPtr = unpremul.data();
        }

        SDL_Surface* surf = SDL_CreateRGBSurfaceWithFormatFrom(
            const_cast<void*>(pixelPtr), dims.x, dims.y, 32, dims.x * 4, SDL_PIXELFORMAT_RGBA32);
        SDL_Texture* tex = surf ? SDL_CreateTextureFromSurface(m_ren, surf) : nullptr;
        if (surf) SDL_FreeSurface(surf);
        if (!tex) return {};
        SDL_SetTextureBlendMode(tex, m_usePremul ? m_premulBlend : SDL_BLENDMODE_BLEND);
        return reinterpret_cast<Rml::TextureHandle>(tex);
    }

    void ReleaseTexture(Rml::TextureHandle texture_handle) override {
        if (texture_handle) SDL_DestroyTexture(reinterpret_cast<SDL_Texture*>(texture_handle));
    }

    bool usesPremultipliedBlend() const { return m_usePremul; }

private:
    struct CompiledGeom {
        std::vector<Rml::Vertex> vertices;
        std::vector<int> indices;
    };

    SDL_Renderer* m_ren = nullptr;
    SDL_BlendMode m_premulBlend = SDL_BLENDMODE_BLEND;
    bool m_usePremul = false;
    bool m_scissorEnabled = false;
    SDL_Rect m_scissor{0, 0, 0, 0};
    bool m_hasTransform = false;
    Rml::Matrix4f m_transform = Rml::Matrix4f::Identity();
    std::vector<SDL_Vertex> m_vtxScratch;
};

struct Runtime {
    bool ok = false;
    FileInterfaceRomfs* fileIf = nullptr;
    SystemInterfaceEngine* sysIf = nullptr;
    RenderInterfaceSDL* renIf = nullptr;
    Rml::Context* ctx = nullptr;
    int lastW = 0;
    int lastH = 0;
    float dpRatio = 1.0f;

    bool init(SDL_Renderer* ren, const std::string& romfsPrefix,
              SystemInterfaceEngine::TimeFn timeFn,
              SystemInterfaceEngine::LogFn logFn) {
        if (ok) return true;
        if (!ren) return false;

        fileIf = new FileInterfaceRomfs(romfsPrefix);
        sysIf = new SystemInterfaceEngine(timeFn, logFn);
        renIf = new RenderInterfaceSDL(ren);

        Rml::SetFileInterface(fileIf);
        Rml::SetSystemInterface(sysIf);
        Rml::SetRenderInterface(renIf);

        if (!Rml::Initialise()) {
            shutdown();
            return false;
        }

        // Carrega familias oficiais da HOME APROVADA:
        //   - Saira Condensed (600, 700, 800) para titulos e eyebrows
        //   - Barlow (500, 600, 700) para textos secundarios, versao, rodape e popup
        Rml::LoadFontFace("fonts/SairaCondensed-Bold.ttf", true);
        Rml::LoadFontFace("fonts/SairaCondensed-SemiBold.ttf", false);
        Rml::LoadFontFace("fonts/SairaCondensed-ExtraBold.ttf", false);
        Rml::LoadFontFace("fonts/Barlow-Medium.ttf", false);
        Rml::LoadFontFace("fonts/Barlow-SemiBold.ttf", false);
        Rml::LoadFontFace("fonts/Barlow-Bold.ttf", false);

        int outW = 1280, outH = 720;
        SDL_GetRendererOutputSize(ren, &outW, &outH);
        if (outW <= 0 || outH <= 0) { outW = 1280; outH = 720; }
        lastW = outW;
        lastH = outH;
        // Master Full HD 1920x1080: 1dp = 1px em 1080p (Dock) e 2/3 px em 720p (portatil).
        dpRatio = float(outW) / 1920.0f;

        ctx = Rml::CreateContext("main", Rml::Vector2i(outW, outH));
        if (!ctx) {
            shutdown();
            return false;
        }
        ctx->SetDensityIndependentPixelRatio(dpRatio);
        ok = true;
        return true;
    }

    void syncOutputSize(SDL_Renderer* ren) {
        if (!ok || !ctx || !ren) return;
        int outW = 1280, outH = 720;
        if (SDL_GetRendererOutputSize(ren, &outW, &outH) == 0 && outW > 0 && outH > 0) {
            if (outW != lastW || outH != lastH) {
                lastW = outW;
                lastH = outH;
                dpRatio = float(outW) / 1920.0f;
                ctx->SetDimensions(Rml::Vector2i(outW, outH));
                ctx->SetDensityIndependentPixelRatio(dpRatio);
            }
        }
    }

    // Converte toque logico (1280x720) para coordenadas fisicas do contexto (720p ou 1080p).
    void processTouchDown(int logicalX, int logicalY) {
        if (!ok || !ctx) return;
        int px = int(std::lround(logicalX * (float(lastW) / 1280.0f)));
        int py = int(std::lround(logicalY * (float(lastH) / 720.0f)));
        ctx->ProcessMouseMove(px, py, 0);
        ctx->ProcessMouseButtonDown(0, 0);
    }

    void processTouchMove(int logicalX, int logicalY) {
        if (!ok || !ctx) return;
        int px = int(std::lround(logicalX * (float(lastW) / 1280.0f)));
        int py = int(std::lround(logicalY * (float(lastH) / 720.0f)));
        ctx->ProcessMouseMove(px, py, 0);
    }

    void processTouchUp(int logicalX, int logicalY) {
        if (!ok || !ctx) return;
        int px = int(std::lround(logicalX * (float(lastW) / 1280.0f)));
        int py = int(std::lround(logicalY * (float(lastH) / 720.0f)));
        ctx->ProcessMouseMove(px, py, 0);
        ctx->ProcessMouseButtonUp(0, 0);
    }

    void render(SDL_Renderer* ren) {
        if (!ok || !ctx || !ren || !renIf) return;
        syncOutputSize(ren);
        ctx->Update();

        // Renderiza em resolucao nativa (1280x720 no portatil, 1920x1080 no Dock)
        // para fontes FreeType e bordas 100% nitidas, restaurando logical size apos.
        bool restoreLogical = false;
        int logW = 0, logH = 0;
        SDL_RenderGetLogicalSize(ren, &logW, &logH);
        if (logW > 0 && logH > 0 && (logW != lastW || logH != lastH)) {
            SDL_RenderSetLogicalSize(ren, 0, 0);
            restoreLogical = true;
        }

        renIf->BeginFrame();
        ctx->Render();
        renIf->EndFrame();

        if (restoreLogical) {
            SDL_RenderSetLogicalSize(ren, logW, logH);
        }
    }

    void shutdown() {
        if (ctx) {
            Rml::RemoveContext(ctx->GetName());
            ctx = nullptr;
        }
        if (ok) {
            Rml::Shutdown();
            ok = false;
        }
        delete renIf; renIf = nullptr;
        delete sysIf; sysIf = nullptr;
        delete fileIf; fileIf = nullptr;
    }
};

} // namespace rml_bridge
