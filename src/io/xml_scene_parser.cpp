#include "path_tracer/io/xml_scene_parser.h"

#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace pt {

namespace {

std::string trimCopy(const std::string& value) {
    const auto begin = value.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return {};
    }
    const auto end = value.find_last_not_of(" \t\r\n");
    return value.substr(begin, end - begin + 1);
}

std::unordered_map<std::string, std::string> parseAttributes(const std::string& line) {
    static const std::regex pattern("([A-Za-z0-9_:-]+)\\s*=\\s*\"([^\"]*)\"");
    std::unordered_map<std::string, std::string> attributes;
    for (std::sregex_iterator it(line.begin(), line.end(), pattern), end; it != end; ++it) {
        attributes[(*it)[1].str()] = (*it)[2].str();
    }
    return attributes;
}

double parseDouble(const std::unordered_map<std::string, std::string>& attrs, const std::string& key) {
    auto it = attrs.find(key);
    if (it == attrs.end()) {
        throw std::runtime_error("missing attribute: " + key);
    }
    return std::stod(it->second);
}

Vec3 parseVectorAttributes(const std::unordered_map<std::string, std::string>& attrs) {
    return Vec3 {
        parseDouble(attrs, "x"),
        parseDouble(attrs, "y"),
        parseDouble(attrs, "z"),
    };
}

Color parseRgb(const std::string& value) {
    std::stringstream ss(value);
    std::string token;
    std::vector<double> channels;
    while (std::getline(ss, token, ',')) {
        std::stringstream channel(token);
        double number = 0.0;
        channel >> number;
        channels.push_back(number);
    }
    if (channels.size() != 3) {
        throw std::runtime_error("expected 3 radiance channels");
    }
    return Color {channels[0], channels[1], channels[2]};
}

}  // namespace

SceneDescription parseSceneDescription(const std::filesystem::path& xmlPath) {
    std::ifstream in(xmlPath);
    if (!in) {
        throw std::runtime_error("unable to open scene xml: " + xmlPath.string());
    }

    SceneDescription description;
    std::string line;
    while (std::getline(in, line)) {
        if (line.find("<camera") != std::string::npos) {
            auto attrs = parseAttributes(line);
            description.camera.width = int(parseDouble(attrs, "width"));
            description.camera.height = int(parseDouble(attrs, "height"));
            description.camera.fovXDegrees = parseDouble(attrs, "fovx");
        } else if (line.find("<eye") != std::string::npos) {
            description.camera.eye = parseVectorAttributes(parseAttributes(line));
        } else if (line.find("<lookat") != std::string::npos) {
            description.camera.lookAt = parseVectorAttributes(parseAttributes(line));
        } else if (line.find("<up") != std::string::npos) {
            description.camera.up = parseVectorAttributes(parseAttributes(line));
        } else if (line.find("<light") != std::string::npos) {
            auto attrs = parseAttributes(line);
            LightBinding light;
            light.materialName = trimCopy(attrs.at("mtlname"));
            light.radiance = parseRgb(attrs.at("radiance"));
            description.lights.push_back(light);
        }
    }

    return description;
}

}  // namespace pt
