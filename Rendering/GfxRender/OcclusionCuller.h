#pragma once

#include "util/Extents.h"
#include "util/G3DCore.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace RBX
{
namespace Graphics
{

struct OccluderBox
{
    CoordinateFrame cframe;
    Vector3 halfSize;
    float score;
};

class OcclusionCuller
{
public:
    static const int kWidth = 96;
    static const int kHeight = 54;
    static const int kMaxOccluders = 48;

    void beginFrame()
    {
        std::fill(mip0, mip0 + kWidth * kHeight, 1.0f);
    }

    void rasterizeBox(const OccluderBox& box, const Matrix4& viewProj, const Vector3& camPos)
    {
        // Local box vertices: (+/-hx, +/-hy, +/-hz)
        const float hx = box.halfSize.x;
        const float hy = box.halfSize.y;
        const float hz = box.halfSize.z;

        static const Vector3 faceNormals[6] = {
            Vector3( 1,  0,  0),
            Vector3(-1,  0,  0),
            Vector3( 0,  1,  0),
            Vector3( 0, -1,  0),
            Vector3( 0,  0,  1),
            Vector3( 0,  0, -1),
        };

        static const int faceCorners[6][4][3] = {
            { { 1, -1, -1}, { 1,  1, -1}, { 1,  1,  1}, { 1, -1,  1} }, // +X
            { {-1, -1,  1}, {-1,  1,  1}, {-1,  1, -1}, {-1, -1, -1} }, // -X
            { {-1,  1, -1}, {-1,  1,  1}, { 1,  1,  1}, { 1,  1, -1} }, // +Y
            { {-1, -1,  1}, {-1, -1, -1}, { 1, -1, -1}, { 1, -1,  1} }, // -Y
            { {-1, -1,  1}, { 1, -1,  1}, { 1,  1,  1}, {-1,  1,  1} }, // +Z
            { { 1, -1, -1}, {-1, -1, -1}, {-1,  1, -1}, { 1,  1, -1} }, // -Z
        };

        const float faceOffsets[6] = { hx, hx, hy, hy, hz, hz };

        for (int f = 0; f < 6; ++f)
        {
            Vector3 worldNormal = box.cframe.rotation * faceNormals[f];
            Vector3 faceCenter = box.cframe.translation + worldNormal * faceOffsets[f];

            // Backface cull in world space
            if ((camPos - faceCenter).dot(worldNormal) <= 0.0f)
                continue;

            Vector4 clipVerts[8];
            for (int i = 0; i < 4; ++i)
            {
                Vector3 localPos(
                    faceCorners[f][i][0] * hx,
                    faceCorners[f][i][1] * hy,
                    faceCorners[f][i][2] * hz);
                Vector3 worldPos = box.cframe.pointToWorldSpace(localPos);
                clipVerts[i] = viewProj * Vector4(worldPos, 1.0f);
            }

            // Clip polygon against near plane (w >= 0.05f)
            Vector4 clipped[8];
            int clippedCount = clipNearPlane(clipVerts, 4, clipped, 0.05f);
            if (clippedCount < 3)
                continue;

            Vector3 screenVerts[8];
            for (int i = 0; i < clippedCount; ++i)
            {
                float invW = 1.0f / clipped[i].w;
                screenVerts[i].x = (clipped[i].x * invW * 0.5f + 0.5f) * float(kWidth);
                screenVerts[i].y = (clipped[i].y * invW * 0.5f + 0.5f) * float(kHeight);
                screenVerts[i].z = std::max(0.0f, std::min(1.0f, clipped[i].z * invW));
            }

            for (int k = 1; k + 1 < clippedCount; ++k)
            {
                rasterizeTriangle(screenVerts[0], screenVerts[k], screenVerts[k + 1]);
            }
        }
    }

    void buildHierarchy()
    {
        downsampleMax(mip0, 96, 54, mip1, 48, 27);
        downsampleMax(mip1, 48, 27, mip2, 24, 14);
        downsampleMax(mip2, 24, 14, mip3, 12, 7);
    }

    bool isOccluded(const Extents& bounds, const Matrix4& viewProj, const Vector3& camPos) const
    {
        if (bounds.isNull())
            return false;

        // Expand slightly around camera so we never cull anything touching the camera
        Vector3 minC = bounds.min();
        Vector3 maxC = bounds.max();
        if (camPos.x >= minC.x - 1.0f && camPos.x <= maxC.x + 1.0f &&
            camPos.y >= minC.y - 1.0f && camPos.y <= maxC.y + 1.0f &&
            camPos.z >= minC.z - 1.0f && camPos.z <= maxC.z + 1.0f)
        {
            return false;
        }

        float minX = 1e9f, maxX = -1e9f;
        float minY = 1e9f, maxY = -1e9f;
        float minZ = 1.0f;

        for (int i = 0; i < 8; ++i)
        {
            Vector3 corner(
                (i & 1) ? maxC.x : minC.x,
                (i & 2) ? maxC.y : minC.y,
                (i & 4) ? maxC.z : minC.z);
            Vector4 clip = viewProj * Vector4(corner, 1.0f);

            // Conservatively visible if any corner crosses the near plane
            if (clip.w <= 0.05f)
                return false;

            float invW = 1.0f / clip.w;
            float sx = (clip.x * invW * 0.5f + 0.5f) * float(kWidth);
            float sy = (clip.y * invW * 0.5f + 0.5f) * float(kHeight);
            float sz = clip.z * invW;

            minX = std::min(minX, sx);
            maxX = std::max(maxX, sx);
            minY = std::min(minY, sy);
            maxY = std::max(maxY, sy);
            minZ = std::min(minZ, sz);
        }

        if (maxX < 0.0f || minX >= float(kWidth) || maxY < 0.0f || minY >= float(kHeight))
            return false;

        // Conservative bias so coplanar/touching objects are never falsely occluded
        minZ -= 0.0005f;
        if (minZ <= 0.0f)
            return false;

        int ix0 = std::max(0, std::min(kWidth - 1, int(std::floor(minX))));
        int ix1 = std::max(0, std::min(kWidth - 1, int(std::floor(maxX))));
        int iy0 = std::max(0, std::min(kHeight - 1, int(std::floor(minY))));
        int iy1 = std::max(0, std::min(kHeight - 1, int(std::floor(maxY))));

        if ((ix1 - ix0) <= 3 && (iy1 - iy0) <= 3)
            return testMip(mip0, 96, ix0, ix1, iy0, iy1, minZ);

        int x1_0 = ix0 >> 1, x1_1 = std::min(47, ix1 >> 1);
        int y1_0 = iy0 >> 1, y1_1 = std::min(26, iy1 >> 1);
        if ((x1_1 - x1_0) <= 3 && (y1_1 - y1_0) <= 3)
            return testMip(mip1, 48, x1_0, x1_1, y1_0, y1_1, minZ);

        int x2_0 = ix0 >> 2, x2_1 = std::min(23, ix1 >> 2);
        int y2_0 = iy0 >> 2, y2_1 = std::min(13, iy1 >> 2);
        if ((x2_1 - x2_0) <= 3 && (y2_1 - y2_0) <= 3)
            return testMip(mip2, 24, x2_0, x2_1, y2_0, y2_1, minZ);

        int x3_0 = ix0 >> 3, x3_1 = std::min(11, ix1 >> 3);
        int y3_0 = iy0 >> 3, y3_1 = std::min(6, iy1 >> 3);
        return testMip(mip3, 12, x3_0, x3_1, y3_0, y3_1, minZ);
    }

    static bool isTooSmallPerspective(const Extents& bounds, const Vector3& camPos, float projYScale, unsigned int viewHeight, float minDiameterPixels)
    {
        if (bounds.isNull() || viewHeight == 0 || projYScale <= 0.0f)
            return false;

        Vector3 size = bounds.size();
        float radiusSq = 0.25f * size.squaredLength();
        float distSq = (bounds.center() - camPos).squaredLength();

        if (distSq <= radiusSq * 2.25f)
            return false;

        float scale = projYScale * float(viewHeight);
        float diamPxSq = (radiusSq * scale * scale) / distSq;
        return diamPxSq < (minDiameterPixels * minDiameterPixels);
    }

private:
    float mip0[96 * 54];
    float mip1[48 * 27];
    float mip2[24 * 14];
    float mip3[12 * 7];

    static int clipNearPlane(const Vector4* inVerts, int inCount, Vector4* outVerts, float nearW)
    {
        int outCount = 0;
        for (int i = 0; i < inCount; ++i)
        {
            const Vector4& curr = inVerts[i];
            const Vector4& prev = inVerts[(i + inCount - 1) % inCount];
            bool currIn = curr.w >= nearW;
            bool prevIn = prev.w >= nearW;

            if (currIn != prevIn)
            {
                float denom = curr.w - prev.w;
                float t = (std::fabs(denom) > 1e-6f) ? ((nearW - prev.w) / denom) : 0.0f;
                outVerts[outCount++] = prev + (curr - prev) * t;
            }

            if (currIn)
                outVerts[outCount++] = curr;
        }
        return outCount;
    }

    static float edge2D(const Vector3& a, const Vector3& b, float px, float py)
    {
        return (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
    }

    void rasterizeTriangle(Vector3 v0, Vector3 v1, Vector3 v2)
    {
        float area2 = edge2D(v0, v1, v2.x, v2.y);
        if (std::fabs(area2) < 1e-4f)
            return;

        if (area2 < 0.0f)
        {
            std::swap(v1, v2);
            area2 = -area2;
        }

        float invArea = 1.0f / area2;

        int minX = std::max(0, int(std::floor(std::min(v0.x, std::min(v1.x, v2.x)))));
        int maxX = std::min(kWidth - 1, int(std::floor(std::max(v0.x, std::max(v1.x, v2.x)))));
        int minY = std::max(0, int(std::floor(std::min(v0.y, std::min(v1.y, v2.y)))));
        int maxY = std::min(kHeight - 1, int(std::floor(std::max(v0.y, std::max(v1.y, v2.y)))));

        for (int y = minY; y <= maxY; ++y)
        {
            float py = float(y) + 0.5f;
            float* row = mip0 + y * kWidth;

            for (int x = minX; x <= maxX; ++x)
            {
                float px = float(x) + 0.5f;

                float w0 = edge2D(v1, v2, px, py);
                if (w0 < 0.0f) continue;
                float w1 = edge2D(v2, v0, px, py);
                if (w1 < 0.0f) continue;
                float w2 = edge2D(v0, v1, px, py);
                if (w2 < 0.0f) continue;

                float z = (w0 * v0.z + w1 * v1.z + w2 * v2.z) * invArea;
                if (z < row[x])
                    row[x] = z;
            }
        }
    }

    static void downsampleMax(const float* src, int sw, int sh, float* dst, int dw, int dh)
    {
        for (int y = 0; y < dh; ++y)
        {
            int sy0 = y * 2;
            int sy1 = std::min(sh - 1, sy0 + 1);
            const float* row0 = src + sy0 * sw;
            const float* row1 = src + sy1 * sw;
            float* outRow = dst + y * dw;

            for (int x = 0; x < dw; ++x)
            {
                int sx0 = x * 2;
                int sx1 = std::min(sw - 1, sx0 + 1);
                float d0 = std::max(row0[sx0], row0[sx1]);
                float d1 = std::max(row1[sx0], row1[sx1]);
                outRow[x] = std::max(d0, d1);
            }
        }
    }

    static bool testMip(const float* mip, int mw, int x0, int x1, int y0, int y1, float minZ)
    {
        for (int y = y0; y <= y1; ++y)
        {
            const float* row = mip + y * mw;
            for (int x = x0; x <= x1; ++x)
            {
                if (row[x] >= minZ)
                    return false;
            }
        }
        return true;
    }
};

}
}
