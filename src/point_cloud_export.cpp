#include "point_cloud_export.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr std::size_t kFloatsPerVertex = 6;

int color_byte(float value){
    const float clamped = std::clamp(value, 0.0f, 1.0f);
    return static_cast<int>(std::lround(clamped * 255.0f));
}

} 

bool export_point_cloud(const std::string& path, const std::vector<float>& vertices){
    FILE* file = std::fopen(path.c_str(), "w");
    if(file == nullptr){
        std::fprintf(stderr, "could not open %s for writing\n", path.c_str());
        return false;
    }

    const std::size_t count = vertices.size() / kFloatsPerVertex;
    std::fprintf(file, "ply\n");
    std::fprintf(file, "format ascii 1.0\n");
    std::fprintf(file, "element vertex %zu\n", count);
    std::fprintf(file, "property float x\n");
    std::fprintf(file, "property float y\n");
    std::fprintf(file, "property float z\n");
    std::fprintf(file, "property uchar red\n");
    std::fprintf(file, "property uchar green\n");
    std::fprintf(file, "property uchar blue\n");
    std::fprintf(file, "end_header\n");

    for(std::size_t i = 0; i < count; ++i){
        const std::size_t offset = i * kFloatsPerVertex;
        std::fprintf(file, "%.6f %.6f %.6f %d %d %d\n",
                     vertices[offset],
                     vertices[offset + 1],
                     vertices[offset + 2],
                     color_byte(vertices[offset + 3]),
                     color_byte(vertices[offset + 4]),
                     color_byte(vertices[offset + 5]));
    }

    std::fclose(file);
    std::printf("exported %zu points to %s\n", count, path.c_str());
    return true;
}
