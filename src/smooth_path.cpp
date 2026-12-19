#include "smooth_path.h"

#include <algorithm>
#include <stdexcept>
#include <vector>

namespace motor {

namespace {

constexpr int kSamplesPerSegment = 96;

Vec3 catmullRom(Vec3 p0, Vec3 p1, Vec3 p2, Vec3 p3, float t)
{
    const float t2 = t * t, t3 = t2 * t;
    return (p1 * 2.0f + (p2 - p0) * t + (p0 * 2.0f - p1 * 5.0f + p2 * 4.0f - p3) * t2 +
            (p1 * 3.0f - p0 - p2 * 3.0f + p3) * t3) *
           0.5f;
}

}  // namespace

SmoothPath::SmoothPath(const std::vector<Vec3>& points)
{
    if (points.size() < 2) {
        throw std::runtime_error("yol en az iki nokta ister");
    }
    const int last = static_cast<int>(points.size()) - 1;
    const auto point = [&](int i) { return points[std::clamp(i, 0, last)]; };
    samples_.push_back(points.front());
    for (int i = 0; i < last; ++i) {
        for (int k = 1; k <= kSamplesPerSegment; ++k) {
            const float t = static_cast<float>(k) / kSamplesPerSegment;
            samples_.push_back(catmullRom(point(i - 1), point(i), point(i + 1), point(i + 2), t));
        }
    }
    cumulative_.push_back(0.0f);
    for (std::size_t i = 1; i < samples_.size(); ++i) {
        cumulative_.push_back(cumulative_.back() + motor::length(samples_[i] - samples_[i - 1]));
    }
}

Vec3 SmoothPath::at(float s) const
{
    if (s <= 0.0f) {
        return samples_.front() + normalize(samples_[1] - samples_[0]) * s;
    }
    if (s >= length()) {
        const std::size_t n = samples_.size();
        return samples_.back() + normalize(samples_[n - 1] - samples_[n - 2]) * (s - length());
    }
    const auto it = std::upper_bound(cumulative_.begin(), cumulative_.end(), s);
    const std::size_t i = static_cast<std::size_t>(it - cumulative_.begin());
    const float span = cumulative_[i] - cumulative_[i - 1];
    const float t = span > 0.0f ? (s - cumulative_[i - 1]) / span : 0.0f;
    return lerp(samples_[i - 1], samples_[i], t);
}

}  // namespace motor
