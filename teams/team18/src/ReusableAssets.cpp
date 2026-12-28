#include "ReusableAssets.h"

#include <algorithm>

#include <citylab/CityLab.h>

#include "CustomShapes.h"
#include "TerminalAnimation.h"

namespace team18 {
namespace {

using namespace citylab;

void drawBoxAt(float x, float yBase, float z, float w, float h, float d) {
    glPushMatrix();
    glTranslatef(x, yBase + h * 0.5f, z);
    shapes::box(w, h, d);
    glPopMatrix();
}

constexpr float kBusPi = 3.14159265358979323846f;
constexpr float kBusHalfW = 1.38f;
constexpr float kBusWallT = 0.08f;
constexpr float kBusSkirtBotY = 0.34f;
constexpr float kBusSkirtTopY = 1.28f;
constexpr float kBusCabinFloorY = 1.12f;
constexpr float kBusWinBotY = 1.44f;
constexpr float kBusWinTopY = 2.60f;
constexpr float kBusCantrailY = 2.84f;
constexpr float kBusRoofPeakY = 3.16f;
constexpr float kBusRearZ = -5.22f;
constexpr float kBusFrontCornerZ = 5.24f;
constexpr float kBusFrontBulge = 0.38f;  // nose peak at z = 5.62 m (clear of door hinge z = 5.15)
constexpr float kBusRearBulge = 0.16f;   // rear peak at z = -5.38 m (bumper -5.54)
constexpr float kBusFrontAxleZ = 3.40f;
constexpr float kBusRearAxleZ = -3.30f;
constexpr float kBusWheelCenterX = 1.25f;
constexpr float kBusWheelRadius = 0.50f;    // matches kBusWheelRadiusM (0.36 + 0.14)
constexpr float kBusArchRadius = 0.58f;     // +0.08 m clearance around 0.50 m tire
constexpr float kBusFrontWellInnerX = 0.78f;  // clears tire inner corner at full +/-36 deg steer
constexpr float kBusRearWellInnerX = 0.98f;
constexpr int kBusNoseSegs = 6;
constexpr int kBusRoofSegs = 6;
constexpr int kBusArchSegs = 8;

// Shared modern coach interior & trim palette (neutral so both blue & orange buses look cohesive).
constexpr Rgb kCoachSeatFabric{0.18f, 0.20f, 0.24f};
constexpr Rgb kCoachSeatBolster{0.34f, 0.38f, 0.43f};
constexpr Rgb kCoachSeatAccent{0.28f, 0.44f, 0.58f};
constexpr Rgb kCoachInteriorWall{0.76f, 0.77f, 0.75f};
constexpr Rgb kCoachCeilingColor{0.88f, 0.89f, 0.87f};
constexpr Rgb kCoachFloorDeck{0.24f, 0.26f, 0.29f};
constexpr Rgb kCoachAisleRunner{0.30f, 0.36f, 0.44f};
constexpr Rgb kCoachDashDark{0.15f, 0.17f, 0.20f};
constexpr Rgb kCoachChrome{0.80f, 0.82f, 0.85f};
constexpr Rgb kCoachRubber{0.14f, 0.15f, 0.17f};
constexpr Rgb kCoachGlassTint{0.46f, 0.62f, 0.72f};
constexpr Rgb kCoachAmber{0.94f, 0.64f, 0.14f};

// 1+1 seating layout: 7 spacious rows, 1 seat left (+X) + 1 seat right (-X), facing +Z.
constexpr float kBusSeatRowZ[7] = {-4.25f, -3.15f, -2.05f, -0.95f, 0.15f, 1.25f, 2.35f};
constexpr float kBusSeatX[2] = {-0.86f, 0.86f};  // 1.12 m clear central aisle between outer armrests

// 5 side window bays spanning z in [-4.85, +3.65] separated by opaque vertical mullions.
constexpr float kBusSideWinStartZ = -4.85f;
constexpr float kBusSideWinEndZ = 3.65f;
constexpr int kBusSideWinCount = 5;
constexpr float kBusSidePillarW = 0.15f;

inline float busFrontZ(float x, float zBase = kBusFrontCornerZ, float bulge = kBusFrontBulge) {
    const float s = std::clamp(x / kBusHalfW, -1.0f, 1.0f);
    return zBase + bulge * (1.0f - s * s);
}

inline float busRearZ(float x, float zBase = kBusRearZ, float bulge = kBusRearBulge) {
    const float s = std::clamp(x / kBusHalfW, -1.0f, 1.0f);
    return zBase - bulge * (1.0f - s * s);
}

inline float busRoofY(float s) {
    // Smooth arched coach crown from cantrail (|s|=1 -> 2.84) to peak (s=0 -> 3.16)
    const float a = std::abs(std::clamp(s, -1.0f, 1.0f));
    const float t = 1.0f - a * a;
    return kBusCantrailY + (kBusRoofPeakY - kBusCantrailY) * std::sqrt(std::max(0.0f, t));
}

inline glm::vec3 busRoofNormal(float s) {
    const float a = std::clamp(s, -1.0f, 1.0f);
    const float dy = kBusRoofPeakY - kBusCantrailY;
    const float root = std::sqrt(std::max(0.02f, 1.0f - a * a));
    const float slope = -dy * a / (kBusHalfW * root);
    return glm::normalize(glm::vec3(-slope, 1.0f, 0.0f));
}

inline void emitQuad(const glm::vec3& a, const glm::vec3& b, const glm::vec3& c, const glm::vec3& d) {
    const glm::vec3 cr = glm::cross(b - a, c - a);
    const float len = glm::length(cr);
    const glm::vec3 n = (len > 1e-6f) ? (cr / len) : glm::vec3(0.0f, 1.0f, 0.0f);
    glNormal3f(n.x, n.y, n.z);
    glVertex3f(a.x, a.y, a.z);
    glVertex3f(b.x, b.y, b.z);
    glVertex3f(c.x, c.y, c.z);
    glVertex3f(d.x, d.y, d.z);
}

inline void emitSmoothQuad(const glm::vec3& a, const glm::vec3& na,
                           const glm::vec3& b, const glm::vec3& nb,
                           const glm::vec3& c, const glm::vec3& nc,
                           const glm::vec3& d, const glm::vec3& nd) {
    glNormal3f(na.x, na.y, na.z); glVertex3f(a.x, a.y, a.z);
    glNormal3f(nb.x, nb.y, nb.z); glVertex3f(b.x, b.y, b.z);
    glNormal3f(nc.x, nc.y, nc.z); glVertex3f(c.x, c.y, c.z);
    glNormal3f(nd.x, nd.y, nd.z); glVertex3f(d.x, d.y, d.z);
}

// Curved horizontal band following the aerodynamic front bow, sloping from (y0,z0Base,b0) to (y1,z1Base,b1).
void drawFrontCurvedBand(float y0, float z0Base, float b0,
                         float y1, float z1Base, float b1,
                         float halfW = kBusHalfW, int segs = kBusNoseSegs, bool outward = true) {
    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(segs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(segs);
        const float x0 = s0 * halfW;
        const float x1 = s1 * halfW;
        const float z00 = z0Base + b0 * (1.0f - s0 * s0);
        const float z10 = z0Base + b0 * (1.0f - s1 * s1);
        const float z01 = z1Base + b1 * (1.0f - s0 * s0);
        const float z11 = z1Base + b1 * (1.0f - s1 * s1);
        const glm::vec3 p00(x0, y0, z00), p10(x1, y0, z10);
        const glm::vec3 p11(x1, y1, z11), p01(x0, y1, z01);

        const float dzdx0 = -2.0f * (0.5f * (b0 + b1)) * s0 / halfW;
        const float dzdx1 = -2.0f * (0.5f * (b0 + b1)) * s1 / halfW;
        const float dy = y1 - y0;
        const float dzdy0 = (z01 - z00) / (std::abs(dy) > 1e-4f ? dy : 1.0f);
        const float dzdy1 = (z11 - z10) / (std::abs(dy) > 1e-4f ? dy : 1.0f);
        glm::vec3 n0 = glm::normalize(glm::vec3(-dzdx0, -dzdy0, 1.0f));
        glm::vec3 n1 = glm::normalize(glm::vec3(-dzdx1, -dzdy1, 1.0f));
        if (outward) {
            emitSmoothQuad(p00, n0, p10, n1, p11, n1, p01, n0);
        } else {
            emitSmoothQuad(p10, -n1, p00, -n0, p01, -n0, p11, -n1);
        }
    }
    glEnd();
}

// Curved horizontal band following the sculpted rear profile (normals facing -Z outward).
void drawRearCurvedBand(float y0, float z0Base, float b0,
                        float y1, float z1Base, float b1,
                        float halfW = kBusHalfW, int segs = kBusNoseSegs) {
    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(segs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(segs);
        const float x0 = s0 * halfW;
        const float x1 = s1 * halfW;
        const float z00 = z0Base - b0 * (1.0f - s0 * s0);
        const float z10 = z0Base - b0 * (1.0f - s1 * s1);
        const float z01 = z1Base - b1 * (1.0f - s0 * s0);
        const float z11 = z1Base - b1 * (1.0f - s1 * s1);
        const glm::vec3 p00(x0, y0, z00), p10(x1, y0, z10);
        const glm::vec3 p11(x1, y1, z11), p01(x0, y1, z01);

        const float dzdx0 = 2.0f * (0.5f * (b0 + b1)) * s0 / halfW;
        const float dzdx1 = 2.0f * (0.5f * (b0 + b1)) * s1 / halfW;
        const float dy = y1 - y0;
        const float dzdy0 = (z01 - z00) / (std::abs(dy) > 1e-4f ? dy : 1.0f);
        const float dzdy1 = (z11 - z10) / (std::abs(dy) > 1e-4f ? dy : 1.0f);
        const glm::vec3 n0 = glm::normalize(glm::vec3(dzdx0, dzdy0, -1.0f));
        const glm::vec3 n1 = glm::normalize(glm::vec3(dzdx1, dzdy1, -1.0f));
        emitSmoothQuad(p10, n1, p00, n0, p01, n0, p11, n1);
    }
    glEnd();
}

// Horizontal shelf capping a curved front band (y constant, normals +Y if topFace else -Y).
void drawFrontCurvedCap(float y, float zInner, float zOuterBase, float bulge,
                        float halfW = kBusHalfW, int segs = kBusNoseSegs, bool topFace = true) {
    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(segs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(segs);
        const float x0 = s0 * halfW, x1 = s1 * halfW;
        const float zo0 = zOuterBase + bulge * (1.0f - s0 * s0);
        const float zo1 = zOuterBase + bulge * (1.0f - s1 * s1);
        const glm::vec3 a(x0, y, zo0), b(x1, y, zo1), c(x1, y, zInner), d(x0, y, zInner);
        if (topFace) {
            emitQuad(a, b, c, d);
        } else {
            emitQuad(d, c, b, a);
        }
    }
    glEnd();
}

// Horizontal shelf capping a curved rear band (normals +Y if topFace else -Y).
void drawRearCurvedCap(float y, float zInner, float zOuterBase, float bulge,
                       float halfW = kBusHalfW, int segs = kBusNoseSegs, bool topFace = true) {
    glBegin(GL_QUADS);
    for (int i = 0; i < segs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(segs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(segs);
        const float x0 = s0 * halfW, x1 = s1 * halfW;
        const float zo0 = zOuterBase - bulge * (1.0f - s0 * s0);
        const float zo1 = zOuterBase - bulge * (1.0f - s1 * s1);
        const glm::vec3 a(x0, y, zInner), b(x1, y, zInner), c(x1, y, zo1), d(x0, y, zo0);
        if (topFace) {
            emitQuad(a, b, c, d);
        } else {
            emitQuad(d, c, b, a);
        }
    }
    glEnd();
}

// Smoothly arched wheel-arch spandrel connecting circular opening up to horizontal skirt top.
void drawWheelArchSpandrel(float sideSign, float axleZ, float yBot, float yTop, float rArch) {
    const float x = sideSign * kBusHalfW;
    const float sinMin = std::clamp((yBot - kBusWheelRadius) / rArch, -0.95f, 0.0f);
    const float thStart = std::asin(sinMin);
    const float thEnd = kBusPi - thStart;
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusArchSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(kBusArchSegs);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(kBusArchSegs);
        const float a0 = thStart + (thEnd - thStart) * t0;
        const float a1 = thStart + (thEnd - thStart) * t1;
        const float z0 = axleZ + rArch * std::cos(a0);
        const float z1 = axleZ + rArch * std::cos(a1);
        const float y0 = kBusWheelRadius + rArch * std::sin(a0);
        const float y1 = kBusWheelRadius + rArch * std::sin(a1);
        const glm::vec3 p0(x, y0, z0), p1(x, y1, z1), p2(x, yTop, z1), p3(x, yTop, z0);
        if (sideSign > 0.0f) {
            emitQuad(p0, p1, p2, p3);
        } else {
            emitQuad(p1, p0, p3, p2);
        }
    }
    glEnd();
}

// Recessed dark inner wheel-well tub housing (full steering clearance at front axle).
void drawWheelWellTub(float sideSign, float axleZ, float innerAbsX, float yBot, float rWell) {
    const float xOuter = sideSign * kBusHalfW;
    const float xInner = sideSign * innerAbsX;
    const float sinMin = std::clamp((yBot - kBusWheelRadius) / rWell, -0.95f, 0.0f);
    const float thStart = std::asin(sinMin);
    const float thEnd = kBusPi - thStart;

    // 1. Curved arch roof liner (normals pointing inward toward wheel center)
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusArchSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(kBusArchSegs);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(kBusArchSegs);
        const float a0 = thStart + (thEnd - thStart) * t0;
        const float a1 = thStart + (thEnd - thStart) * t1;
        const float z0 = axleZ + rWell * std::cos(a0);
        const float z1 = axleZ + rWell * std::cos(a1);
        const float y0 = kBusWheelRadius + rWell * std::sin(a0);
        const float y1 = kBusWheelRadius + rWell * std::sin(a1);
        const glm::vec3 n0(0.0f, -std::sin(a0), -std::cos(a0));
        const glm::vec3 n1(0.0f, -std::sin(a1), -std::cos(a1));
        const glm::vec3 o0(xOuter, y0, z0), o1(xOuter, y1, z1);
        const glm::vec3 i0(xInner, y0, z0), i1(xInner, y1, z1);
        if (sideSign > 0.0f) {
            emitSmoothQuad(o1, n1, o0, n0, i0, n0, i1, n1);
        } else {
            emitSmoothQuad(o0, n0, o1, n1, i1, n1, i0, n0);
        }
    }
    glEnd();

