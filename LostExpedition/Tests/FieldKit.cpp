// Compile the real baked arrays without engine headers and validate every index.
#include <cassert>
#include <cstdint>
#include <iterator>
#include <set>
#include <string_view>
using uint32=std::uint32_t;
struct KitPoint { int X,Y,Z; };
struct KitFace { std::uint16_t A,B,C,Shade; };
struct KitMesh
{
    const char* Name;
    const KitPoint* Vertices;
    const KitFace* Faces;
    int Count,VertexCount;
};
#define TEXT(value) value
#define UE_ARRAY_COUNT(array) std::size(array)
#include "../Source/LostExpedition/FieldKitData.inl"

int main()
{
    std::set<std::string_view> names;
    for (const auto& mesh:Library)
    {
        assert(names.emplace(mesh.Name).second);
        assert(mesh.Count>0 && mesh.VertexCount>0);
        for (int i=0;i<mesh.Count;++i)
        {
            const auto& face=mesh.Faces[i];
            assert(face.Shade<std::size(Palette));
            for (auto id:{face.A,face.B,face.C}) assert(id<mesh.VertexCount);
        }
    }
    assert(names.size()==54);
}
