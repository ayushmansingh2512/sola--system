#include <stdio.h>
#include <SDL.h>
#include <math.h>
#include <stdlib.h>

#define WIDTH 1200
#define HEIGHT 800
#define COLOR_WHITE 0xffffffff
#define COLOR_BLACK 0x00000000
#define COLOR_SUN 0xFFD700FF
#define COLOR_RAY 0xFDB81330  // Semi-transparent rays
#define COLOR_SHADOW 0x20202050
#define RAYS_NUMBER 720
#define MAX_PLANETS 8

struct Circle {
    double x;
    double y;
    double r;
    Uint32 color;
    double orbit_radius;
    double orbit_angle;
    double orbit_speed;
    int is_sun;
};

struct Ray {
    double x_start, y_start;
    double angle;
};

// Planet colors for a realistic solar system
Uint32 planet_colors[MAX_PLANETS] = {
    0xFF6B47FF,  // Mercury - reddish
    0xFFA500FF,  // Venus - orange
    0x6B93D6FF,  // Earth - blue
    0xCD5C5CFF,  // Mars - red
    0xDAA520FF,  // Jupiter - golden
    0xFAD5A5FF,  // Saturn - pale yellow
    0x4FD0E4FF,  // Uranus - cyan
    0x4169E1FF   // Neptune - royal blue
};

double planet_sizes[MAX_PLANETS] = { 8, 12, 13, 10, 35, 30, 20, 19 };
double orbit_radii[MAX_PLANETS] = { 80, 110, 140, 170, 220, 270, 320, 370 };
double orbit_speeds[MAX_PLANETS] = { 0.047, 0.035, 0.030, 0.024, 0.013, 0.009, 0.006, 0.005 };

void FillCircle(SDL_Surface* surface, struct Circle circle, Uint32 color) {
    double radius_squared = pow(circle.r, 2);
    for (int x = (int)(circle.x - circle.r - 1); x <= (int)(circle.x + circle.r + 1); x++) {
        for (int y = (int)(circle.y - circle.r - 1); y <= (int)(circle.y + circle.r + 1); y++) {
            if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT) {
                double distance_squared = pow(x - circle.x, 2) + pow(y - circle.y, 2);
                if (distance_squared <= radius_squared) {
                    SDL_Rect pixel = { x, y, 1, 1 };
                    SDL_FillRect(surface, &pixel, color);
                }
            }
        }
    }
}

void FillCircleWithGlow(SDL_Surface* surface, struct Circle circle, Uint32 base_color) {
    // Draw the main circle
    FillCircle(surface, circle, base_color);

    // Add glow effect for the sun
    if (circle.is_sun) {
        for (int glow_level = 1; glow_level <= 3; glow_level++) {
            struct Circle glow_circle = {
                circle.x, circle.y,
                circle.r + glow_level * 5,
                0xFFD70020 + (glow_level * 10), 0, 0, 0, 0
            };
            FillCircle(surface, glow_circle, glow_circle.color);
        }
    }
}

void generate_rays(struct Circle sun, struct Ray rays[RAYS_NUMBER]) {
    for (int i = 0; i < RAYS_NUMBER; i++) {
        double angle = ((double)i / RAYS_NUMBER) * 2 * M_PI;
        struct Ray ray = { sun.x, sun.y, angle };
        rays[i] = ray;
    }
}

int check_collision_with_planets(double x, double y, struct Circle planets[MAX_PLANETS], int planet_count, int exclude_sun) {
    for (int i = exclude_sun ? 1 : 0; i < planet_count; i++) {
        double distance_squared = pow(x - planets[i].x, 2) + pow(y - planets[i].y, 2);
        if (distance_squared <= pow(planets[i].r, 2)) {
            return 1;
        }
    }
    return 0;
}

void cast_rays(SDL_Surface* surface, struct Ray rays[RAYS_NUMBER], struct Circle planets[MAX_PLANETS], int planet_count) {
    for (int i = 0; i < RAYS_NUMBER; i++) {
        struct Ray ray = rays[i];

        double step = 0.5;
        double x_draw = ray.x_start;
        double y_draw = ray.y_start;
        int max_distance = WIDTH > HEIGHT ? WIDTH : HEIGHT;

        for (int distance = 0; distance < max_distance; distance++) {
            x_draw += step * cos(ray.angle);
            y_draw += step * sin(ray.angle);

            // Check bounds
            if (x_draw < 0 || x_draw >= WIDTH || y_draw < 0 || y_draw >= HEIGHT) {
                break;
            }

          
            if (check_collision_with_planets(x_draw, y_draw, planets, planet_count, 1)) {
                break;
            }

           
            if (distance % 2 == 0) {  
                Uint32 ray_color = COLOR_RAY;
                double intensity = 1.0 - (double)distance / max_distance;
                if (intensity > 0.1) {  
                    SDL_Rect pixel = { (int)x_draw, (int)y_draw, 1, 1 };
                    SDL_FillRect(surface, &pixel, ray_color);
                }
            }
        }
    }
}