    // 2. Flat inner bulkhead wall (normal pointing outward toward tire!)
    const glm::vec3 nBulk(sideSign, 0.0f, 0.0f);
    glBegin(GL_TRIANGLES);
    const glm::vec3 center(xInner, kBusWheelRadius, axleZ);
    for (int i = 0; i < kBusArchSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(kBusArchSegs);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(kBusArchSegs);
        const float a0 = thStart + (thEnd - thStart) * t0;
        const float a1 = thStart + (thEnd - thStart) * t1;
        const glm::vec3 p0(xInner, kBusWheelRadius + rWell * std::sin(a0), axleZ + rWell * std::cos(a0));
        const glm::vec3 p1(xInner, kBusWheelRadius + rWell * std::sin(a1), axleZ + rWell * std::cos(a1));
        glNormal3f(nBulk.x, nBulk.y, nBulk.z);
        if (sideSign > 0.0f) {
            glVertex3f(center.x, center.y, center.z);
            glVertex3f(p0.x, p0.y, p0.z);
            glVertex3f(p1.x, p1.y, p1.z);
        } else {
            glVertex3f(center.x, center.y, center.z);
            glVertex3f(p1.x, p1.y, p1.z);
            glVertex3f(p0.x, p0.y, p0.z);
        }
    }
    glEnd();
}

// Beveled exterior wheel-arch flare lip protruding slightly past the side skirt.
void drawWheelArchFlareLip(float sideSign, float axleZ, float yBot, float rIn, float rOut, float flareOut) {
    const float xBase = sideSign * kBusHalfW;
    const float xTip = sideSign * (kBusHalfW + flareOut);
    const float sinMin = std::clamp((yBot - kBusWheelRadius) / rIn, -0.95f, 0.0f);
    const float thStart = std::asin(sinMin);
    const float thEnd = kBusPi - thStart;
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusArchSegs; ++i) {
        const float t0 = static_cast<float>(i) / static_cast<float>(kBusArchSegs);
        const float t1 = static_cast<float>(i + 1) / static_cast<float>(kBusArchSegs);
        const float a0 = thStart + (thEnd - thStart) * t0;
        const float a1 = thStart + (thEnd - thStart) * t1;
        const float c0 = std::cos(a0), s0 = std::sin(a0);
        const float c1 = std::cos(a1), s1 = std::sin(a1);
        const glm::vec3 in0(xTip, kBusWheelRadius + rIn * s0, axleZ + rIn * c0);
        const glm::vec3 in1(xTip, kBusWheelRadius + rIn * s1, axleZ + rIn * c1);
        const glm::vec3 out0(xBase, kBusWheelRadius + rOut * s0, axleZ + rOut * c0);
        const glm::vec3 out1(xBase, kBusWheelRadius + rOut * s1, axleZ + rOut * c1);
        const glm::vec3 bIn0(xBase, kBusWheelRadius + rIn * s0, axleZ + rIn * c0);
        const glm::vec3 bIn1(xBase, kBusWheelRadius + rIn * s1, axleZ + rIn * c1);
        // Outer sloped bevel face
        if (sideSign > 0.0f) {
            emitQuad(in0, in1, out1, out0);
            emitQuad(bIn1, bIn0, in0, in1);
        } else {
            emitQuad(in1, in0, out0, out1);
            emitQuad(bIn0, bIn1, in1, in0);
        }
    }
    glEnd();
}

// Strict non-emissive architectural glass guard for coach windshield & passenger windows.
void beginBusGlassState(const Rgb& tint, float alpha) {
    glPushAttrib(GL_ENABLE_BIT | GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT |
                 GL_LIGHTING_BIT | GL_TEXTURE_BIT);
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    applyMaterialSpec(kMatGlass);
    clearMaterialEmission();
    glColor4f(tint.r, tint.g, tint.b, alpha);
}

void endBusGlassState() {
    glDepthMask(GL_TRUE);
    glPopAttrib();
}

void drawBusWheelGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);
    // Tire (matte rubber torus in XZ plane rotated into XY plane, outer radius = 0.50 m, width = 0.28 m)
    applyMaterialSpec(kMatMatte);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    setColor(kCoachRubber);
    shapes::torus(0.36f, 0.14f, 12, 6);
    glPopMatrix();

    // Recessed alloy rim dish, outer flange, hub cap, and 5-spoke star pattern
    applyMaterialSpec(kMatSteel);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, -0.10f, 0.0f);
    setColor(kCoachChrome);
    shapes::cylinder(0.25f, 0.20f, 8, true);
    glTranslatef(0.0f, 0.19f, 0.0f);
    setColor(kConcreteLight);
    shapes::cylinder(0.26f, 0.025f, 8, true);  // outer rim flange
    setColor(kSteelDark);
    shapes::cylinder(0.095f, 0.065f, 6, true);  // central axle hub cap
    for (int s = 0; s < 5; ++s) {
        glPushMatrix();
        glRotatef(72.0f * static_cast<float>(s), 0.0f, 1.0f, 0.0f);
        setColor(kSteelDark);
        glBegin(GL_QUADS);
        emitQuad({-0.021f, 0.039f, 0.235f}, {0.021f, 0.039f, 0.235f},
                 {0.021f, 0.039f, 0.075f}, {-0.021f, 0.039f, 0.075f});
        glEnd();
        glPopMatrix();
    }
    glPopMatrix();
    glPopAttrib();
}

void drawBusWheelAssembly(float x, float y, float z, bool leftSide, float steerDeg, float wheelSpinDeg,
                          const BusDisplayLists* lists) {
    // Hierarchy: Bus Root -> T(mount) -> Ry(steerDeg) -> Rx(wheelSpinDeg) -> Ry(+/-90) -> Wheel
    glPushMatrix();
    glTranslatef(x, y, z);
    if (steerDeg != 0.0f) {
        glRotatef(steerDeg, 0.0f, 1.0f, 0.0f);  // steering kingpin yaw around +Y
    }
    glRotatef(wheelSpinDeg, 1.0f, 0.0f, 0.0f);  // rolling spin around local +X axle
    glRotatef(leftSide ? -90.0f : 90.0f, 0.0f, 1.0f, 0.0f);

    if (lists && lists->wheelAssembly != 0) {
        glCallList(lists->wheelAssembly);
    } else {
        drawBusWheelGeometry();
    }

    glPopMatrix();
}

