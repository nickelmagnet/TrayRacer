#include "Renderer.h"
#include "Random.h"
#include "Ray.h"

#include <cmath>
#include <cstdint>

namespace Utils {

    // vec4 (0..1 per channel) -> packed 0xAABBGGRR, which is RGBA byte order in memory
    static uint32_t ConvertToRGBA(const glm::vec4& color) {
        glm::vec4 c = glm::clamp(color, 0.0f, 1.0f);
        uint32_t r = (uint32_t)(c.r * 255.0f);
        uint32_t g = (uint32_t)(c.g * 255.0f);
        uint32_t b = (uint32_t)(c.b * 255.0f);
        uint32_t a = (uint32_t)(c.a * 255.0f);
        return (a << 24) | (b << 16) | (g << 8) | r;
    }

}

void Renderer::OnResize(uint32_t w, uint32_t h) {
    if (m_Image) m_Image->Resize(w, h);
    else m_Image = std::make_shared<Core::Image>(w, h, Core::ImageFormat::RGBA);
    m_ImageData.resize(w * h);
    m_Camera = Camera({ 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, w, h);
}

void Renderer::Render() {
    const uint32_t width = GetImageWidth();
    const uint32_t height = GetImageHeight();

    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            m_ImageData[y * width + x] = PerPixel(glm::vec2((float)x, (float)y));
        }
    }
    m_Image->SetData(m_ImageData.data());
}

uint32_t Renderer::PerPixel(glm::vec2 coord) {
    return PerPixelRay(coord);
}

uint32_t Renderer::PerPixelRay(glm::vec2 coord) {
    glm::vec3 color;
    Ray ray = m_Camera.get_ray(coord.x, coord.y);
    glm::vec3 center{ 0.0f, 0.0f, -1.0f };
    float radius = 0.5f;
    glm::vec3 oc = center - ray.GetOrigin();
    float a = glm::dot(ray.GetDirection(), ray.GetDirection());
    float b = -2.0f * glm::dot(ray.GetDirection(), oc);
    float c = glm::dot(oc, oc) - radius * radius;
    float discriminant = b * b - 4 * a * c;

    if (discriminant >= 0) {
        float t = (-b - std::sqrt(discriminant)) / (2.0f * a);
        // its solution is t = (-b ± sqrt(discriminant)) / (2.0 * a);
        // ray is origin + t * direction, -b is positive so -b-sqrt(discriminant) is closer to cam
        glm::vec3 hit_point = ray.At(t);
        glm::vec3 light(glm::normalize(glm::vec3(1.0f,1.0f,1.0f)));
        glm::vec3 normal = glm::normalize(hit_point - center);
        glm::vec3 normcolor = (normal*0.5f)+0.5f;
        glm::vec3 lighthit(glm::clamp(glm::dot(light,normal),0.0f,1.0f));
        color = lighthit*normcolor;
    }
    else {
        float t = 0.5f * (ray.GetDirection().y + 1.0f);
        color = (1.0f - t) * glm::vec3(1.0f, 1.0f, 1.0f) + t * glm::vec3(0.5f, 0.7f, 1.0f);
    }
    return Utils::ConvertToRGBA(glm::vec4(color, 1.0f));
}

uint32_t Renderer::PerPixelHue(glm::vec2 coord) {
    float t = (GetImageWidth() > 1) ? coord.x / (float)(GetImageWidth() - 1) : 0.0f;

    float hue = t * 6.0f;
    int sector = (int)hue;
    float fraction = hue - sector;

    float slope_up = fraction;
    float slope_down = 1.0f - fraction;

    glm::vec3 color{ 0.0f };
    switch (sector % 6) {
    case 0: color = { 1.0f,       slope_up,   0.0f };       break;
    case 1: color = { slope_down, 1.0f,       0.0f };       break;
    case 2: color = { 0.0f,       1.0f,       slope_up };   break;
    case 3: color = { 0.0f,       slope_down, 1.0f };       break;
    case 4: color = { slope_up,   0.0f,       1.0f };       break;
    case 5: color = { 1.0f,       0.0f,       slope_down }; break;
    }
    return Utils::ConvertToRGBA(glm::vec4(color, 1.0f));
}
