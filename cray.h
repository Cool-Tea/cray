#ifndef __CRAY_H__
#define __CRAY_H__

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define INF 1e30f

typedef union Color {
  struct {
    uint8_t r, g, b, a;
  };
  uint32_t rgba;
} Color;

typedef struct Vec2 {
  float x, y;
} Vec2;

typedef struct Vec3 {
  float x, y, z;
} Vec3;

typedef struct Canvas {
  size_t width;
  size_t height;
  Color *pixels;
} Canvas;

typedef struct Camera {
  Vec3 position;
  /* Normalized direction vector */
  Vec3 direction;
  struct {
    float width;
    float height;
    float distance;
  } viewport;
} Camera;

typedef struct Ray {
  Vec3 origin;
  Vec3 direction;
} Ray;

typedef struct Light {
  enum { POINT, DIRECTIONAL, AMBIENT } type;
  union {
    struct {
      float intensity;
      Vec3 position;
    } point;
    struct {
      float intensity;
      Vec3 direction;
    } directional;
    struct {
      float intensity;
    } ambient;
  };
} Light;

typedef struct Sphere {
  Vec3 center;
  float radius;
  Color color;
  float shininess;
  float reflectivity;
} Sphere;

typedef struct Scene {
  Color bgcolor;
  size_t sphcnt;
  Sphere *sphs;
  size_t lightcnt;
  Light *lights;
} Scene;

Color color_scale(Color color, float intensity);
Color color_lerp(Color a, Color b, float t);

Vec3 vec3_add(Vec3 a, Vec3 b);
Vec3 vec3_sub(Vec3 a, Vec3 b);
Vec3 vec3_scale(Vec3 v, float s);
Vec3 vec3_normalize(Vec3 v);
Vec3 vec3_reflect(Vec3 v, Vec3 n);
float vec3_length(Vec3 v);
float vec3_dot(Vec3 a, Vec3 b);

void canvas_put_pixel(Canvas *canvas, int x, int y, Color color);
Vec2 canvas_to_uv(const Canvas *canvas, int x, int y);

Vec3 camera_to_viewport(const Camera *camera, float u, float v);

Vec2 ray_intersect_sphere(const Ray *ray, const Sphere *sphere);
float ray_closest_intersection(const Ray *ray, const Scene *scene, float t_min,
                               float t_max, Sphere **hit_sphere);
Color ray_trace(const Ray *ray, const Scene *scene, float t_min, float t_max,
                int depth);

float light_compute_diffuse(const Light *light, Vec3 point, Vec3 normal);
float light_compute_specular(const Light *light, Vec3 point, Vec3 normal,
                             Vec3 view, float shininess);
bool light_in_shadow(const Light *light, const Scene *scene, Vec3 point);

#ifdef CRAY_IMPLEMENTATION

#include <math.h>

Color color_scale(Color color, float intensity) {
  Color scaled_color = {
      .r = (uint8_t)fminf(color.r * intensity, 255.0f),
      .g = (uint8_t)fminf(color.g * intensity, 255.0f),
      .b = (uint8_t)fminf(color.b * intensity, 255.0f),
      .a = color.a,
  };
  return scaled_color;
}

Color color_lerp(Color a, Color b, float t) {
  Color result = {
      .r = (uint8_t)(a.r + (b.r - a.r) * t),
      .g = (uint8_t)(a.g + (b.g - a.g) * t),
      .b = (uint8_t)(a.b + (b.b - a.b) * t),
      .a = (uint8_t)(a.a + (b.a - a.a) * t),
  };
  return result;
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
  return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
  return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 vec3_scale(Vec3 v, float s) { return (Vec3){v.x * s, v.y * s, v.z * s}; }

Vec3 vec3_normalize(Vec3 v) {
  float len = vec3_length(v);
  if (len > 0) {
    return vec3_scale(v, 1.0f / len);
  }
  return (Vec3){0, 0, 0};
}

Vec3 vec3_reflect(Vec3 v, Vec3 n) {
  float dot = vec3_dot(v, n);
  return vec3_sub(vec3_scale(n, 2.0f * dot), v);
}

float vec3_length(Vec3 v) { return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z); }

float vec3_dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

void canvas_put_pixel(Canvas *canvas, int x, int y, Color color) {
  if (x >= 0 && x < canvas->width && y >= 0 && y < canvas->height) {
    canvas->pixels[y * canvas->width + x] = color;
  }
}

Vec2 canvas_to_uv(const Canvas *canvas, int x, int y) {
  return (Vec2){
      .x = (float)x / (float)canvas->width * 2.0f - 1.0f,
      .y = 1.0f - (float)y / (float)canvas->height * 2.0f,
  };
}

Vec3 camera_to_viewport(const Camera *camera, float u, float v) {
  Vec3 right = {1, 0, 0};
  Vec3 up = {0, 1, 0};
  Vec3 forward = vec3_normalize(camera->direction);
  Vec3 center = vec3_add(camera->position,
                         vec3_scale(forward, camera->viewport.distance));
  Vec3 point = vec3_add(
      center, vec3_add(vec3_scale(right, u * camera->viewport.width / 2.0f),
                       vec3_scale(up, v * camera->viewport.height / 2.0f)));
  return point;
}

