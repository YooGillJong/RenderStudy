#pragma once
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <tuple>
#include "mesh.h"

// S9에서 만든 OBJ 로더. 렌더러를 전혀 모르고 MeshData만 돌려준다.
//   지원: v / vt / vn / f (음수 번호, 빠진 vt·vn, 볼록 다각형), mtllib / usemtl의 Kd
//   좌표계: OBJ(오른손, 반시계 앞면, v가 아래에서 위) → D3D(왼손, 시계 앞면, v가 위에서 아래)

inline std::map<std::string, Vec3> LoadMtl(const std::filesystem::path& path)
{
    std::map<std::string, Vec3> colors;
    std::ifstream file(path);
    std::string line, word, current;
    while (std::getline(file, line))
    {
        std::istringstream in(line);
        if (!(in >> word)) continue;
        if (word == "newmtl") in >> current;
        else if (word == "Kd")
        {
            Vec3 c;
            in >> c.x >> c.y >> c.z;
            colors[current] = SrgbToLinear(c);
        }
    }
    return colors;
}

inline MeshData LoadObj(const std::filesystem::path& path, bool flipWinding = true)
{
    std::ifstream file(path);
    if (!file) throw std::runtime_error("OBJ 파일을 열 수 없음: " + path.string());

    std::vector<Vec3> positions, normals;
    std::vector<Vec2> uvs;
    std::map<std::string, Vec3> materials;
    MeshData mesh;
    mesh.parts.push_back({ 0, 0, { 0.6f, 0.6f, 0.6f } });

    struct Corner { int v = -1, t = -1, n = -1; };         // 0부터 세는 번호. -1 = 없음
    std::map<std::tuple<int, int, int>, uint32_t> known;   // (v, vt, vn) 조합 → 이미 만든 정점 번호

    int lineNumber = 0;
    // 1부터 세는 번호 → 0부터. 음수는 "지금까지 읽은 것의 끝에서부터"
    auto resolve = [&](const std::string& s, size_t count) {
        const int i = std::stoi(s);
        const int r = i > 0 ? i - 1 : int(count) + i;
        if (i == 0 || r < 0 || r >= int(count))
            throw std::runtime_error("OBJ " + std::to_string(lineNumber) + "번째 줄: 없는 번호 " + s);
        return r;
    };

    std::string line, word;
    while (std::getline(file, line))
    {
        ++lineNumber;
        std::istringstream in(line);                       // >>가 공백, 탭, \r을 모두 건너뛴다
        if (!(in >> word)) continue;

        if (word == "v")       { Vec3 p; in >> p.x >> p.y >> p.z; positions.push_back({ p.x, p.y, -p.z }); }   // 오른손 → 왼손
        else if (word == "vn") { Vec3 n; in >> n.x >> n.y >> n.z; normals.push_back(Normalize({ n.x, n.y, -n.z })); }
        else if (word == "vt") { Vec2 t; in >> t.x >> t.y; uvs.push_back({ t.x, 1 - t.y }); }                   // 위아래 뒤집기
        else if (word == "mtllib") { in >> word; materials = LoadMtl(path.parent_path() / word); }
        else if (word == "usemtl")
        {
            in >> word;
            const auto it = materials.find(word);
            const Vec3 color = it != materials.end() ? it->second : Vec3{ 0.6f, 0.6f, 0.6f };
            mesh.parts.push_back({ uint32_t(mesh.indices.size()), 0, color });    // 여기부터 새 재질
        }
        else if (word == "f")
        {
            std::vector<Corner> face;
            while (in >> word)                             // "v", "v/vt", "v//vn", "v/vt/vn"
            {
                Corner c;
                std::istringstream parts(word);
                std::string s;
                if (std::getline(parts, s, '/') && !s.empty()) c.v = resolve(s, positions.size());
                if (std::getline(parts, s, '/') && !s.empty()) c.t = resolve(s, uvs.size());
                if (std::getline(parts, s, '/') && !s.empty()) c.n = resolve(s, normals.size());
                if (c.v < 0) throw std::runtime_error("OBJ " + std::to_string(lineNumber) + "번째 줄: 위치 번호 없음");
                face.push_back(c);
            }
            for (size_t k = 1; k + 1 < face.size(); ++k)   // 다각형 → 삼각형 팬
            {
                Corner tri[3] = { face[0], face[k], face[k + 1] };
                // 법선이 없으면 면의 외적으로 만든다. 뒤집기 전 순서로는 왼손 좌표계에서 안쪽을 향하므로 부호를 바꾼다
                const Vec3 a = positions[tri[0].v], b = positions[tri[1].v], c = positions[tri[2].v];
                const Vec3 faceNormal = Normalize(Cross(c - a, b - a));
                if (flipWinding) std::swap(tri[1], tri[2]);   // z를 뒤집었어도 앞에서 보면 여전히 반시계 → 순서도 뒤집는다

                for (const Corner& corner : tri)
                {
                    const uint32_t next = uint32_t(mesh.vertices.size());
                    uint32_t index = next;
                    if (corner.n >= 0)      // 같은 (v, vt, vn) 조합이면 정점을 재사용
                        index = known.try_emplace({ corner.v, corner.t, corner.n }, next).first->second;
                    if (index == next)
                        mesh.vertices.push_back({ positions[corner.v],
                                                  corner.n >= 0 ? normals[corner.n] : faceNormal,
                                                  corner.t >= 0 ? uvs[corner.t] : Vec2{} });
                    mesh.indices.push_back(index);
                }
            }
        }
    }
    // 각 재질 구간의 길이를 채우고 빈 구간은 버린다
    std::vector<SubMesh> parts;
    for (size_t i = 0; i < mesh.parts.size(); ++i)
    {
        SubMesh p = mesh.parts[i];
        p.count = (i + 1 < mesh.parts.size() ? mesh.parts[i + 1].first : uint32_t(mesh.indices.size())) - p.first;
        if (p.count) parts.push_back(p);
    }
    mesh.parts = parts;
    return mesh;
}