// Reusable modern intercity coach seat (local +Z forward, y=0 on cabin floor y=1.12).
// Sculpted with low vertex overhead so 14 instanced seats/bus stay well within vertex budget.
void drawCoachPassengerSeatGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);

    // 1. Slim brushed-steel central pedestal (4-sided post, no hidden floor flange cap)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.0f, -0.04f, 0.09f, 0.36f, 0.09f);

    // 2. Contoured upholstered seat cushion + lighter raised side trim strips
    applyMaterialSpec(kMatMatte);
    setColor(kCoachSeatFabric);
    drawBoxAt(0.0f, 0.35f, 0.02f, 0.48f, 0.10f, 0.46f);
    setColor(kCoachSeatBolster);
    glBegin(GL_QUADS);
    // Raised light-gray bolster accents flanking seat pan (visible through side windows!)
    emitQuad({-0.242f, 0.36f, -0.21f}, {-0.242f, 0.36f, 0.25f},
             {-0.242f, 0.46f, 0.25f}, {-0.242f, 0.46f, -0.21f});
    emitQuad({0.242f, 0.36f, 0.25f}, {0.242f, 0.36f, -0.21f},
             {0.242f, 0.46f, -0.21f}, {0.242f, 0.46f, 0.25f});
    glEnd();

    // 3. Tall angled reclining backrest + headrest + subtle rear shell & headrest accent stripe
    glPushMatrix();
    glTranslatef(0.0f, 0.43f, -0.18f);
    glRotatef(-11.0f, 1.0f, 0.0f, 0.0f);
    setColor(kCoachSeatFabric);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.48f, 0.58f, 0.09f);      // contoured backrest
    drawBoxAt(0.0f, 0.58f, 0.015f, 0.32f, 0.18f, 0.10f);  // distinct contoured headrest
    // Molded rear dark shell, side bolster accents & headrest top piping (flat quads = ultra efficient!)
    setColor(kCoachDashDark);
    glBegin(GL_QUADS);
    emitQuad({0.24f, 0.0f, -0.047f}, {-0.24f, 0.0f, -0.047f},
             {-0.24f, 0.57f, -0.047f}, {0.24f, 0.57f, -0.047f});
    glEnd();
    setColor(kCoachSeatBolster);
    glBegin(GL_QUADS);
    emitQuad({-0.242f, 0.02f, -0.04f}, {-0.242f, 0.02f, 0.05f},
             {-0.242f, 0.57f, 0.05f}, {-0.242f, 0.57f, -0.04f});
    emitQuad({0.242f, 0.02f, 0.05f}, {0.242f, 0.02f, -0.04f},
             {0.242f, 0.57f, -0.04f}, {0.242f, 0.57f, 0.05f});
    glEnd();
    setColor(kCoachSeatAccent);
    glBegin(GL_QUADS);
    emitQuad({-0.145f, 0.70f, 0.068f}, {0.145f, 0.70f, 0.068f},
             {0.145f, 0.755f, 0.068f}, {-0.145f, 0.755f, 0.068f});
    emitQuad({-0.145f, 0.755f, 0.068f}, {0.145f, 0.755f, 0.068f},
             {0.145f, 0.755f, -0.035f}, {-0.145f, 0.755f, -0.035f});
    glEnd();
    glPopMatrix();

    // 4. Twin slim side armrests
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    drawBoxAt(-0.275f, 0.51f, -0.02f, 0.052f, 0.052f, 0.34f);
    drawBoxAt(0.275f, 0.51f, -0.02f, 0.052f, 0.052f, 0.34f);

    glPopAttrib();
}

// Preserved passenger door frame & leaf (hinge at (-1.40, 0.46, 5.15), z in [-1.15, 0.0], y in [0.0, 2.08]).
void drawBusDoorFrameGeometry() {
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.0f, 0.0f);
    shapes::cylinder(0.045f, 2.08f, 10, true);  // vertical hinge post
    glPopMatrix();

    // Door frame stiles, rails, mid transom, and subtle exterior grab bar
    drawBoxAt(0.0f, 0.0f, -0.575f, 0.07f, 0.08f, 1.15f);     // bottom rail
    drawBoxAt(0.0f, 2.00f, -0.575f, 0.07f, 0.08f, 1.15f);    // top rail
    drawBoxAt(0.0f, 0.08f, -1.11f, 0.07f, 1.92f, 0.08f);     // latch stile
    drawBoxAt(0.0f, 0.80f, -0.575f, 0.07f, 0.08f, 1.07f);    // mid transom bar
    drawBoxAt(-0.045f, 0.96f, -0.98f, 0.025f, 0.24f, 0.04f); // door pull handle
    drawBoxAt(0.0f, 0.88f, -0.055f, 0.058f, 1.12f, 0.04f);   // rubber window gasket front
    drawBoxAt(0.0f, 0.88f, -1.06f, 0.058f, 1.12f, 0.04f);    // rubber window gasket rear
}

void drawBusDoorSkirtGeometry() {
    // Lower painted door skirt matching caller's bus livery color
    drawBoxAt(0.0f, 0.08f, -0.555f, 0.055f, 0.72f, 1.03f);
}

void drawBusDoorGlassGeometry() {
    // Upper door window glass (strict non-emissive translucent architectural glass)
    beginBusGlassState(kCoachGlassTint, 0.26f);
    drawBoxAt(0.0f, 0.88f, -0.555f, 0.035f, 1.12f, 0.97f);
    endBusGlassState();
}

void drawBusPassengerDoorLeaf(const Rgb& stripeColor, const BusDisplayLists* lists) {
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatSteel);
    if (lists && lists->doorFrame != 0) {
        glCallList(lists->doorFrame);
    } else {
        drawBusDoorFrameGeometry();
    }

    applyMaterialSpec(kMatBusBody);
    setColor(stripeColor);
    if (lists && lists->doorSkirt != 0) {
        glCallList(lists->doorSkirt);
    } else {
        drawBusDoorSkirtGeometry();
    }

    // Subtle horizontal chrome door trim accent
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    drawBoxAt(-0.030f, 0.76f, -0.555f, 0.012f, 0.032f, 1.02f);

    if (lists && lists->doorGlass != 0) {
        glCallList(lists->doorGlass);
    } else {
        drawBusDoorGlassGeometry();
    }
    glPopAttrib();
}

void drawBoardingRampThreshold() {
    setColor(kSteelDark);
    drawBoxAt(0.59f, -0.05f, -0.55f, 1.06f, 0.05f, 1.02f);
}

void drawTelescopicBoardingRampLeaf() {
    setColor(kConcreteMid);
    drawBoxAt(0.0f, -0.045f, -0.52f, 1.02f, 0.045f, 1.04f);

    setColor(kTransitOrange);
    drawBoxAt(-0.485f, 0.0f, -0.52f, 0.05f, 0.045f, 1.04f);
    drawBoxAt(0.485f, 0.0f, -0.52f, 0.05f, 0.045f, 1.04f);

    setColor(kMarkingYellow);
    drawBoxAt(0.0f, 0.0f, -0.98f, 0.92f, 0.015f, 0.12f);
}

void drawBusSteeringWheel() {
    // Defined in Steering Wheel Pivot frame: wheel lies in local XZ plane, hub axis along +Y.
    setColor(kCoachRubber);
    shapes::torus(0.21f, 0.024f, 12, 5);  // outer grip rim (0.42 m diameter)

    // Top-center orange alignment band so wheel rotation is clearly visible through windshield
    setColor(kTransitOrange);
    drawBoxAt(0.0f, -0.025f, 0.21f, 0.06f, 0.05f, 0.052f);

    // Center horn pad hub
    setColor(kCoachDashDark);
    glPushMatrix();
    glTranslatef(0.0f, -0.02f, 0.0f);
    shapes::cylinder(0.068f, 0.045f, 6, true);
    glPopMatrix();

    // 3 brushed radial spokes connecting hub to rim (0, 120, 240 deg around +Y)
    setColor(kCoachChrome);
    for (int s = 0; s < 3; ++s) {
        glPushMatrix();
        glRotatef(120.0f * static_cast<float>(s), 0.0f, 1.0f, 0.0f);
        drawBoxAt(0.0f, -0.015f, 0.12f, 0.028f, 0.024f, 0.15f);
        glPopMatrix();
    }
}

void drawBusDriverCockpitStatic() {
    // Placed on the +X (left-hand driver) side of the hollowed coach cockpit (deck y = 1.12).
    // 1. Curved wrap-around contoured dashboard shell following the front nose
    setColor(kCoachDashDark);
    drawBoxAt(0.74f, 1.12f, 5.10f, 1.12f, 0.58f, 0.44f);     // main dash body & lower cowl
    drawBoxAt(0.74f, 1.70f, 5.08f, 1.14f, 0.12f, 0.50f);     // overhanging upper instrument hood
    drawBoxAt(0.22f, 1.12f, 4.90f, 0.26f, 0.58f, 0.42f);     // angled center console wing
    drawBoxAt(1.22f, 1.12f, 4.78f, 0.18f, 0.58f, 0.64f);     // right driver side switch console
    // Brushed metallic dashboard accent trim
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    drawBoxAt(0.74f, 1.66f, 4.86f, 1.08f, 0.024f, 0.03f);
    // Side switch panel buttons & gear selector stalk
    setColor(kCoachSeatBolster);
    drawBoxAt(1.18f, 1.70f, 4.76f, 0.08f, 0.03f, 0.30f);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.20f, 1.48f, 4.72f);
    glRotatef(-20.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.016f, 0.22f, 6, false);
    glPopMatrix();
    drawBoxAt(0.20f, 1.66f, 4.64f, 0.055f, 0.055f, 0.06f);   // gear knob
    // Footwell pedals (clutch/brake/accelerator aluminum pads)
    setColor(kCoachChrome);
    drawBoxAt(0.56f, 1.17f, 5.14f, 0.065f, 0.12f, 0.03f);
    drawBoxAt(0.72f, 1.17f, 5.14f, 0.08f, 0.12f, 0.03f);
    drawBoxAt(0.88f, 1.17f, 5.14f, 0.055f, 0.14f, 0.03f);

    // 2. Farebox / ticket validator pedestal at entrance aisle (clear of doorway & stepwell)
    applyMaterialSpec(kMatPlastic);
    setColor(kConcreteMid);
    drawBoxAt(-0.14f, 1.12f, 4.68f, 0.22f, 0.70f, 0.26f);
    setColor(kTransitBlue);
    drawBoxAt(-0.14f, 1.82f, 4.68f, 0.20f, 0.12f, 0.20f);

    // 3. Dedicated Driver Seat at x = +0.72, z = 4.20 (elevated pneumatic pedestal, tall headrest)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.72f, 1.12f, 4.20f, 0.30f, 0.04f, 0.30f);
    glPushMatrix();
    glTranslatef(0.72f, 1.16f, 4.20f);
    shapes::cylinder(0.085f, 0.38f, 6, true);
    glPopMatrix();

    applyMaterialSpec(kMatMatte);
    setColor(kCoachSeatFabric);
    drawBoxAt(0.72f, 1.54f, 4.22f, 0.46f, 0.11f, 0.48f);     // seat cushion
    setColor(kCoachSeatAccent);
    drawBoxAt(0.47f, 1.55f, 4.22f, 0.06f, 0.11f, 0.48f);     // left bolster
    drawBoxAt(0.97f, 1.55f, 4.22f, 0.06f, 0.11f, 0.48f);     // right bolster
    glPushMatrix();
    glTranslatef(0.72f, 1.65f, 3.98f);
    glRotatef(-10.0f, 1.0f, 0.0f, 0.0f);
    setColor(kCoachSeatFabric);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.46f, 0.64f, 0.095f);       // tall driver backrest
    setColor(kCoachSeatAccent);
    drawBoxAt(0.0f, 0.64f, 0.01f, 0.30f, 0.18f, 0.10f);      // driver headrest
    glPopMatrix();
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    drawBoxAt(0.44f, 1.72f, 4.18f, 0.055f, 0.055f, 0.32f);   // armrests
    drawBoxAt(1.00f, 1.72f, 4.18f, 0.055f, 0.055f, 0.32f);

    // 4. Static steering column shaft & shroud (animated wheel attaches at tip)
    glPushMatrix();
    glTranslatef(0.72f, 1.66f, 4.98f);
    glRotatef(-38.0f, 1.0f, 0.0f, 0.0f);
    setColor(kCoachDashDark);
    shapes::cylinder(0.042f, 0.18f, 6, false);
    setColor(kSteelDark);
    shapes::cylinder(0.026f, 0.38f, 6, false);
    glPopMatrix();

    // 5. Interior overhead rear-view mirror suspended from windshield header
    setColor(kSteelDark);
    drawBoxAt(0.0f, 2.54f, 5.10f, 0.03f, 0.16f, 0.03f);
    drawBoxAt(0.0f, 2.47f, 5.06f, 0.28f, 0.10f, 0.035f);
}

