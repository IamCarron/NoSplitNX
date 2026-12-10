#include "../frontend/gpucompose.h"
#include <cassert>

int main()
{
    SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, 1000, 600, 32, SDL_PIXELFORMAT_ARGB8888);
    assert(surface);
    SDL_Renderer* renderer = SDL_CreateSoftwareRenderer(surface); assert(renderer);
    std::vector<uint32_t> pixels(256 * 192, 0xFFE03020), result(1000 * 600), fresh(result.size());
    std::vector<uint8_t> flags(pixels.size(), LAYER_BG0);
    ScreenImage screens[2] = {{pixels.data(), flags.data()}, {nullptr, nullptr}};
    Scene scene;
    Element element{};
    element.screen = 0; element.sw = element.sh = 16;
    element.scale = 1; element.alpha = 255; element.crisp = true;
    element.drop = LAYER_OBJ;
    scene.items.push_back(element);
    {
        GpuCompositor compositor(renderer);
        compositor.Draw(scene, screens, 1000, 600, false, nullptr);
        // An empty overlay with a different size must not change the allocation
        // bookkeeping for the old texture still held by this slot.
        scene.items[0].sw = scene.items[0].sh = 64;
        std::fill(flags.begin(), flags.end(), LAYER_3D);
        compositor.Draw(scene, screens, 1000, 600, false, nullptr);
        compositor.Draw(scene, screens, 1000, 600, false, nullptr); // Cached empty piece.
        for (size_t i = 0; i < pixels.size(); ++i)
        {
            const bool background = ((i / 256 + i % 256) % 8) < 4;
            flags[i] = background ? LAYER_BG0 : LAYER_3D;
            pixels[i] = background ? 0xFFE03020 : 0xFF2040E0;
        }
        compositor.Draw(scene, screens, 1000, 600, false, nullptr);
        assert(!SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, result.data(), 1000 * 4));
    }
    {
        GpuCompositor compositor(renderer);
        compositor.Draw(scene, screens, 1000, 600, false, nullptr);
        assert(!SDL_RenderReadPixels(renderer, nullptr, SDL_PIXELFORMAT_ARGB8888, fresh.data(), 1000 * 4));
    }
    assert(result == fresh);
    SDL_DestroyRenderer(renderer); SDL_FreeSurface(surface);
}
