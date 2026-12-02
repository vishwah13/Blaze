#include <cmath>
#include <tuple>
#include "tgaimage.h"
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "model.h"

constexpr TGAColor white   = {255, 255, 255, 255}; // attention, BGRA order
constexpr TGAColor green   = {  0, 255,   0, 255};
constexpr TGAColor red     = {  0,   0, 255, 255};
constexpr TGAColor blue    = {255, 128,  64, 255};
constexpr TGAColor yellow  = {  0, 200, 255, 255};

constexpr int width = 800;
constexpr int height = 600;

void line(int ax, int ay, int bx, int by, TGAImage& framebuffer, TGAColor color) {
    bool steep = std::abs(ax - bx) < std::abs(ay - by);
    if (steep) { // if the line is steep, we transpose the image
        std::swap(ax, ay);
        std::swap(bx, by);
    }
    if (ax > bx) { // make it left−to−right
        std::swap(ax, bx);
        std::swap(ay, by);
    }
    int y = ay;
    int ierror = 0;
    for (int x = ax; x <= bx; x++) {
        if (steep) // if transposed, de−transpose
            framebuffer.set(y, x, color);
        else
            framebuffer.set(x, y, color);
        ierror += 2 * std::abs(by - ay);
        if (ierror > bx - ax) {
            y += by > ay ? 1 : -1;
            ierror -= 2 * (bx - ax);
        }
    }
}

double signed_triangle_area(int ax, int ay, int bx, int by, int cx, int cy) {
    return .5 * ((by - ay) * (bx + ax) + (cy - by) * (cx + bx) + (ay - cy) * (ax + cx));
}

void triangle(int ax, int ay,int az, int bx, int by, int bz, int cx, int cy, int cz, TGAImage& framebuffer, TGAImage& zbuffer, TGAColor color) {
    int bbminx = std::min(std::min(ax, bx), cx); // bounding box for the triangle
    int bbminy = std::min(std::min(ay, by), cy); // defined by its top left and bottom right corners
    int bbmaxx = std::max(std::max(ax, bx), cx);
    int bbmaxy = std::max(std::max(ay, by), cy);
    double total_area = signed_triangle_area(ax, ay, bx, by, cx, cy);
    if (total_area < 1) return;

#pragma omp parallel for
    for (int x = bbminx; x <= bbmaxx; x++) {
        for (int y = bbminy; y <= bbmaxy; y++) {
            double alpha = signed_triangle_area(x, y, bx, by, cx, cy) / total_area;
            double beta = signed_triangle_area(x, y, cx, cy, ax, ay) / total_area;
            double gamma = signed_triangle_area(x, y, ax, ay, bx, by) / total_area;
            if (alpha < 0 || beta < 0 || gamma < 0) continue; // negative barycentric coordinate => the pixel is outside the triangle
            unsigned char z = static_cast<unsigned char>(alpha * az + beta * bz + gamma * cz);
            if (z <= zbuffer.get(x, y)[0]) continue;
            zbuffer.set(x, y, {z});
            framebuffer.set(x, y, color);
        }
    }
}

std::tuple<int, int, int> project(vec3 v) { // First of all, (x,y) is an orthogonal projection of the vector (x,y,z).
    return { (v.x + 1.) * width / 2,   // Second, since the input models are scaled to have fit in the [-1,1]^3 world coordinates,
             height - 1 - (v.y + 1.) * height / 2,(v.z + 1)* 255/2}; // we want to shift the vector (x,y) and then scale it to span the entire screen while considering SDL y axis which points down.
}

int main(int argc, char** argv) {

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("SDL_Init failed: %s",SDL_GetError());
        return 1;
    }

    if (argc != 2)
    {
        SDL_Log("No model path provided !!!");
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow("Blaze", width, height,0);
    SDL_SetWindowSurfaceVSync(window,1);

    TGAImage framebuffer(width, height, TGAImage::RGBA);
    TGAImage zbuffer(width,height, TGAImage::GRAYSCALE);

    SDL_Surface* fb = SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_BGRA32,
        framebuffer.buffer(), width * 4);

    if (argc != 2) {
        return 1;
    }

    Model model(argv[1]);

    for (int i = 0; i < model.nfaces(); i++) { // iterate through all triangles
        auto [ax, ay, az] = project(model.vert(i, 0));
        auto [bx, by, bz] = project(model.vert(i, 1));
        auto [cx, cy, cz] = project(model.vert(i, 2));
        TGAColor rnd;
        for (int c = 0; c < 3; c++) rnd[c] = std::rand() % 255;
        rnd[3] = 255;
        triangle(ax, ay, az, bx, by, bz, cx, cy, cz, framebuffer, zbuffer, rnd);
    }
   

    bool running = true;
    while (running)
    {
        // handeling input
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_EVENT_QUIT) {
                running = false;
            }
        }

        SDL_Surface* win = SDL_GetWindowSurface(window);
        if (!SDL_BlitSurfaceScaled(fb, nullptr, win, nullptr, SDL_SCALEMODE_NEAREST))
        {
            SDL_Log("Blit error: %s", SDL_GetError());
            return 1;
        }

        if (!SDL_UpdateWindowSurface(window))
        {
            SDL_Log("SDL update window surface error: %s", SDL_GetError());
            return 1;
        }
    }

    SDL_DestroySurface(fb);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