void emitSideQuad(float x, float z0, float z1, float y0, float y1, float sideSign) {
    glBegin(GL_QUADS);
    if (sideSign > 0.0f) {
        emitQuad({x, y0, z1}, {x, y0, z0}, {x, y1, z0}, {x, y1, z1});
    } else {
        emitQuad({x, y0, z0}, {x, y0, z1}, {x, y1, z1}, {x, y1, z0});
    }
    glEnd();
}

void drawStaticLuggageDoorPanel(float sideSign, float zCenter, float halfLen, float yBot, float yTop) {
    // Slightly proud painted luggage bay face matching skirt livery (crisp outward quad)
    const float x = sideSign * (kBusHalfW + 0.015f);
    emitSideQuad(x, zCenter - halfLen + 0.028f, zCenter + halfLen - 0.028f,
                 yBot + 0.028f, yTop - 0.028f, sideSign);
}

void drawStaticLuggageDoorFrame(float sideSign, float zCenter, float halfLen, float yBot, float yTop) {
    // Dark recessed perimeter gasket border + horizontal latch handle pocket (static closed, proud quads)
    const float xBorder = sideSign * (kBusHalfW + 0.008f);
    setColor(kCoachDashDark);
    emitSideQuad(xBorder, zCenter - halfLen, zCenter + halfLen, yBot, yTop, sideSign);
    // Latch handle recessed near bottom-center
    setColor(kSteelDark);
    emitSideQuad(sideSign * (kBusHalfW + 0.021f), zCenter - 0.09f, zCenter + 0.09f,
                 yBot + 0.075f, yBot + 0.125f, sideSign);
    setColor(kCoachChrome);
    emitSideQuad(sideSign * (kBusHalfW + 0.025f), zCenter - 0.06f, zCenter + 0.06f,
                 yBot + 0.092f, yBot + 0.108f, sideSign);
}

void drawBusSkirtGeometry() {
    // 1. Lower chassis skirt (y = 0.34 .. 1.28), split around front (+3.40) and rear (-3.30) wheel arches!
    // Inherits caller stripeColor (painted livery skirt).
    const float skirtH = kBusSkirtTopY - kBusSkirtBotY;
    const float archHalfZ = std::sqrt(kBusArchRadius * kBusArchRadius -
                                      (kBusWheelRadius - kBusSkirtBotY) * (kBusWheelRadius - kBusSkirtBotY));
    const float rearArchMinZ = kBusRearAxleZ - archHalfZ;   // ~ -3.857
    const float rearArchMaxZ = kBusRearAxleZ + archHalfZ;   // ~ -2.743
    const float frontArchMinZ = kBusFrontAxleZ - archHalfZ; // ~ +2.843
    const float frontArchMaxZ = kBusFrontAxleZ + archHalfZ; // ~ +3.957

    // Wheel-arch spandrels (4 openings)
    for (const float sx : {-1.0f, 1.0f}) {
        drawWheelArchSpandrel(sx, kBusRearAxleZ, kBusSkirtBotY, kBusSkirtTopY, kBusArchRadius);
        drawWheelArchSpandrel(sx, kBusFrontAxleZ, kBusSkirtBotY, kBusSkirtTopY, kBusArchRadius);
    }

    // Main wheelbase side skirt panels between axles
    const float midLen = frontArchMinZ - rearArchMaxZ;
    const float midCtr = 0.5f * (frontArchMinZ + rearArchMaxZ);
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtBotY, midCtr, 0.08f, skirtH, midLen);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtBotY, midCtr, 0.08f, skirtH, midLen);

    // Rear overhang side skirt panels behind rear wheel arch
    const float rearLen = rearArchMinZ - kBusRearZ;
    const float rearCtr = 0.5f * (rearArchMinZ + kBusRearZ);
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtBotY, rearCtr, 0.08f, skirtH, rearLen);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtBotY, rearCtr, 0.08f, skirtH, rearLen);

    // Right (+X) front overhang skirt panel ahead of front wheel arch (left side has passenger doorway!)
    const float frontRightLen = kBusFrontCornerZ - frontArchMaxZ;
    const float frontRightCtr = 0.5f * (kBusFrontCornerZ + frontArchMaxZ);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtBotY, frontRightCtr, 0.08f, skirtH, frontRightLen);

    // Left (-X) thin bridge strip between front wheel arch and passenger doorway jamb (z in [3.957, 4.00])
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtBotY, 3.978f, 0.08f, skirtH, 0.044f);

    // Curved front skirt & nose panel (between bumper y=0.78 and cowl beltline y=1.32)
    drawFrontCurvedBand(0.78f, kBusFrontCornerZ, kBusFrontBulge,
                        1.32f, kBusFrontCornerZ - 0.04f, kBusFrontBulge - 0.04f);
    // Curved rear lower apron panel (between bumper y=0.68 and rear beltline y=1.32)
    drawRearCurvedBand(0.68f, kBusRearZ, kBusRearBulge,
                       1.32f, kBusRearZ, kBusRearBulge);

    // Static closed rectangular luggage door painted faces (4 wheelbase bays + 1 rear service bay per side)
    constexpr float kBayCenters[4] = {-1.95f, -0.65f, 0.65f, 1.95f};
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float bz : kBayCenters) {
            drawStaticLuggageDoorPanel(sx, bz, 0.59f, 0.44f, 1.20f);
        }
        drawStaticLuggageDoorPanel(sx, -4.54f, 0.46f, 0.48f, 1.16f);
    }
}

