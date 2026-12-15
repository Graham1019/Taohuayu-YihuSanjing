#include "ExecutableDirectory.h"
#include "ModelGeometry.h"
#include "BudAnchor.h"
#include <assimp/version.h>
#include <iostream>
#include <set>
#include <stdexcept>

#ifdef _WIN32
int wmain(int argc, wchar_t** argv)
#else
int main(int argc, char** argv)
#endif
{
    try {
        // 无参数使用可执行文件旁 assets；两个显式路径便于临时副本失败测试。
        if (argc != 1 && argc != 3)
            throw std::runtime_error("Usage: CGHomework1GeometryCheck [model.glb anchors.txt]");
        std::filesystem::path modelPath, anchorPath;
        if (argc == 3) {
            // 显式资源路径与程序定位无关，也允许从其他目录经 PATH 调用。
            modelPath = argv[1];
            anchorPath = argv[2];
        } else {
            const auto root = executableDirectory(argv[0]) / "assets";
            modelPath = root / "models/tree/3d_b2cde0e95ffc42e69389a8e2_1789761101592.glb";
            anchorPath = root / "config/tree_anchors.txt";
        }
        std::cout << "Assimp version=" << aiGetVersionMajor() << '.' << aiGetVersionMinor()
                  << '.' << aiGetVersionPatch() << std::endl;
        const auto geometry = loadModelGeometry(modelPath);
        std::size_t vertices = 0, indices = 0;
        for (const auto& mesh : geometry.meshes) {
            vertices += mesh.vertices.size();
            indices += mesh.indices.size();
        }
        constexpr const char* expected = "fb6b52c057cb5717";
        const auto actual = BudAnchors::geometrySignature(geometry.meshes);
        std::cout << "Geometry: meshes=" << geometry.meshes.size() << ", vertices=" << vertices
                  << ", indices=" << indices << ", triangles=" << indices/3
                  << "\nCalculated signature=" << actual << "\nExpected signature=" << expected << std::endl;
        if (actual != expected) throw std::runtime_error("Imported geometry signature mismatch: " + modelPath.u8string());
        const auto anchors = BudAnchors::load(anchorPath, geometry.meshes);
        if (anchors.size() != 15) throw std::runtime_error("Expected 15 anchors: " + anchorPath.u8string());
        std::set<unsigned> ids;
        for (const auto& anchor : anchors) ids.insert(anchor.id);
        for (unsigned id = 1; id <= 15; ++id)
            if (!ids.count(id)) throw std::runtime_error("Expected anchor IDs 1 through 15: " + anchorPath.u8string());
        std::cout << "Anchor IDs=";
        for (auto id : ids) std::cout << id << (id == 15 ? '\n' : ',');
        std::cout << "Geometry/anchors status=PASS; exit_status=0" << std::endl;
        return 0;
    } catch (const std::exception& error) {
        std::cerr << "Geometry check FAILED: " << error.what() << "\nexit_status=1" << std::endl;
        return 1;
    }
}
