#include <kit2d/scene.hpp>
#include <kit2d/sprite/CollisionMasks.hpp>

int main() {
    const auto masks = kit2d::CollisionMasks::fromJson(R"({"version":1,"sprites":{"sample":{}}})");
    return masks.getProfile("sample")->getName() == "sample" ? 0 : 1;
}