void drawBusBodyPanelsGeometry() {
    // 2. Aerodynamic upper body shell (inherits caller bodyColor).
    // Side beltline bands (y = 1.28 .. 1.44), hollow walls keeping interior wide open!
    const float bodySpanZ = kBusSideWinEndZ - kBusRearZ;
    const float bodyCtrZ = 0.5f * (kBusSideWinEndZ + kBusRearZ);
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtTopY, bodyCtrZ, kBusWallT, kBusWinBotY - kBusSkirtTopY, bodySpanZ);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtTopY, bodyCtrZ, kBusWallT, kBusWinBotY - kBusSkirtTopY, bodySpanZ);

    // Side upper cantrail headers above passenger windows (y = 2.60 .. 2.84)
    drawBoxAt(-kBusHalfW + 0.04f, kBusWinTopY, 0.01f, kBusWallT, kBusCantrailY - kBusWinTopY,
              kBusFrontCornerZ - kBusRearZ);
    drawBoxAt(kBusHalfW - 0.04f, kBusWinTopY, 0.01f, kBusWallT, kBusCantrailY - kBusWinTopY,
              kBusFrontCornerZ - kBusRearZ);

    // Curbside (-X) solid corner pillar behind door (z in [3.65, 3.98]) & front corner pillar (z in [5.16, 5.26])
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtTopY, 3.815f, kBusWallT, kBusCantrailY - kBusSkirtTopY, 0.33f);
    drawBoxAt(-kBusHalfW + 0.04f, kBusSkirtTopY, 5.21f, kBusWallT, kBusCantrailY - kBusSkirtTopY, 0.10f);

    // Driver-side (+X) beltline sill under driver window & front B-pillar (z in [3.65, 3.84])
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtTopY, 4.445f, kBusWallT, kBusWinBotY - kBusSkirtTopY, 1.59f);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtTopY, 3.745f, kBusWallT, kBusCantrailY - kBusSkirtTopY, 0.19f);
    drawBoxAt(kBusHalfW - 0.04f, kBusSkirtTopY, 5.20f, kBusWallT, kBusCantrailY - kBusSkirtTopY, 0.10f);

    // Rear solid corner piers framing the rear tinted window opening (|x| in [1.08, 1.38])
    drawRearCurvedBand(kBusWinBotY - 0.12f, kBusRearZ, kBusRearBulge,
                       1.58f, kBusRearZ, kBusRearBulge);  // lower rear sill band
    drawRearCurvedBand(2.52f, kBusRearZ, kBusRearBulge,
                       kBusCantrailY, kBusRearZ, kBusRearBulge);  // upper rear header
    for (const float sx : {-1.0f, 1.0f}) {
        drawBoxAt(sx * 1.23f, 1.58f, kBusRearZ - 0.02f, 0.30f, 0.94f, 0.12f);  // rear corner pillars
    }

    // Curved front cowl base (y = 1.32 .. 1.46) & destination header brow (y = 2.66 .. 2.94)
    drawFrontCurvedBand(1.32f, kBusFrontCornerZ - 0.04f, kBusFrontBulge - 0.04f,
                        1.46f, kBusFrontCornerZ - 0.04f, kBusFrontBulge - 0.06f);
    drawFrontCurvedBand(2.66f, kBusFrontCornerZ - 0.16f, kBusFrontBulge - 0.08f,
                        2.94f, kBusFrontCornerZ - 0.28f, kBusFrontBulge - 0.18f);
    // Horizontal shelves closing top of cowl and bottom of windshield header
    drawFrontCurvedCap(1.46f, kBusFrontCornerZ - 0.14f, kBusFrontCornerZ - 0.04f,
                       kBusFrontBulge - 0.06f, kBusHalfW, kBusNoseSegs, true);
    drawFrontCurvedCap(2.66f, kBusFrontCornerZ - 0.26f, kBusFrontCornerZ - 0.16f,
                       kBusFrontBulge - 0.08f, kBusHalfW, kBusNoseSegs, false);

    // Smooth arched exterior coach roof crown (8 verts across, smooth vertex normals!)
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusRoofSegs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(kBusRoofSegs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(kBusRoofSegs);
        const float x0 = s0 * kBusHalfW, x1 = s1 * kBusHalfW;
        const float y0 = busRoofY(s0), y1 = busRoofY(s1);
        const glm::vec3 n0 = busRoofNormal(s0);
        const glm::vec3 n1 = busRoofNormal(s1);
        const float zF0 = kBusFrontCornerZ - 0.28f + (kBusFrontBulge - 0.18f) * (1.0f - s0 * s0);
        const float zF1 = kBusFrontCornerZ - 0.28f + (kBusFrontBulge - 0.18f) * (1.0f - s1 * s1);
        const float zR0 = kBusRearZ - kBusRearBulge * (1.0f - s0 * s0);
        const float zR1 = kBusRearZ - kBusRearBulge * (1.0f - s1 * s1);
        emitSmoothQuad({x0, y0, zF0}, n0, {x1, y1, zF1}, n1, {x1, y1, zR1}, n1, {x0, y0, zR0}, n0);
    }
    glEnd();
    // Front curved forehead cap closing arched roof crown down to top of destination brow
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusRoofSegs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(kBusRoofSegs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(kBusRoofSegs);
        const float x0 = s0 * kBusHalfW, x1 = s1 * kBusHalfW;
        const float y0 = busRoofY(s0), y1 = busRoofY(s1);
        const float zF0 = kBusFrontCornerZ - 0.28f + (kBusFrontBulge - 0.18f) * (1.0f - s0 * s0);
        const float zF1 = kBusFrontCornerZ - 0.28f + (kBusFrontBulge - 0.18f) * (1.0f - s1 * s1);
        const float yBot = 2.94f;
        const float yTop0 = std::max(y0, yBot), yTop1 = std::max(y1, yBot);
        if (yTop0 > yBot + 1e-4f || yTop1 > yBot + 1e-4f) {
            emitQuad({x0, yBot, zF0}, {x1, yBot, zF1}, {x1, yTop1, zF1}, {x0, yTop0, zF0});
        }
    }
    glEnd();
    // Subtle rear roof spoiler cap closing rear edge of arched crown down to rear header
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusRoofSegs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(kBusRoofSegs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(kBusRoofSegs);
        const float x0 = s0 * kBusHalfW, x1 = s1 * kBusHalfW;
        const float y0 = busRoofY(s0), y1 = busRoofY(s1);
        const float zR0 = kBusRearZ - kBusRearBulge * (1.0f - s0 * s0);
        const float zR1 = kBusRearZ - kBusRearBulge * (1.0f - s1 * s1);
        emitQuad({x1, kBusCantrailY, zR1}, {x0, kBusCantrailY, zR0}, {x0, y0, zR0}, {x1, y1, zR1});
    }
    glEnd();
}

