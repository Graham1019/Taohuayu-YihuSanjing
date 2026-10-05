#include "Picking.h"
#include <cmath>

namespace {
constexpr float EPSILON = 1e-6f;
bool finite(glm::vec3 value)
{
    return std::isfinite(value.x) && std::isfinite(value.y) && std::isfinite(value.z);
}
}

std::optional<Picking::Ray> Picking::worldRay(glm::dvec2 cursor, glm::ivec2 windowSize,
                                             const glm::mat4& projection,
                                             const glm::mat4& view, glm::vec3 cameraPosition)
{
    if (windowSize.x <= 0 || windowSize.y <= 0 ||
        !std::isfinite(cursor.x) || !std::isfinite(cursor.y) ||
        cursor.x < 0 || cursor.y < 0 || cursor.x > windowSize.x || cursor.y > windowSize.y)
        return std::nullopt;
    // 光标使用逻辑窗口坐标；Y 从窗口向下转换为 NDC 向上。
    const float x = static_cast<float>(2.0 * cursor.x / windowSize.x - 1.0);
    const float y = static_cast<float>(1.0 - 2.0 * cursor.y / windowSize.y);
    const glm::mat4 inverseVP = glm::inverse(projection * view);
    const glm::vec4 near4 = inverseVP * glm::vec4(x, y, -1.0f, 1.0f);
    const glm::vec4 far4 = inverseVP * glm::vec4(x, y, 1.0f, 1.0f);
    // 透视除法必须检查 w；奇异矩阵产生的非有限数也拒绝。
    if (!std::isfinite(near4.w) || !std::isfinite(far4.w) ||
        std::abs(near4.w) < EPSILON || std::abs(far4.w) < EPSILON)
        return std::nullopt;
    const glm::vec3 nearPoint = glm::vec3(near4) / near4.w;
    const glm::vec3 farPoint = glm::vec3(far4) / far4.w;
    const glm::vec3 difference = farPoint - nearPoint;
    const float length = glm::length(difference);
    if (!finite(nearPoint) || !finite(farPoint) || !finite(cameraPosition) ||
        !std::isfinite(length) || length < EPSILON)
        return std::nullopt;
    return Ray{cameraPosition, difference / length};
}

std::optional<glm::vec3> Picking::groundHit(const Ray& ray, float halfSize)
{
    if (!finite(ray.origin) || !finite(ray.direction) ||
        !std::isfinite(halfSize) || halfSize <= 0 || std::abs(ray.direction.y) < EPSILON)
        return std::nullopt;
    // y=0：o_y + t*d_y = 0；只接受相机前方的交点。
    const float t = -ray.origin.y / ray.direction.y;
    if (!std::isfinite(t) || t <= 0) return std::nullopt;
    const glm::vec3 hit = ray.origin + t * ray.direction;
    if (!finite(hit) || std::abs(hit.x) > halfSize || std::abs(hit.z) > halfSize)
        return std::nullopt;
    return hit;
}