Vec2 ray_intersect_sphere(const Ray *ray, const Sphere *sphere) {
  Vec3 oc = vec3_sub(ray->origin, sphere->center);
  float a = vec3_dot(ray->direction, ray->direction);
  float b = 2.0f * vec3_dot(oc, ray->direction);
  float c = vec3_dot(oc, oc) - sphere->radius * sphere->radius;
  float discriminant = b * b - 4 * a * c;

  if (discriminant < 0) {
    return (Vec2){INF, INF}; // No intersection
  } else {
    float sqrt_disc = sqrtf(discriminant);
    float t1 = (-b - sqrt_disc) / (2.0f * a);
    float t2 = (-b + sqrt_disc) / (2.0f * a);
    return (Vec2){t1, t2};
  }
}

float ray_closest_intersection(const Ray *ray, const Scene *scene, float t_min,
                               float t_max, Sphere **hit_sphere) {
  float closest_t = t_max;
  if (hit_sphere)
    *hit_sphere = NULL;

  for (size_t i = 0; i < scene->sphcnt; i++) {
    Sphere *sphere = &scene->sphs[i];
    Vec2 t_values = ray_intersect_sphere(ray, sphere);
    float t1 = t_values.x, t2 = t_values.y;
    if (t1 >= t_min && t1 < closest_t) {
      closest_t = t1;
      if (hit_sphere)
        *hit_sphere = sphere;
    }
    if (t2 >= t_min && t2 < closest_t) {
      closest_t = t2;
      if (hit_sphere)
        *hit_sphere = sphere;
    }
  }

  return closest_t;
}

Color ray_trace(const Ray *ray, const Scene *scene, float t_min, float t_max,
                int depth) {
  Sphere *hit_sphere = NULL;
  float closest_t =
      ray_closest_intersection(ray, scene, t_min, t_max, &hit_sphere);
  if (hit_sphere == NULL) {
    return scene->bgcolor; // No intersection, return background color
  }
  Color hit_color = hit_sphere->color;

  // Compute lighting at the intersection point
  float intensity = 0.0f;
  Vec3 hit_point = vec3_add(ray->origin, vec3_scale(ray->direction, closest_t));
  Vec3 normal = vec3_normalize(vec3_sub(hit_point, hit_sphere->center));
  for (size_t i = 0; i < scene->lightcnt; i++) {
    Light *light = &scene->lights[i];
    if (light_in_shadow(light, scene, hit_point)) {
      continue; // Skip this light if the point is in shadow
    }
    intensity += light_compute_diffuse(light, hit_point, normal);
    intensity += light_compute_specular(light, hit_point, normal,
                                        vec3_scale(ray->direction, -1.0f),
                                        hit_sphere->shininess);
  }

  Color local = color_scale(hit_color, intensity);
  if (depth <= 0 || hit_sphere->reflectivity <= 0.0f) {
    return local; // No reflection or max depth reached
  }

  // Calculate the reflection ray
  Vec3 reflect = vec3_reflect(vec3_scale(ray->direction, -1.0f), normal);
  Ray rflray = {.origin = hit_point, .direction = reflect};
  Color rflcolor = ray_trace(&rflray, scene, 0.01f, INF, depth - 1);
  return color_lerp(local, rflcolor, hit_sphere->reflectivity);
}

float light_compute_diffuse(const Light *light, Vec3 point, Vec3 normal) {
  if (light->type == AMBIENT) {
    return light->ambient.intensity;
  } else {
    Vec3 light_dir;
    float intensity = 0.0f;
    if (light->type == POINT) {
      light_dir = vec3_sub(light->point.position, point);
      intensity = light->point.intensity;
    } else {
      light_dir = light->directional.direction;
      intensity = light->directional.intensity;
    }
    float dot = vec3_dot(normal, light_dir);
    if (dot > 0) {
      float light_distance = vec3_length(light_dir);
      return intensity * dot / light_distance;
    }
    return 0.0f;
  }
}

float light_compute_specular(const Light *light, Vec3 point, Vec3 normal,
                             Vec3 view, float shininess) {
  if (shininess <= 0) {
    return 0.0f; // No specular reflection for non-shiny surfaces
  }
  if (light->type == AMBIENT) {
    return 0.0f; // Ambient light does not contribute to specular reflection
  } else {
    Vec3 light_dir;
    float intensity = 0.0f;
    if (light->type == POINT) {
      light_dir = vec3_sub(light->point.position, point);
      intensity = light->point.intensity;
    } else {
      light_dir = light->directional.direction;
      intensity = light->directional.intensity;
    }
    Vec3 reflect = vec3_reflect(light_dir, normal);
    float dot = vec3_dot(reflect, view);
    if (dot > 0) {
      float light_distance = vec3_length(light_dir);
      float view_distance = vec3_length(view);
      float attenuation = 1.0f / (light_distance * view_distance);
      return intensity * powf(dot * attenuation, shininess);
    }
    return 0.0f;
  }
}

bool light_in_shadow(const Light *light, const Scene *scene, Vec3 point) {
  if (light->type == AMBIENT) {
    return false; // Ambient light does not cast shadows
  }
  Vec3 light_dir;
  float t_max;
  if (light->type == POINT) {
    light_dir = vec3_sub(light->point.position, point);
    t_max = vec3_length(light_dir);
  } else {
    light_dir = light->directional.direction;
    t_max = INF; // Directional light has no maximum distance
  }
  Ray shadow_ray = {.origin = point, .direction = light_dir};
  Sphere *hit_sphere = NULL;
  float closest_t =
      ray_closest_intersection(&shadow_ray, scene, 0.001f, t_max, &hit_sphere);
  return hit_sphere != NULL;
}

#endif // CRAY_IMPLEMENTATION

#endif // __CRAY_H__