void drawBusStaticNeutralGeometry() {
    glPushAttrib(GL_LIGHTING_BIT);

    // 1. Recessed wheel well tubs (matte dark undercoat) + exterior arch flare lips
    applyMaterialSpec(kMatMatte);
    setColor(kCoachRubber);
    for (const float sx : {-1.0f, 1.0f}) {
        drawWheelWellTub(sx, kBusFrontAxleZ, kBusFrontWellInnerX, kBusSkirtBotY, kBusArchRadius + 0.02f);
        drawWheelWellTub(sx, kBusRearAxleZ, kBusRearWellInnerX, kBusSkirtBotY, kBusArchRadius + 0.02f);
    }
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    for (const float sx : {-1.0f, 1.0f}) {
        drawWheelArchFlareLip(sx, kBusFrontAxleZ, kBusSkirtBotY, kBusArchRadius, kBusArchRadius + 0.065f, 0.042f);
        drawWheelArchFlareLip(sx, kBusRearAxleZ, kBusSkirtBotY, kBusArchRadius, kBusArchRadius + 0.065f, 0.042f);
    }

    // 2. Underbody chassis pan between axles (prevents seeing straight through beneath bus)
    applyMaterialSpec(kMatMatte);
    setColor(kCoachRubber);
    drawBoxAt(0.0f, 0.36f, -0.05f, 1.56f, 0.08f, 10.2f);

    // 3. Static closed luggage door frames & latch handles + chrome beltline / rub-rail moldings
    applyMaterialSpec(kMatPlastic);
    constexpr float kBayCenters[4] = {-1.95f, -0.65f, 0.65f, 1.95f};
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float bz : kBayCenters) {
            drawStaticLuggageDoorFrame(sx, bz, 0.59f, 0.44f, 1.20f);
        }
        drawStaticLuggageDoorFrame(sx, -4.54f, 0.46f, 0.48f, 1.16f);
    }
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    for (const float sx : {-1.0f, 1.0f}) {
        drawBoxAt(sx * (kBusHalfW + 0.014f), 1.32f, -0.78f, 0.018f, 0.036f, 8.84f);  // upper beltline trim
        drawBoxAt(sx * (kBusHalfW + 0.014f), 0.37f, 0.05f, 0.018f, 0.032f, 5.44f);   // lower wheelbase rub-rail
    }

    // 4. Sculpted aerodynamic front bumper, grille, lower splitter & rear bumper/engine louvers
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    drawFrontCurvedBand(0.28f, kBusFrontCornerZ + 0.04f, kBusFrontBulge + 0.02f,
                        0.78f, kBusFrontCornerZ + 0.02f, kBusFrontBulge + 0.01f);
    drawFrontCurvedCap(0.78f, kBusFrontCornerZ - 0.14f, kBusFrontCornerZ + 0.02f,
                       kBusFrontBulge + 0.01f, kBusHalfW, kBusNoseSegs, true);
    drawFrontCurvedCap(0.28f, kBusFrontCornerZ - 0.14f, kBusFrontCornerZ + 0.04f,
                       kBusFrontBulge + 0.02f, kBusHalfW, kBusNoseSegs, false);
    // Bumper side returns meeting front wheel arch / cab corners
    for (const float sx : {-1.0f, 1.0f}) {
        drawBoxAt(sx * (kBusHalfW - 0.06f), 0.28f, kBusFrontCornerZ - 0.02f, 0.12f, 0.50f, 0.14f);
    }
    // Central front honeycomb grille recess & brushed chrome accent bar (no real-world logos)
    setColor(kCoachRubber);
    drawBoxAt(0.0f, 0.44f, 5.650f, 1.24f, 0.24f, 0.04f);
    drawBoxAt(0.0f, 0.90f, 5.585f, 1.38f, 0.16f, 0.04f);
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    drawBoxAt(0.0f, 0.965f, 5.608f, 1.34f, 0.032f, 0.022f);
    drawBoxAt(0.0f, 0.55f, 5.672f, 1.18f, 0.022f, 0.016f);
    // Generic front license plate plinth
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.34f, 5.680f, 0.48f, 0.11f, 0.02f);

    // Destination LED display glass bezel seated flush on sloped brow above windshield
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    glPushMatrix();
    glTranslatef(0.0f, 2.80f, 5.275f);
    glRotatef(-37.0f, 1.0f, 0.0f, 0.0f);
    drawBoxAt(0.0f, -0.095f, 0.0f, 1.48f, 0.19f, 0.055f);
    setColor(kCoachAmber);
    drawBoxAt(0.0f, -0.022f, 0.030f, 0.88f, 0.045f, 0.012f);
    glPopMatrix();

    // Rear bumper, engine ventilation louver panel & rear window surround
    applyMaterialSpec(kMatPlastic);
    setColor(kCoachDashDark);
    drawRearCurvedBand(0.30f, kBusRearZ - 0.04f, kBusRearBulge + 0.02f,
                       0.68f, kBusRearZ - 0.02f, kBusRearBulge + 0.01f);
    drawRearCurvedCap(0.68f, kBusRearZ + 0.10f, kBusRearZ - 0.02f,
                      kBusRearBulge + 0.01f, kBusHalfW, kBusNoseSegs, true);
    drawRearCurvedCap(0.30f, kBusRearZ + 0.10f, kBusRearZ - 0.04f,
                      kBusRearBulge + 0.02f, kBusHalfW, kBusNoseSegs, false);
    // Rear engine bay vents
    setColor(kCoachRubber);
    for (int i = 0; i < 3; ++i) {
        drawBoxAt(0.0f, 0.78f + 0.12f * static_cast<float>(i), -5.405f, 1.46f, 0.055f, 0.03f);
    }

    // 5. Aerodynamic twin roof HVAC pods (chamfered low-profile units with recessed intake vents)
    applyMaterialSpec(kMatPlastic);
    for (const float pz : {-1.85f, 1.75f}) {
        setColor(kConcreteLight);
        drawBoxAt(0.0f, 3.12f, pz, 1.42f, 0.18f, 2.05f);
        setColor(kConcreteMid);
        drawBoxAt(0.0f, 3.30f, pz, 1.18f, 0.05f, 1.65f);
        setColor(kCoachDashDark);
        drawBoxAt(-0.36f, 3.34f, pz, 0.34f, 0.02f, 0.56f);
        drawBoxAt(0.36f, 3.34f, pz, 0.34f, 0.02f, 0.56f);
    }

    // 6. Side window mullions (5 framed bays per side) + upper/lower dark gaskets + sloped A-pillars
    applyMaterialSpec(kMatSteel);
    setColor(kCoachDashDark);
    const float totalWinLen = kBusSideWinEndZ - kBusSideWinStartZ;
    const float bayPitch = totalWinLen / static_cast<float>(kBusSideWinCount);
    for (const float sx : {-1.0f, 1.0f}) {
        // Horizontal dark window frame rails
        drawBoxAt(sx * (kBusHalfW + 0.008f), kBusWinBotY, 0.5f * (kBusSideWinStartZ + kBusSideWinEndZ),
                  0.03f, 0.045f, totalWinLen);
        drawBoxAt(sx * (kBusHalfW + 0.008f), kBusWinTopY - 0.045f, 0.5f * (kBusSideWinStartZ + kBusSideWinEndZ),
                  0.03f, 0.045f, totalWinLen);
        // Opaque vertical structural pillars dividing the 5 individual windows
        for (int b = 0; b <= kBusSideWinCount; ++b) {
            const float pz = kBusSideWinStartZ + bayPitch * static_cast<float>(b);
            drawBoxAt(sx * (kBusHalfW - 0.01f), kBusWinBotY, pz, 0.095f, kBusWinTopY - kBusWinBotY, kBusSidePillarW);
        }
        // Driver-side (+X) dedicated window frame rails
        if (sx > 0.0f) {
            drawBoxAt(sx * (kBusHalfW - 0.01f), kBusWinBotY, 4.49f, 0.05f, 0.045f, 1.32f);
            drawBoxAt(sx * (kBusHalfW - 0.01f), kBusWinTopY - 0.045f, 4.49f, 0.05f, 0.045f, 1.32f);
        }
        // Sloped front windshield A-pillars
        glPushMatrix();
        glTranslatef(sx * (kBusHalfW - 0.04f), 2.06f, 5.14f);
        glRotatef(-7.5f, 1.0f, 0.0f, 0.0f);
        drawBoxAt(0.0f, -0.64f, 0.0f, 0.13f, 1.28f, 0.14f);
        glPopMatrix();

        // Exterior sculpted coach side-view mirrors anchored at A-pillar corner (z = 5.18)
        drawBoxAt(sx * 1.48f, 2.38f, 5.18f, 0.24f, 0.045f, 0.05f);   // upper mirror arm
        drawBoxAt(sx * 1.46f, 2.04f, 5.20f, 0.20f, 0.040f, 0.045f);  // lower brace
        drawBoxAt(sx * 1.59f, 1.98f, 5.25f, 0.08f, 0.44f, 0.16f);    // mirror housing
        setColor(kCoachChrome);
        drawBoxAt(sx * 1.59f, 2.02f, 5.165f, 0.06f, 0.36f, 0.012f);  // reflective face toward rear
        setColor(kCoachDashDark);
    }

    // 7. Hollow Passenger Cabin Interior (floor deck, aisle runner, walls, curved ceiling, stepwell)
    applyMaterialSpec(kMatMatte);
    // Main raised coach cabin floor deck (y = 1.12, completely above both wheel wells y = 1.10!)
    setColor(kCoachFloorDeck);
    drawBoxAt(0.0f, kBusCabinFloorY - 0.04f, -0.72f, 2.62f, 0.04f, 8.94f);
    // Distinct central aisle runner strip + brushed edge trim
    setColor(kCoachAisleRunner);
    drawBoxAt(0.0f, kBusCabinFloorY + 0.002f, -0.72f, 0.84f, 0.008f, 8.80f);
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    drawBoxAt(-0.43f, kBusCabinFloorY + 0.003f, -0.72f, 0.025f, 0.01f, 8.80f);
    drawBoxAt(0.43f, kBusCabinFloorY + 0.003f, -0.72f, 0.025f, 0.01f, 8.80f);

    // Elevated driver cockpit floor (right/+X side extending forward to nose)
    applyMaterialSpec(kMatMatte);
    setColor(kCoachFloorDeck);
    drawBoxAt(0.66f, kBusCabinFloorY - 0.04f, 4.48f, 1.32f, 0.04f, 1.50f);

    // Curbside passenger entrance stepwell (3 non-slip ribbed steps rising from y=0.46 to y=1.12)
    setColor(kCoachDashDark);
    drawBoxAt(-0.82f, 0.42f, 4.56f, 1.10f, 0.04f, 1.18f);    // bottom entry landing (y=0.46)
    drawBoxAt(-0.62f, 0.64f, 4.56f, 0.72f, 0.04f, 1.18f);    // step 2 (y=0.68)
    drawBoxAt(-0.40f, 0.86f, 4.56f, 0.46f, 0.04f, 1.18f);    // step 3 (y=0.90)
    // Vertical risers closing under-step gaps cleanly
    drawBoxAt(-0.98f, 0.46f, 4.56f, 0.04f, 0.22f, 1.18f);
    drawBoxAt(-0.63f, 0.68f, 4.56f, 0.04f, 0.22f, 1.18f);
    drawBoxAt(-0.19f, 0.90f, 4.56f, 0.04f, 0.22f, 1.18f);
    // Yellow high-visibility tactile step nosings
    setColor(kMarkingYellow);
    drawBoxAt(-0.98f, 0.681f, 4.56f, 0.05f, 0.012f, 1.14f);
    drawBoxAt(-0.63f, 0.901f, 4.56f, 0.05f, 0.012f, 1.14f);
    drawBoxAt(-0.19f, 1.121f, 4.56f, 0.05f, 0.012f, 1.14f);
    // Vertical brushed-steel entrance grab handrail beside stepwell
    applyMaterialSpec(kMatSteel);
    setColor(kCoachChrome);
    glPushMatrix();
    glTranslatef(-1.12f, 0.46f, 4.02f);
    shapes::cylinder(0.024f, 2.02f, 6, false);
    glPopMatrix();

    // Open low modesty safety rail behind driver seat & behind door (keeps cabin sightlines wide open!)
    setColor(kSteelDark);
    drawBoxAt(-0.92f, kBusCabinFloorY, 3.74f, 0.78f, 0.86f, 0.05f);   // low curbside modesty partition
    drawBoxAt(0.76f, kBusCabinFloorY, 3.68f, 0.98f, 0.78f, 0.05f);    // low driver modesty rail

    // Interior wainscot walls & curved interior ceiling liner (inward-facing normals!)
    applyMaterialSpec(kMatMatte);
    setColor(kCoachInteriorWall);
    drawBoxAt(-1.29f, kBusCabinFloorY, -0.72f, 0.02f, 0.34f, 8.86f);
    drawBoxAt(1.29f, kBusCabinFloorY, -0.72f, 0.02f, 0.34f, 8.86f);
    // Rear interior bulkhead lower panel (below rear window)
    drawBoxAt(0.0f, kBusCabinFloorY, -5.16f, 2.58f, 0.46f, 0.04f);

    setColor(kCoachCeilingColor);
    glBegin(GL_QUADS);
    for (int i = 0; i < kBusRoofSegs; ++i) {
        const float s0 = -1.0f + 2.0f * static_cast<float>(i) / static_cast<float>(kBusRoofSegs);
        const float s1 = -1.0f + 2.0f * static_cast<float>(i + 1) / static_cast<float>(kBusRoofSegs);
        const float x0 = s0 * (kBusHalfW - 0.08f), x1 = s1 * (kBusHalfW - 0.08f);
        const float y0 = busRoofY(s0) - 0.08f, y1 = busRoofY(s1) - 0.08f;
        const glm::vec3 n0 = -busRoofNormal(s0);
        const glm::vec3 n1 = -busRoofNormal(s1);
        emitSmoothQuad({x1, y1, 4.96f}, n1, {x0, y0, 4.96f}, n0, {x0, y0, -5.16f}, n0, {x1, y1, -5.16f}, n1);
    }
    glEnd();
    // Slim overhead parcel shelf ledges tucked neatly above window line
    setColor(kCoachInteriorWall);
    drawBoxAt(-1.08f, 2.62f, -0.80f, 0.40f, 0.06f, 8.20f);
    drawBoxAt(1.08f, 2.62f, -0.80f, 0.40f, 0.06f, 8.20f);

    // 8. Curbside passenger doorway frame jambs (preserved exact coords matching rotating door hinge)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(-1.395f, 0.40f, 4.57f, 0.07f, 0.06f, 1.28f);   // doorway bottom sill
    drawBoxAt(-1.395f, 0.46f, 3.97f, 0.07f, 2.08f, 0.08f);   // doorway rear jamb
    drawBoxAt(-1.395f, 0.46f, 5.18f, 0.07f, 2.08f, 0.06f);   // doorway front jamb

    // 9. Static Driver Cockpit Assembly (wrapped dash, switches, pedals, seat, column shaft, farebox)
    applyMaterialSpec(kMatPlastic);
    drawBusDriverCockpitStatic();

    // 10. Front & rear undercarriage axle beams connecting inner wheel well bulkheads
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(-0.82f, 0.50f, kBusFrontAxleZ);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    shapes::cylinder(0.045f, 1.64f, 6, false);
    glPopMatrix();
    glPushMatrix();
    glTranslatef(-1.00f, 0.50f, kBusRearAxleZ);
    glRotatef(-90.0f, 0.0f, 0.0f, 1.0f);
    shapes::cylinder(0.050f, 2.00f, 6, false);
    glPopMatrix();

    glPopAttrib();
}

