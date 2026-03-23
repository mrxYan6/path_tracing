#include "path_tracer/io/obj_mtl_loader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace pt {

namespace {

struct FaceIndex {
    int vertex {-1};
    int texCoord {-1};
    int normal {-1};
};

std::string trim(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::vector<std::string> split(const std::string& value) {
    std::stringstream ss(value);
    std::vector<std::string> result;
    std::string token;
    while (ss >> token) {
        result.push_back(token);
    }
    return result;
}

int parseVertexIndex(const std::string& token, int vertexCount) {
    const int index = std::stoi(token);
    return index > 0 ? index - 1 : vertexCount + index;
}

int parseOptionalIndex(const std::string& token, int count) {
    if (token.empty()) {
        return -1;
    }
    const int index = parseVertexIndex(token, count);
    return index >= 0 && index < count ? index : -1;
}

FaceIndex parseFaceIndex(const std::string& token, int vertexCount, int texCoordCount, int normalCount) {
    FaceIndex index;
    const auto firstSlash = token.find('/');
    if (firstSlash == std::string::npos) {
        index.vertex = parseVertexIndex(token, vertexCount);
        return index;
    }

    index.vertex = parseVertexIndex(token.substr(0, firstSlash), vertexCount);
    const auto secondSlash = token.find('/', firstSlash + 1);
    if (secondSlash == std::string::npos) {
        index.texCoord = parseOptionalIndex(token.substr(firstSlash + 1), texCoordCount);
        return index;
    }

    index.texCoord = parseOptionalIndex(token.substr(firstSlash + 1, secondSlash - firstSlash - 1), texCoordCount);
    index.normal = parseOptionalIndex(token.substr(secondSlash + 1), normalCount);
    return index;
}

void loadMaterials(const std::filesystem::path& mtlPath,
                   std::unordered_map<std::string, Material>& materials,
                   std::vector<std::filesystem::path>& textures) {
    std::ifstream in(mtlPath);
    if (!in) {
        throw std::runtime_error("unable to open mtl file: " + mtlPath.string());
    }

    Material* current = nullptr;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        auto tokens = split(line);
        if (tokens.empty()) {
            continue;
        }
        if (tokens[0] == "newmtl" && tokens.size() >= 2) {
            const std::string materialName = trim(tokens[1]);
            current = &materials[materialName];
            current->name = materialName;
        } else if (current != nullptr && tokens[0] == "Kd" && tokens.size() >= 4) {
            current->kd = Color {std::stod(tokens[1]), std::stod(tokens[2]), std::stod(tokens[3])};
        } else if (current != nullptr && tokens[0] == "Ks" && tokens.size() >= 4) {
            current->ks = Color {std::stod(tokens[1]), std::stod(tokens[2]), std::stod(tokens[3])};
        } else if (current != nullptr && tokens[0] == "Ns" && tokens.size() >= 2) {
            current->ns = std::stod(tokens[1]);
        } else if (current != nullptr && tokens[0] == "d" && tokens.size() >= 2) {
            current->opacity = std::stod(tokens[1]);
        } else if (current != nullptr && tokens[0] == "Tr" && tokens.size() >= 2) {
            current->tr = std::stod(tokens[1]);
        } else if (current != nullptr && tokens[0] == "Ni" && tokens.size() >= 2) {
            current->ni = std::stod(tokens[1]);
        } else if (current != nullptr && tokens[0] == "map_Kd" && tokens.size() >= 2) {
            current->mapKd = mtlPath.parent_path() / tokens[1];
            textures.push_back(current->mapKd);
        } else if (current != nullptr && tokens[0] == "map_d" && tokens.size() >= 2) {
            current->mapD = mtlPath.parent_path() / tokens[1];
            textures.push_back(current->mapD);
        }
    }
}

}  // namespace

SceneGeometry loadSceneGeometry(const std::filesystem::path& objPath, const std::filesystem::path& mtlPath) {
    SceneGeometry geometry;
    loadMaterials(mtlPath, geometry.materials, geometry.textures);

    std::ifstream in(objPath);
    if (!in) {
        throw std::runtime_error("unable to open obj file: " + objPath.string());
    }

    std::vector<Point3> positions;
    std::vector<TexCoord> texCoords;
    std::vector<Vec3> normals;
    std::string currentMaterial;
    std::string line;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == '#') {
            continue;
        }
        auto tokens = split(line);
        if (tokens.empty()) {
            continue;
        }
        if (tokens[0] == "v" && tokens.size() >= 4) {
            positions.emplace_back(std::stod(tokens[1]), std::stod(tokens[2]), std::stod(tokens[3]));
        } else if (tokens[0] == "vt" && tokens.size() >= 3) {
            texCoords.push_back(TexCoord {std::stod(tokens[1]), std::stod(tokens[2])});
        } else if (tokens[0] == "vn" && tokens.size() >= 4) {
            normals.emplace_back(std::stod(tokens[1]), std::stod(tokens[2]), std::stod(tokens[3]));
        } else if (tokens[0] == "usemtl" && tokens.size() >= 2) {
            currentMaterial = trim(tokens[1]);
            if (!currentMaterial.empty() && !geometry.materials.contains(currentMaterial)) {
                geometry.materials[currentMaterial].name = currentMaterial;
            }
        } else if (tokens[0] == "f" && tokens.size() >= 4) {
            std::vector<FaceIndex> indices;
            indices.reserve(tokens.size() - 1);
            const auto tokenCount = int(tokens.size());
            const auto vertexCount = int(positions.size());
            const auto texCoordCount = int(texCoords.size());
            const auto normalCount = int(normals.size());
            for (int i = 1; i < tokenCount; ++i) {
                indices.push_back(parseFaceIndex(tokens[i], vertexCount, texCoordCount, normalCount));
            }
            const auto indexCount = int(indices.size());
            for (int i = 1; i + 1 < indexCount; ++i) {
                Triangle triangle;
                const FaceIndex& ia = indices[0];
                const FaceIndex& ib = indices[i];
                const FaceIndex& ic = indices[i + 1];
                triangle.a = positions.at(ia.vertex);
                triangle.b = positions.at(ib.vertex);
                triangle.c = positions.at(ic.vertex);
                triangle.materialName = currentMaterial;
                triangle.normal = faceNormal(triangle);
                if (ia.normal >= 0 && ib.normal >= 0 && ic.normal >= 0) {
                    triangle.na = normalized(normals.at(ia.normal));
                    triangle.nb = normalized(normals.at(ib.normal));
                    triangle.nc = normalized(normals.at(ic.normal));
                    triangle.hasVertexNormals = true;
                }
                if (ia.texCoord >= 0 && ib.texCoord >= 0 && ic.texCoord >= 0) {
                    triangle.ta = texCoords.at(ia.texCoord);
                    triangle.tb = texCoords.at(ib.texCoord);
                    triangle.tc = texCoords.at(ic.texCoord);
                    triangle.hasTexCoords = true;
                }
                geometry.triangles.push_back(triangle);
            }
        }
    }

    return geometry;
}

}  // namespace pt
