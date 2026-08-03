#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
#define CRAY_IMPLEMENTATION
#include "cray.h"

#define WIDTH 800
#define HEIGHT 800

Color buffer[WIDTH * HEIGHT];
Canvas canvas = {
    .width = WIDTH,
    .height = HEIGHT,
    .pixels = buffer,
};
Camera camera = {
    .position = {0, 1, 0},
    .direction = {0, -0.5f, 1},
    .viewport =
        {
            .width = 2.0f,
            .height = 2.0f,
            .distance = 1.0f,
        },
};
Sphere spheres[] = {
    {
        .center = {0, -1, 3},
        .radius = 1.0f,
        .color = {0xef, 0x2c, 0x2c, 255},
        .shininess = 500.0f,
        .reflectivity = 0.2f,
    },
    {
        .center = {2, 0, 4},
        .radius = 1.0f,
        .color = {0, 255, 0, 255},
        .shininess = 500.0f,
        .reflectivity = 0.3f,
    },
    {
        .center = {-2, 0, 4},
        .radius = 1.0f,
        .color = {0, 0, 255, 255},
        .shininess = 10.0f,
        .reflectivity = 0.4f,
    },
    {
        .center = {0, -1001, 0},
        .radius = 1000.0f,
        .color = {255, 255, 255, 255},
        .shininess = 1000.0f,
        .reflectivity = 0.5f,
    },
    {
        .center = {0, 2, 4},
        .radius = 1.0f,
        .color = {255, 255, 0, 255},
        .shininess = 100.0f,
        .reflectivity = 0.1f,
    },
};
Light lights[] = {
    {.type = AMBIENT, .ambient = {.intensity = 0.2f}},
    {.type = POINT, .point = {.intensity = 0.6f, .position = {2, 1, 0}}},
    {.type = DIRECTIONAL,
     .directional = {.intensity = 0.2f, .direction = {1, 4, 4}}},
};
Scene scene = {
    .bgcolor = {0x1c, 0x1c, 0x1c, 0xff},
    .sphcnt = sizeof(spheres) / sizeof(Sphere),
    .sphs = spheres,
    .lightcnt = sizeof(lights) / sizeof(Light),
    .lights = lights,
};

int main(int argc, char *argv[]) {
  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      // viewport coordinates
      Vec2 uv = canvas_to_uv(&canvas, x, y);
      Vec3 p = camera_to_viewport(&camera, uv.x, uv.y);

      // color from the viewport
      Ray ray = {
          .origin = camera.position,
          .direction = vec3_sub(p, camera.position),
      };
      Color color = ray_trace(&ray, &scene, 1.0f, INF, 3);

      // put pixel on the canvas
      canvas_put_pixel(&canvas, x, y, color);
    }
  }

  stbi_write_png("output.png", canvas.width, canvas.height, 4, canvas.pixels,
                 canvas.width * sizeof(Color));

  return 0;
}