void drawBusDynamicLights(float daylight) {
    const float nf = computeNightFactor(daylight);
    glPushAttrib(GL_LIGHTING_BIT);
    applyMaterialSpec(kMatPlastic);

    // Front dual-projector headlights positioned on the curved front bow (z ~ 5.46..5.52)
    setColor(nf > 0.05f ? kEmitHeadlight : Rgb{0.84f, 0.87f, 0.90f});
    setEmissionRgb(kEmitHeadlight.r * nf * 0.95f,
                   kEmitHeadlight.g * nf * 0.92f,
                   kEmitHeadlight.b * nf * 0.78f);
    for (const float hx : {-0.96f, 0.96f}) {
        const float hz = busFrontZ(hx, kBusFrontCornerZ + 0.02f, kBusFrontBulge);
        glPushMatrix();
        glTranslatef(hx, 0.88f, hz);
        glScalef(0.24f, 0.12f, 0.08f);
        drawSmoothIcoSphere(1.0f);
        glPopMatrix();
    }
    // Subtle amber front turn indicators & top front marker lamps
    setColor(nf > 0.05f ? kCoachAmber : Rgb{0.76f, 0.52f, 0.16f});
    setEmissionRgb(kCoachAmber.r * nf * 0.75f, kCoachAmber.g * nf * 0.65f, kCoachAmber.b * nf * 0.25f);
    for (const float ix : {-1.24f, 1.24f}) {
        const float iz = busFrontZ(ix, kBusFrontCornerZ + 0.01f, kBusFrontBulge);
        drawBoxAt(ix, 0.84f, iz, 0.14f, 0.075f, 0.05f);
    }
    for (const float mx : {-1.12f, 0.0f, 1.12f}) {
        const float mz = busFrontZ(mx, kBusFrontCornerZ - 0.24f, kBusFrontBulge - 0.16f);
        drawBoxAt(mx, 2.91f, mz, 0.09f, 0.045f, 0.035f);
    }

    // Rear taillights + center high-mount brake strip
    setColor(nf > 0.05f ? kEmitTaillight : Rgb{0.58f, 0.14f, 0.12f});
    setEmissionRgb(kEmitTaillight.r * nf * 0.88f,
                   kEmitTaillight.g * nf * 0.25f,
                   kEmitTaillight.b * nf * 0.20f);
    for (const float tx : {-1.02f, 1.02f}) {
        const float tz = busRearZ(tx, kBusRearZ - 0.02f, kBusRearBulge);
        drawBoxAt(tx, 0.74f, tz, 0.34f, 0.22f, 0.05f);
    }
    drawBoxAt(0.0f, 2.58f, -5.39f, 0.72f, 0.05f, 0.035f);  // high-mount brake bar

    // Subtle interior cockpit instrument glow & cabin ceiling strip at night (NEVER emissive glass!)
    setColor({0.20f, 0.76f, 0.94f});
    setEmissionRgb(0.18f * (0.25f + 0.75f * nf),
                   0.72f * (0.25f + 0.75f * nf),
                   0.92f * (0.25f + 0.75f * nf));
    drawBoxAt(0.72f, 1.72f, 5.04f, 0.42f, 0.085f, 0.04f);   // instrument cluster dials
    setColor({0.32f, 0.54f, 0.86f});
    setEmissionRgb(0.22f * (0.20f + 0.80f * nf),
                   0.42f * (0.20f + 0.80f * nf),
                   0.72f * (0.20f + 0.80f * nf));
    drawBoxAt(0.26f, 1.66f, 4.96f, 0.22f, 0.14f, 0.04f);    // central infotainment panel

    setColor(nf > 0.05f ? kEmitLampWarm : kConcreteLight);
    setEmissionRgb(kEmitLampWarm.r * nf * 0.45f,
                   kEmitLampWarm.g * nf * 0.42f,
                   kEmitLampWarm.b * nf * 0.32f);
    drawBoxAt(0.0f, 3.04f, -0.30f, 0.16f, 0.025f, 7.60f);   // soft warm interior ceiling LED strip

    glPopAttrib();
}

void drawBusStaticGlassGeometry() {
    // Non-emissive translucent curved windshield, individual side windows, driver window & rear window.
    // Rendered strictly AFTER all opaque exterior, interior cabin, seats, cockpit & interior lights.
    beginBusGlassState(kCoachGlassTint, 0.22f);

    // 1. Curved sloped front panoramic windshield (6 segments matching curved nose & A-pillar rake)
    drawFrontCurvedBand(1.46f, kBusFrontCornerZ - 0.06f, kBusFrontBulge - 0.06f,
                        2.66f, kBusFrontCornerZ - 0.18f, kBusFrontBulge - 0.09f,
                        kBusHalfW - 0.08f, kBusNoseSegs, true);

    // 2. Individual framed passenger side windows (5 panes per side between dark opaque mullions)
    glColor4f(kCoachGlassTint.r, kCoachGlassTint.g, kCoachGlassTint.b, 0.26f);
    const float totalWinLen = kBusSideWinEndZ - kBusSideWinStartZ;
    const float bayPitch = totalWinLen / static_cast<float>(kBusSideWinCount);
    for (const float sx : {-1.0f, 1.0f}) {
        const float x = sx * (kBusHalfW - 0.02f);
        for (int b = 0; b < kBusSideWinCount; ++b) {
            const float z0 = kBusSideWinStartZ + bayPitch * static_cast<float>(b) + kBusSidePillarW * 0.5f;
            const float z1 = kBusSideWinStartZ + bayPitch * static_cast<float>(b + 1) - kBusSidePillarW * 0.5f;
            glBegin(GL_QUADS);
            if (sx > 0.0f) {
                emitQuad({x, kBusWinBotY + 0.045f, z1}, {x, kBusWinBotY + 0.045f, z0},
                         {x, kBusWinTopY - 0.045f, z0}, {x, kBusWinTopY - 0.045f, z1});
            } else {
                emitQuad({x, kBusWinBotY + 0.045f, z0}, {x, kBusWinBotY + 0.045f, z1},
                         {x, kBusWinTopY - 0.045f, z1}, {x, kBusWinTopY - 0.045f, z0});
            }
            glEnd();
        }
    }

    // 3. Driver-side (+X) framed cab window
    {
        const float x = kBusHalfW - 0.02f;
        glBegin(GL_QUADS);
        emitQuad({x, kBusWinBotY + 0.045f, 5.14f}, {x, kBusWinBotY + 0.045f, 3.84f},
                 {x, kBusWinTopY - 0.045f, 3.84f}, {x, kBusWinTopY - 0.045f, 5.14f});
        glEnd();
    }

    // 4. Framed rear window
    drawRearCurvedBand(1.58f, kBusRearZ - 0.01f, kBusRearBulge,
                       2.52f, kBusRearZ - 0.01f, kBusRearBulge,
                       1.08f, 4);

    endBusGlassState();
}

template <typename Fn>
GLuint compileList(Fn&& fn) {
    const GLuint id = glGenLists(1);
    glNewList(id, GL_COMPILE);
    fn();
    glEndList();
    return id;
}

}  // namespace

void drawPlatformColumn(float radialScale) {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Concrete footing plinth (matte concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    glPushMatrix();
    glScalef(radialScale, 1.0f, radialScale);
    drawBoxAt(0.0f, 0.0f, 0.0f, 0.90f, 0.45f, 0.90f);
    glPopMatrix();

    // 2. Main vertical steel column shaft (polished structural steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.22f, 2.75f, 6, false);
    glPopMatrix();

    // 3. Decorative collar ring (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitOrange);
    glPushMatrix();
    glTranslatef(0.0f, 3.15f, 0.0f);
    glScalef(radialScale, 1.0f, radialScale);
    shapes::cylinder(0.28f, 0.20f, 6, false);
    glPopMatrix();

    // 4 & 5. Two angled Y-struts reaching front (-z / +z) to support the canopy (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    for (const float dir : {-1.0f, 1.0f}) {
        glPushMatrix();
        glTranslatef(0.0f, 3.25f, 0.0f);
        glRotatef(dir * 38.0f, 1.0f, 0.0f, 0.0f);  // non-Y axis rotation
        shapes::cylinder(0.12f, 1.85f, 6, false);
        glPopMatrix();
    }

    // 6. Top spreader beam linking the two strut tips (matte precast concrete)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 4.48f, 0.0f, 0.45f * radialScale, 0.14f, 2.8f);
    glPopAttrib();
}

void drawTransitLamp() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Hexagonal concrete base plinth (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    shapes::cylinder(0.26f, 0.45f, 6, true);

    // 2. Main steel mast (polished)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    glPushMatrix();
    glTranslatef(0.0f, 0.45f, 0.0f);
    shapes::cylinder(0.09f, 4.55f, 6, false);
    glPopMatrix();

    // 3. Cantilever bracket arm reaching toward +z (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 4.95f, 0.0f);
    glRotatef(75.0f, 1.0f, 0.0f, 0.0f);
    shapes::cylinder(0.06f, 1.35f, 6, false);
    glPopMatrix();

    // 4. Luminaire housing hood (semi-gloss enamel)
    applyMaterialSpec(kMatPlastic);
    setColor(kTransitBlue);
    drawBoxAt(0.0f, 5.26f, 1.35f, 0.46f, 0.14f, 0.85f);

    // 5. Light diffuser lens (unlit base; dynamic night glow drawn in drawNightEmissiveOverlays)
    applyMaterialSpec(kMatMatte);
    setColor({0.86f, 0.85f, 0.80f});
    drawBoxAt(0.0f, 5.19f, 1.35f, 0.36f, 0.07f, 0.70f);
    glPopAttrib();
}

void drawStylizedTree() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1. Square raised planter curb (matte concrete) & planar soil bed (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 2.2f, 0.30f, 2.2f);

    setColor(kTrunkBrown);
    glPushMatrix();
    glTranslatef(0.0f, 0.305f, 0.0f);
    shapes::plane(1.9f, 1.9f);
    glPopMatrix();

    // 3. Trunk
    glPushMatrix();
    glTranslatef(0.0f, 0.30f, 0.0f);
    shapes::cylinder(0.20f, 2.20f, 6, false);
    glPopMatrix();

    // 4, 5, 6. Three layered foliage clusters (matte foliage)
    applyMaterialSpec(kMatGrass);
    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(0.0f, 3.05f, 0.0f);
    glScalef(1.55f, 1.10f, 1.45f);
    shapes::sphere(1.0f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenB);
    glPushMatrix();
    glTranslatef(0.55f, 3.60f, 0.35f);
    glScalef(1.05f, 0.90f, 1.05f);
    shapes::sphere(0.95f, 10, 6);
    glPopMatrix();

    setColor(kLeafGreenA);
    glPushMatrix();
    glTranslatef(-0.45f, 4.05f, -0.25f);
    glScalef(0.95f, 1.10f, 0.90f);
    shapes::sphere(0.85f, 10, 6);
    glPopMatrix();
    glPopAttrib();
}

void drawWaitingBenchUnit() {
    glPushAttrib(GL_LIGHTING_BIT);
    // 1 & 2. Two concrete leg pedestals (matte)
    applyMaterialSpec(kMatConcrete);
    setColor(kConcreteMid);
    drawBoxAt(-0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);
    drawBoxAt(0.85f, 0.0f, 0.0f, 0.18f, 0.42f, 0.56f);

    // 3. Wooden contoured seat deck (semi-gloss varnished wood)
    applyMaterialSpec(kMatWood);
    setColor(kWoodWarm);
    drawBoxAt(0.0f, 0.42f, 0.0f, 2.10f, 0.06f, 0.46f);

    // 4. Angled backrest (non-Y rotation)
    glPushMatrix();
    glTranslatef(0.0f, 0.72f, -0.25f);
    glRotatef(-14.0f, 1.0f, 0.0f, 0.0f);
    shapes::box(2.10f, 0.38f, 0.06f);
    glPopMatrix();

    // 5. Central metal armrest divider (polished steel)
    applyMaterialSpec(kMatSteel);
    setColor(kSteelDark);
    drawBoxAt(0.0f, 0.48f, -0.02f, 0.06f, 0.22f, 0.48f);
    glPopAttrib();
}

