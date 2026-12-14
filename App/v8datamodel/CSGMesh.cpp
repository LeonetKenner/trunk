/* Copyright 2014 ROBLOX Corporation, All Rights Reserved */
#include "stdafx.h"

#include "v8datamodel/CSGMesh.h"

#include "v8world/TriangleMesh.h"

#include "util/Lcmrand.h"

#include <algorithm>
#include <fstream>
#include <streambuf>
#include <sstream>

#include "VMProtectSDK.h"
#include "util/MD5Hasher.h"

FASTFLAGVARIABLE(FixGlowingCSG, true)

using namespace G3D;

#ifndef CSG_KERNEL_OLD

namespace RBX {

namespace {
CSGMeshFactory *csgMeshFactory = 0;
}

void CSGMeshFactory::set(CSGMeshFactory* factory)
{
    csgMeshFactory = factory;
}

CSGMeshFactory* CSGMeshFactory::singleton()
{
    if (csgMeshFactory)
        return csgMeshFactory;

    static CSGMeshFactory* meshFactory = new CSGMeshFactory;
    return meshFactory;
}

CSGMesh* CSGMeshFactory::createMesh()
{
    return new CSGMesh;
}

CSGMesh::CSGMesh()
    : version(2)
    , brepVersion(1)
    , badMesh(false)
{
}

CSGMesh::~CSGMesh()
{
}

void CSGMesh::clearMesh()
{
    vertices.clear();
    indices.clear();
}

//////////////////////////////////////////////////////////////////////
// The below code is to provide a first line of defense against expert users
// injecting random data or their own data into the geometry stream.
// It is not expected to completely prevent attempts at injection but
// it will slow down the process so that we can move the generation of
// the mesh to a service on a server.
///////////////////////////////////////////////////////////////////////

namespace {

void generateRandomString(char *s, const size_t len)
{
    for (size_t i = 0; i < len; ++i)
    {
        s[i] = (char)rand();
    }
}

}

const size_t saltSize = 16;
const size_t hashSize = 16;

std::string CSGMesh::createHash(const std::string saltIn) const
{
	VMProtectBeginMutation("17");

    const size_t verticesSize = vertices.size() * sizeof(CSGVertex);
    const size_t indicesSize = indices.size() * sizeof(unsigned int);
    size_t buffSize = verticesSize + indicesSize + saltSize;
    
    std::vector<unsigned char> byteBuffer(buffSize);
    std::vector<char> hash(saltSize + hashSize);
    
    std::string salt = saltIn;

    if (salt.empty())
    {
        salt.resize(saltSize);
        generateRandomString(&salt[0], salt.size());
    }

    size_t copyOffset = 0;
    memcpy(&byteBuffer[copyOffset], &vertices[0], verticesSize);

    copyOffset += verticesSize;
    memcpy(&byteBuffer[copyOffset], &indices[0], indicesSize);

    copyOffset += indicesSize;
    memcpy(&byteBuffer[copyOffset], salt.c_str(), salt.size());

    LcmRand randGen;
    for (size_t i = 0; i < buffSize; i++)
    {
        std::swap(byteBuffer[i], byteBuffer[randGen.value() % buffSize]);
    }
    
  	boost::scoped_ptr<RBX::MD5Hasher> hasher(RBX::MD5Hasher::create());
    hasher->addData((const char*)&byteBuffer[0], byteBuffer.size());

    memcpy(&hash[0], hasher->toString().c_str(), hashSize);
    memcpy(&hash[hashSize], salt.c_str(), saltSize);

    std::string hashStr(&hash[0], hashSize + saltSize);

    VMProtectEnd();

    return hashStr;
}

void CSGMesh::computeDecalRemap()
{
    if (!FFlag::FixGlowingCSG) return;

    for (unsigned i = 0; i < 6; ++i)
    {
        decalVertexRemap[i].clear();
        decalIndexRemap[i].clear();
    }

    std::vector<unsigned> tmpTranslation;
    tmpTranslation.resize(vertices.size());

    for (unsigned vi = 0; vi < vertices.size(); ++vi)
    {
        unsigned face = vertices[vi].extra.r > 0 ? (vertices[vi].extra.r - 1) : 0;
        if (face >= 6) face = 0;
        decalVertexRemap[face].push_back(vi);
        tmpTranslation[vi] = decalVertexRemap[face].size() - 1;
    }

    for (unsigned ii = 0; ii < indices.size(); ++ii)
    {
        unsigned face = vertices[indices[ii]].extra.r > 0 ? (vertices[indices[ii]].extra.r - 1) : 0;
        if (face >= 6) face = 0;
        decalIndexRemap[face].push_back(tmpTranslation[indices[ii]]);
    }
}

void xorBuffer(std::string& buffer)
{
    const size_t basicEncryptionKeySize = 31;
    
    LcmRand randGen;
    std::string basicEncryptionKey;
    basicEncryptionKey.resize(basicEncryptionKeySize);

    for (size_t i =0; i < basicEncryptionKey.size(); i++)
        basicEncryptionKey[i] = randGen.value() % CHAR_MAX;

    for (size_t i = 0; i < buffer.size(); i++)
        buffer[i] = buffer[i] ^ basicEncryptionKey[i % basicEncryptionKey.size()];
}

std::string headerTag("CSGMDL");

std::string CSGMesh::toBinaryString() const
{
	std::stringstream stream;
    
    stream.write(headerTag.c_str(), headerTag.size());

    stream.write(reinterpret_cast<const char*>(&version), sizeof(version));

    std::string hash = createHash();

    stream.write(reinterpret_cast<const char*>(hash.c_str()), hashSize + saltSize);

    unsigned int numVertices = vertices.size();
    unsigned int vertexStride = sizeof(CSGVertex);
    stream.write(reinterpret_cast<const char*>(&numVertices), sizeof(unsigned int));
    stream.write(reinterpret_cast<const char*>(&vertexStride), sizeof(unsigned int));
    stream.write(reinterpret_cast<const char*>(&vertices[0]), vertexStride * numVertices);

    unsigned int numIndices = indices.size();
    stream.write(reinterpret_cast<const char*>(&numIndices), sizeof(unsigned int));
    stream.write(reinterpret_cast<const char*>(&indices[0]), sizeof(unsigned int) * numIndices);
    
    std::string buffer(stream.str().c_str(), stream.str().size());

    xorBuffer(buffer);

    return buffer;
}

std::string CSGMesh::toBinaryStringForPhysics() const
{
	std::vector<btVector3> vertexPositions;
	for (unsigned int i = 0; i < vertices.size(); i++)
		vertexPositions.push_back(btVector3(vertices[i].pos.x, vertices[i].pos.y, vertices[i].pos.z));

	return TriangleMesh::generateStaticMeshData(indices, vertexPositions);
}

bool CSGMesh::fromBinaryString(const std::string& str)
{
    if (str.size() < headerTag.size() + sizeof(int))
        return false;

    std::string headerProbe(str.substr(0, headerTag.size() + sizeof(int)));
    bool wasEncrypted = (headerProbe.compare(0, headerTag.size(), headerTag) != 0);
    if (wasEncrypted)
        xorBuffer(headerProbe);

    if (headerProbe.compare(0, headerTag.size(), headerTag) != 0)
        return false;

    int fileVersion = 0;
    memcpy(&fileVersion, headerProbe.data() + headerTag.size(), sizeof(int));
    version = fileVersion;
    badMesh = false;

    if (fileVersion == 5)
    {
        // CSGMDL v5: only the 10-byte magic is XOR-obfuscated; the payload is raw little-endian.
        std::string payload = str.substr(headerTag.size() + sizeof(int));
        std::stringstream stream(payload);

        auto readU8 = [&](uint8_t& out) -> bool {
            return static_cast<bool>(stream.read(reinterpret_cast<char*>(&out), sizeof(out)));
        };
        auto readU16 = [&](uint16_t& out) -> bool {
            return static_cast<bool>(stream.read(reinterpret_cast<char*>(&out), sizeof(out)));
        };
        auto readU32 = [&](uint32_t& out) -> bool {
            return static_cast<bool>(stream.read(reinterpret_cast<char*>(&out), sizeof(out)));
        };
        auto dequantize = [](int16_t v) -> float {
            int16_t s = static_cast<int16_t>(static_cast<uint16_t>(v) - 0x7FFF);
            return static_cast<float>(s) / 32767.0f;
        };

        uint16_t posCount = 0;
        if (!readU16(posCount)) return false;
        std::vector<Vector3> positions(posCount);
        for (uint16_t i = 0; i < posCount; ++i)
        {
            float xyz[3];
            if (!stream.read(reinterpret_cast<char*>(xyz), sizeof(xyz))) return false;
            positions[i] = Vector3(xyz[0], xyz[1], xyz[2]);
        }

        uint16_t normalsCount = 0;
        uint32_t normalsLen = 0;
        if (!readU16(normalsCount) || !readU32(normalsLen)) return false;
        std::vector<Vector3> normals(normalsCount);
        for (uint16_t i = 0; i < normalsCount; ++i)
        {
            int16_t xyz[3];
            if (!stream.read(reinterpret_cast<char*>(xyz), sizeof(xyz))) return false;
            normals[i] = Vector3(dequantize(xyz[0]), dequantize(xyz[1]), dequantize(xyz[2]));
        }

        uint16_t colorCount = 0;
        if (!readU16(colorCount)) return false;
        std::vector<Color4uint8> colors(colorCount);
        for (uint16_t i = 0; i < colorCount; ++i)
        {
            uint8_t rgba[4];
            if (!stream.read(reinterpret_cast<char*>(rgba), sizeof(rgba))) return false;
            colors[i] = Color4uint8(rgba[0], rgba[1], rgba[2], rgba[3]);
        }

        uint16_t normalIdCount = 0;
        if (!readU16(normalIdCount)) return false;
        std::vector<uint8_t> normalIds(normalIdCount);
        if (normalIdCount > 0 && !stream.read(reinterpret_cast<char*>(&normalIds[0]), normalIdCount))
            return false;

        uint16_t texCount = 0;
        if (!readU16(texCount)) return false;
        std::vector<Vector2> texCoords(texCount);
        for (uint16_t i = 0; i < texCount; ++i)
        {
            float uv[2];
            if (!stream.read(reinterpret_cast<char*>(uv), sizeof(uv))) return false;
            texCoords[i] = Vector2(uv[0], uv[1]);
        }

        uint16_t tangentsCount = 0;
        uint32_t tangentsLen = 0;
        if (!readU16(tangentsCount) || !readU32(tangentsLen)) return false;
        std::vector<Vector3> tangents(tangentsCount);
        for (uint16_t i = 0; i < tangentsCount; ++i)
        {
            int16_t xyz[3];
            if (!stream.read(reinterpret_cast<char*>(xyz), sizeof(xyz))) return false;
            tangents[i] = Vector3(dequantize(xyz[0]), dequantize(xyz[1]), dequantize(xyz[2]));
        }

        uint32_t faceIndexCount = 0;
        uint32_t faceDataLen = 0;
        if (!readU32(faceIndexCount) || !readU32(faceDataLen)) return false;
        if (faceIndexCount > 6000000 || faceDataLen > 24000000) return false;
        std::vector<uint8_t> faceData(faceDataLen);
        if (faceDataLen > 0 && !stream.read(reinterpret_cast<char*>(&faceData[0]), faceDataLen))
            return false;

        uint8_t rangeMarkerCount = 0;
        if (!readU8(rangeMarkerCount)) return false;
        std::vector<uint32_t> rangeMarkers(rangeMarkerCount);
        if (rangeMarkerCount > 0 && !stream.read(reinterpret_cast<char*>(&rangeMarkers[0]), rangeMarkerCount * sizeof(uint32_t)))
            return false;

        std::vector<unsigned int> allIndices;
        allIndices.reserve(faceIndexCount);
        uint32_t indexOut = 0;
        size_t p = 0;
        for (uint32_t i = 0; i < faceIndexCount; ++i)
        {
            if (p >= faceData.size()) return false;
            uint8_t v0 = faceData[p++];
            int32_t offset = 0;
            if (v0 < 64)
            {
                offset = static_cast<int32_t>(v0);
            }
            else if (v0 < 128)
            {
                offset = static_cast<int32_t>(v0) - 128;
            }
            else
            {
                if (p + 2 > faceData.size()) return false;
                uint8_t v1 = faceData[p++];
                uint8_t v2 = faceData[p++];
                offset = static_cast<int32_t>(static_cast<uint32_t>(v2) |
                    (static_cast<uint32_t>(v1) << 8) |
                    (static_cast<uint32_t>(v0 - 128) << 16));
            }
            indexOut = static_cast<uint32_t>(static_cast<int32_t>(indexOut) + offset);
            allIndices.push_back(indexOut & 0x007FFFFF);
        }

        if (rangeMarkers.size() >= 2)
        {
            uint32_t start = std::min<uint32_t>(rangeMarkers[0], static_cast<uint32_t>(allIndices.size()));
            uint32_t end = (rangeMarkers.size() >= 3)
                ? std::min<uint32_t>(rangeMarkers[1], static_cast<uint32_t>(allIndices.size()))
                : static_cast<uint32_t>(allIndices.size());
            if (end < start) end = start;
            indices.assign(allIndices.begin() + start, allIndices.begin() + end);
        }
        else
        {
            indices = std::move(allIndices);
        }

        vertices.resize(posCount);
        for (uint16_t i = 0; i < posCount; ++i)
        {
            CSGVertex& v = vertices[i];
            memset(&v, 0, sizeof(CSGVertex));
            v.pos = positions[i];
            v.normal = (i < normals.size()) ? normals[i] : Vector3::unitY();
            v.color = (i < colors.size()) ? colors[i] : Color4uint8(255, 255, 255, 255);
            uint8_t nid = (i < normalIds.size()) ? normalIds[i] : 1;
            v.extra = Color4uint8(nid, 0, 0, 0);
            v.uv = (i < texCoords.size()) ? texCoords[i] : Vector2::zero();
            v.tangent = (i < tangents.size()) ? tangents[i] : Vector3::unitX();
        }
    }
    else if (fileVersion == 2 || fileVersion == 3 || fileVersion == 4)
    {
        std::string buffer(str.c_str(), str.size());
        if (wasEncrypted)
            xorBuffer(buffer);

        std::stringstream stream(buffer);
        stream.ignore(headerTag.size() + sizeof(int));

        std::string hash;
        hash.resize(hashSize + saltSize);
        stream.read(reinterpret_cast<char*>(&hash[0]), hashSize + saltSize);
        
        unsigned int numVertices = 0;
        unsigned int vertexStride = 0;
        stream.read(reinterpret_cast<char*>(&numVertices), sizeof(unsigned int));
        stream.read(reinterpret_cast<char*>(&vertexStride), sizeof(unsigned int));

        if (vertexStride == 0 || numVertices > 2000000)
            return false;

        vertices.resize(numVertices);
        if (vertexStride == sizeof(CSGVertex))
        {
            if (numVertices > 0)
                stream.read(reinterpret_cast<char*>(&vertices[0]), vertexStride * numVertices);
        }
        else
        {
            std::vector<char> raw(vertexStride);
            for (unsigned int i = 0; i < numVertices; ++i)
            {
                stream.read(&raw[0], vertexStride);
                size_t copyBytes = std::min<size_t>(vertexStride, sizeof(CSGVertex));
                memset(&vertices[i], 0, sizeof(CSGVertex));
                memcpy(&vertices[i], &raw[0], copyBytes);
            }
        }

        unsigned int numIndices = 0;
        stream.read(reinterpret_cast<char*>(&numIndices), sizeof(unsigned int));
        if (numIndices > 6000000)
            return false;
        indices.resize(numIndices);
        if (numIndices > 0)
            stream.read(reinterpret_cast<char*>(&indices[0]), sizeof(unsigned int) * numIndices);
    }
    else
    {
        return false;
    }

    computeDecalRemap();
    
	return true;
}

void CSGMesh::set(const std::vector<CSGVertex>& verticesIn, const std::vector<unsigned int>& indicesIn)
{
    vertices = verticesIn;
    indices = indicesIn;
}

CSGMesh* CSGMesh::clone() const
{
    CSGMesh* mesh = new CSGMesh(*this);
    return mesh;
}

void CSGVertex::generateUv()
{
    switch (extra.r)
	{
    case CSGVertex::UV_BOX_X:
        uv = Vector2(-pos.z, -pos.y);
        break;
	case CSGVertex::UV_BOX_X_NEG:
        uv = Vector2(pos.z, -pos.y);
        break;
	case CSGVertex::UV_BOX_Y:
        uv = Vector2(-pos.x, -pos.z);
        break;
	case CSGVertex::UV_BOX_Y_NEG:
        uv = Vector2(pos.x, -pos.z);
        break;
	case CSGVertex::UV_BOX_Z:
        uv = Vector2(pos.x, -pos.y);
        break;
	case CSGVertex::UV_BOX_Z_NEG:
        uv = Vector2(-pos.x, -pos.y);
        break;                       
    }
}

Vector2 CSGVertex::generateUv(const Vector3& posIn) const
{
    Vector2 uvResult;

    switch (extra.r)
	{
    case CSGVertex::NO_UV_GENERATION:
        uvResult = uv;
        break;
    case CSGVertex::UV_BOX_X:
        uvResult = Vector2(-posIn.z, -posIn.y);
        break;
	case CSGVertex::UV_BOX_X_NEG:
        uvResult = Vector2(posIn.z, -posIn.y);
        break;
	case CSGVertex::UV_BOX_Y:
        uvResult = Vector2(-posIn.x, -posIn.z);
        break;
	case CSGVertex::UV_BOX_Y_NEG:
        uvResult = Vector2(posIn.x, -posIn.z);
        break;
	case CSGVertex::UV_BOX_Z:
        uvResult = Vector2(posIn.x, -posIn.y);
        break;
	case CSGVertex::UV_BOX_Z_NEG:
        uvResult = Vector2(-posIn.x, -posIn.y);
        break;                       
    }
    return uvResult;
}

bool CSGMesh::isNotEmpty() const
{
	if ((getVertices().size() > 0) && (getIndices().size() > 0))
		return true;

	return false;
}

} // namespace RBX

#endif