void update_planets(struct Circle planets[MAX_PLANETS], int planet_count, double center_x, double center_y) {
    // Update sun position (planets[0] is the sun)
    planets[0].x = center_x;
    planets[0].y = center_y;

    // Update planet positions in their orbits
    for (int i = 1; i < planet_count; i++) {
        planets[i].orbit_angle += planets[i].orbit_speed;
        if (planets[i].orbit_angle > 2 * M_PI) {
            planets[i].orbit_angle -= 2 * M_PI;
        }

        planets[i].x = center_x + planets[i].orbit_radius * cos(planets[i].orbit_angle);
        planets[i].y = center_y + planets[i].orbit_radius * sin(planets[i].orbit_angle);
    }
}

void draw_orbits(SDL_Surface* surface, struct Circle planets[MAX_PLANETS], int planet_count, double center_x, double center_y) {
    Uint32 orbit_color = 0x404040FF;

    for (int i = 1; i < planet_count; i++) {
        double radius = planets[i].orbit_radius;
        int segments = 120;

        for (int j = 0; j < segments; j++) {
            double angle = ((double)j / segments) * 2 * M_PI;
            int x = (int)(center_x + radius * cos(angle));
            int y = (int)(center_y + radius * sin(angle));

            if (x >= 0 && x < WIDTH && y >= 0 && y < HEIGHT && j % 4 == 0) {
                SDL_Rect pixel = { x, y, 1, 1 };
                SDL_FillRect(surface, &pixel, orbit_color);
            }
        }
    }
}

void init_solar_system(struct Circle planets[MAX_PLANETS], int* planet_count, double center_x, double center_y) {
    *planet_count = MAX_PLANETS + 1; 

    // Initialize the sun
    planets[0] = (struct Circle){
        center_x, center_y, 25, COLOR_SUN, 0, 0, 0, 1
    };

    // Initialize planets
    for (int i = 0; i < MAX_PLANETS; i++) {
        planets[i + 1] = (struct Circle){
            center_x + orbit_radii[i], center_y,
            planet_sizes[i],
            planet_colors[i],
            orbit_radii[i],
            ((double)i / MAX_PLANETS) * 2 * M_PI,  
            orbit_speeds[i],
            0
        };
    }
}

int main(int argc, char* args[]) {
    SDL_Init(SDL_INIT_VIDEO);
    SDL_Window* window = SDL_CreateWindow("Solar System Raytracing",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, WIDTH, HEIGHT, 0);
    SDL_Surface* surface = SDL_GetWindowSurface(window);

    struct Circle planets[MAX_PLANETS + 1]; 
    int planet_count;
    double center_x = WIDTH / 2;
    double center_y = HEIGHT / 2;

    init_solar_system(planets, &planet_count, center_x, center_y);

    SDL_Rect erase_rect = { 0, 0, WIDTH, HEIGHT };
    struct Ray rays[RAYS_NUMBER];
    generate_rays(planets[0], rays);

    int simulation_running = 1;
    SDL_Event event;
    int mouse_pressed = 0;

    printf("Solar System Raytracing Simulation\n");
    printf("Controls:\n");
    printf("- Click and drag to move the sun\n");
    printf("- Watch how planets cast shadows in the light rays\n");
    printf("- Press ESC or close window to exit\n");

    while (simulation_running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                simulation_running = 0;
            }
            if (event.type == SDL_KEYDOWN && event.key.keysym.sym == SDLK_ESCAPE) {
                simulation_running = 0;
            }
            if (event.type == SDL_MOUSEBUTTONDOWN) {
                mouse_pressed = 1;
            }
            if (event.type == SDL_MOUSEBUTTONUP) {
                mouse_pressed = 0;
            }
            if (event.type == SDL_MOUSEMOTION && mouse_pressed) {
                center_x = event.motion.x;
                center_y = event.motion.y;
            }
        }

        SDL_FillRect(surface, &erase_rect, COLOR_BLACK);

        update_planets(planets, planet_count, center_x, center_y);
        generate_rays(planets[0], rays);

        draw_orbits(surface, planets, planet_count, center_x, center_y);

        cast_rays(surface, rays, planets, planet_count);

        for (int i = 0; i < planet_count; i++) {
            if (planets[i].is_sun) {
                FillCircleWithGlow(surface, planets[i], planets[i].color);
            }
            else {
                FillCircle(surface, planets[i], planets[i].color);
            }
        }

        SDL_UpdateWindowSurface(window);
        SDL_Delay(8);  
    }

    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}