BusDisplayLists buildBusDisplayLists() {
    BusDisplayLists lists;
    lists.staticSkirt = compileList(drawBusSkirtGeometry);
    lists.staticBody = compileList(drawBusBodyPanelsGeometry);
    lists.staticNeutral = compileList(drawBusStaticNeutralGeometry);
    lists.staticGlass = compileList(drawBusStaticGlassGeometry);
    lists.passengerSeat = compileList(drawCoachPassengerSeatGeometry);
    lists.wheelAssembly = compileList(drawBusWheelGeometry);
    lists.steeringWheel = compileList(drawBusSteeringWheel);
    lists.doorFrame = compileList(drawBusDoorFrameGeometry);
    lists.doorSkirt = compileList(drawBusDoorSkirtGeometry);
    lists.doorGlass = compileList(drawBusDoorGlassGeometry);
    lists.rampThreshold = compileList(drawBoardingRampThreshold);
    lists.rampLeaf = compileList(drawTelescopicBoardingRampLeaf);
    return lists;
}

void drawCoachBus(const BusPlacement& spec, const BusDoorAnim& doorAnim, const BusDisplayLists* lists,
                  float daylight) {
    // Level 1 (Root): Bus Root Transform = T(spec.x, spec.y, spec.z) * Ry(spec.yawDeg).
    // Local +Z is forward (windshield/headlights), +Y is up, -X is curbside (passenger side).
    glPushAttrib(GL_LIGHTING_BIT);
    glPushMatrix();
    glTranslatef(spec.x, spec.y, spec.z);
    glRotatef(spec.yawDeg, 0.0f, 1.0f, 0.0f);

    // 1 & 2. Polished livery-colored skirt (w/ wheel arch cutouts & luggage doors) and aerodynamic shell
    applyMaterialSpec(kMatBusBody);
    setColor(spec.stripeColor);
    if (lists && lists->staticSkirt != 0) {
        glCallList(lists->staticSkirt);
    } else {
        drawBusSkirtGeometry();
    }

    setColor(spec.bodyColor);
    if (lists && lists->staticBody != 0) {
        glCallList(lists->staticBody);
    } else {
        drawBusBodyPanelsGeometry();
    }

    // 3. Shared opaque wheel wells, luggage seams, bumpers, mirrors, cabin deck, walls & driver cockpit
    if (lists && lists->staticNeutral != 0) {
        glCallList(lists->staticNeutral);
    } else {
        drawBusStaticNeutralGeometry();
    }

    // 4. 1+1 Coach Passenger Seating (7 rows x 2 seats = 14 seats/bus, clear 1.12 m central aisle)
    for (const float rz : kBusSeatRowZ) {
        for (const float sx : kBusSeatX) {
            glPushMatrix();
            glTranslatef(sx, kBusCabinFloorY, rz);
            if (lists && lists->passengerSeat != 0) {
                glCallList(lists->passengerSeat);
            } else {
                drawCoachPassengerSeatGeometry();
            }
            glPopMatrix();
        }
    }

    // 5. Dynamic day/night-aware emissive headlights, taillights, cockpit gauges & subtle cabin LED strip
    drawBusDynamicLights(daylight);

    // 6. Dynamic Steering Wheel Pivot attached at top of tilted steering column:
    //   Level 2: T(0.72, 1.66, 4.98) * Rx(-38 deg)
    //   Level 3: T(0.0, 0.38, 0.0) * Ry(steeringWheelDeg)
    applyMaterialSpec(kMatPlastic);
    glPushMatrix();
    glTranslatef(0.72f, 1.66f, 4.98f);
    glRotatef(-38.0f, 1.0f, 0.0f, 0.0f);
    glTranslatef(0.0f, 0.38f, 0.0f);
    glRotatef(doorAnim.steeringWheelDeg, 0.0f, 1.0f, 0.0f);
    if (lists && lists->steeringWheel != 0) {
        glCallList(lists->steeringWheel);
    } else {
        drawBusSteeringWheel();
    }
    glPopMatrix();

    // 7. Four wheel assemblies (Bus -> T(mount) -> Ry(steerDeg) -> Rx(wheelSpinDeg) -> Wheel)
    //    Wheel center |x| = 1.25 m, radius = 0.50 m, recessed wheel wells give full +/-36 deg clearance!
    drawBusWheelAssembly(-kBusWheelCenterX, kBusWheelRadius, kBusFrontAxleZ, true,
                         doorAnim.frontSteerDeg, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(kBusWheelCenterX, kBusWheelRadius, kBusFrontAxleZ, false,
                         doorAnim.frontSteerDeg, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(-kBusWheelCenterX, kBusWheelRadius, kBusRearAxleZ, true,
                         0.0f, doorAnim.wheelSpinDeg, lists);
    drawBusWheelAssembly(kBusWheelCenterX, kBusWheelRadius, kBusRearAxleZ, false,
                         0.0f, doorAnim.wheelSpinDeg, lists);

    // 8. Translucent curved windshield, framed side windows, driver & rear glass (AFTER all opaque interior!)
    if (lists && lists->staticGlass != 0) {
        glCallList(lists->staticGlass);
    } else {
        drawBusStaticGlassGeometry();
    }

    // -----------------------------------------------------------------------
    // 4-Level Moving Hierarchical Passenger Door & Telescopic Boarding Ramp:
    //   Level 1: Bus Root                [T(spec.pos) * Ry(spec.yaw)]
    //   Level 2: Passenger Door Hinge    [T(-1.40, 0.46, 5.15) * Ry(doorAngleDeg)]
    //   Level 3: Door Leaf + Ramp Pivot  [T(0.59, rampY, rampZ) * Rx(-rampTiltDeg)]
    //   Level 4: Boarding Ramp Geometry
    // -----------------------------------------------------------------------
    glPushMatrix();
    glTranslatef(-1.40f, 0.46f, 5.15f);
    glRotatef(doorAnim.doorAngleDeg, 0.0f, 1.0f, 0.0f);

    drawBusPassengerDoorLeaf(spec.stripeColor, lists);
    if (lists && lists->rampThreshold != 0) {
        glCallList(lists->rampThreshold);
    } else {
        drawBoardingRampThreshold();
    }

    // Level 3 -> Level 4: Telescopic Boarding Ramp extending along hinge -Z (outward -X when open).
    const float rampProgress =
        (kBusRampExtendedM > 1e-5f) ? std::clamp(doorAnim.rampExtensionM / kBusRampExtendedM, 0.0f, 1.0f) : 0.0f;
    const float slideU = std::clamp(rampProgress / 0.85f, 0.0f, 1.0f);
    const float liftU = (rampProgress > 0.85f) ? easeInOutCubic((rampProgress - 0.85f) / 0.15f) : 0.0f;
    const float rampZ = -0.02f - 1.038f * slideU;
    const float rampY = -0.052f * (1.0f - liftU);

    glPushMatrix();
    glTranslatef(0.59f, rampY, rampZ);
    glRotatef(-doorAnim.rampTiltDeg, 1.0f, 0.0f, 0.0f);
    if (lists && lists->rampLeaf != 0) {
        glCallList(lists->rampLeaf);
    } else {
        drawTelescopicBoardingRampLeaf();
    }
    glPopMatrix();

    glPopMatrix();  // end Passenger Door Hinge

    glPopMatrix();  // end Bus Root
    glPopAttrib();
}

void drawAllReusableAssets(bool includeBuses) {
    // 1. Platform columns (5 instances)
    for (const auto& col : kPlatformColumns) {
        glPushMatrix();
        glTranslatef(col.x, kPlatformDeckY, col.z);
        glRotatef(col.yawDeg, 0.0f, 1.0f, 0.0f);
        drawPlatformColumn(col.radialScale);
        glPopMatrix();
    }

    // 2. Transit lamps (6 instances)
    for (const auto& lamp : kTransitLamps) {
        glPushMatrix();
        glTranslatef(lamp.x, lamp.y, lamp.z);
        glRotatef(lamp.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(lamp.heightScale, lamp.heightScale, lamp.heightScale);
        drawTransitLamp();
        glPopMatrix();
    }

    // 3. Stylized trees (6 instances)
    for (const auto& tree : kStylizedTrees) {
        glPushMatrix();
        glTranslatef(tree.x, tree.y, tree.z);
        glRotatef(tree.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(tree.scaleX, tree.scaleY, tree.scaleZ);
        drawStylizedTree();
        glPopMatrix();
    }

    // 4. Waiting benches (5 instances)
    for (const auto& bench : kWaitingBenches) {
        glPushMatrix();
        glTranslatef(bench.x, bench.y, bench.z);
        glRotatef(bench.yawDeg, 0.0f, 1.0f, 0.0f);
        glScalef(bench.lengthScale, 1.0f, 1.0f);
        drawWaitingBenchUnit();
        glPopMatrix();
    }

    // 5. Static coach buses (when compiled into static display list)
    if (includeBuses) {
        for (const auto& bus : kStaticBuses) {
            drawCoachBus(bus);
        }
    }
}

void drawBranchRecursive(int depth, float length, float radius) {
    setColor(kTrunkBrown);
    shapes::cylinder(radius, length, 6, true);

    glPushMatrix();
    glTranslatef(0.0f, length, 0.0f);

    if (depth <= 1) {
        setColor(kLeafGreenA);
        glScalef(1.25f, 0.85f, 1.25f);
        shapes::sphere(length * 0.55f, 6, 4);
        glPopMatrix();
        return;
    }

    for (int i = 0; i < 3; ++i) {
        glPushMatrix();
        const float yawDeg = 120.0f * static_cast<float>(i) + 25.0f * static_cast<float>(depth);
        glRotatef(yawDeg, 0.0f, 1.0f, 0.0f);
        glRotatef(32.0f, 0.0f, 0.0f, 1.0f);
        drawBranchRecursive(depth - 1, length * 0.72f, radius * 0.66f);
        glPopMatrix();
    }
    glPopMatrix();
}

void drawRecursiveTree(int depth) {
    // Optional raised planter base
    setColor(kConcreteLight);
    drawBoxAt(0.0f, 0.0f, 0.0f, 1.8f, 0.25f, 1.8f);

    glPushMatrix();
    glTranslatef(0.0f, 0.25f, 0.0f);
    drawBranchRecursive(depth, 1.35f, 0.14f);
    glPopMatrix();
}

}  // namespace team18
