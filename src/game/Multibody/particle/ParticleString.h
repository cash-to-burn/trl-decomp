#ifndef GAME_MULTIBODY_PARTICLE_PARTICLESTRING_H
#define GAME_MULTIBODY_PARTICLE_PARTICLESTRING_H

#include <cstddef>
#include "cdc/runtime/cdcMath/Math.h"

// PDB: ParticleStringParameters (size: 0x34)
struct ParticleStringParameters {
    float linearDensity;    // 0x00
    float damping;          // 0x04
    float softness;         // 0x08
    float beta;             // 0x0c
    float mu;               // 0x10
    float gravity;          // 0x14
    float bendingStiffness; // 0x18
    float taper;            // 0x1c
    float minSegmentLength; // 0x20
    int iterations;         // 0x24
    float sleepVelocity;    // 0x28
    float sleepTime;        // 0x2c
    bool allowSleep;        // 0x30
};
static_assert(sizeof(ParticleStringParameters) == 0x34, "ParticleStringParameters size mismatch");

// PDB: ParticleString (size: 0x2630)
class alignas(16) ParticleString {
public:
    enum {
        MAX_PARTICLES = 25,
        MAX_COLLISION_PLANES = 2,
        MAX_CONSTRAINTS = 100
    };

    // PDB: ParticleString::CollisionPlane (size: 0x20)
    struct alignas(16) CollisionPlane {
        cdc::Vector3 normal; // 0x00
        float offset;        // 0x10
    };

    // PDB: ParticleString::Particle (size: 0x60)
    struct alignas(16) Particle {
        cdc::Vector3 x;   // 0x00
        cdc::Vector3 v;   // 0x10
        cdc::Vector3 f;   // 0x20
        float mass;       // 0x30
        float invMass;    // 0x34
        float lambda[4];  // 0x38
        float length0;    // 0x48
        float length;     // 0x4c
        signed char plane;// 0x50
        bool animated;    // 0x51
    };

    // PDB: 0x0051d870 (Retail: 0x0051bd40)
    ParticleString();
    // PDB: 0x0051d490 (Retail: 0x0051b960)
    ~ParticleString();

    static ParticleString* GetListHead() { return head; }
    ParticleString* GetNext() const { return next; }

    // PDB: 0x0051d8a0 (Retail: 0x0051bd70)
    void Init(const ParticleStringParameters& p, const cdc::Vector3& p1, const cdc::Vector3& v1, const cdc::Vector3& p2, const cdc::Vector3& v2);
    // PDB: 0x0051d4c0 (Retail: 0x0051b990)
    void AddCollisionPlane(const cdc::Vector3& normal, float offset);
    // PDB: 0x0051d510 (Retail: 0x0051b9e0)
    int GetCollisionPlanes(cdc::Vector3* normals, float* offsets);

    // PDB: 0x0051dba0 (Retail: 0x0051c070)
    void Perturb(float magnitude);
    // PDB: 0x0051dc00 (Retail: 0x0051c0d0)
    void Explosion(const cdc::Vector3& position, float radius, float force);
    // PDB: 0x0051dde0 / 0x0051de80 (Retail: 0x0051c350)
    void Wind(const cdc::Vector3& wind);
    // PDB: 0x0051ddd0 (Retail: 0x0051c2a0)
    void Kick(const cdc::Vector3& position, float radius, const cdc::Vector3& impulse);

    int GetNumParticles() const { return n; }
    float GetSegmentLength(int i) const { return particle[i].length0; }

    // PDB: 0x00558a30 (Retail: 0x00556940)
    void SetAnimated(int i, const cdc::Vector3& pos, const cdc::Vector3& vel);
    // PDB: 0x00558a90 (Retail: 0x005569a0)
    void ClearAnimated();
    bool IsAnimated(int i) const { return particle[i].animated; }

    cdc::Vector3 GetPosition(int i) const { return particle[i].x; }
    cdc::Vector3 GetEndPoint1() const { return particle[0].x; }
    cdc::Vector3 GetEndPoint2() const { return particle[n - 1].x; }
    // PDB: 0x00558960 (Retail: 0x00556870)
    cdc::Vector3 GetFloatingPoint1() const;
    // PDB: 0x005589c0 (Retail: 0x005568d0)
    cdc::Vector3 GetFloatingPoint2() const;

    float ComputeLength() const;

    // PDB: 0x0051ebb0 (Retail: 0x0051d080)
    void Relocate(const cdc::Vector3& offset);
    void SetSleep(bool s) { sleeping = s; sleepTimer = 0.0f; }
    bool IsSleeping() const { return sleeping; }

    // PDB: 0x0051ea60 (Retail: 0x0051cf30)
    void Step(float dt);
    // PDB: 0x0051e8d0 (Retail: 0x0051cda0)
    void CorrectPositions();

private:
    // PDB: 0x0051d790 (Retail: 0x0051bc60)
    void UpdateSleep(float dt);
    // PDB: 0x0051ded0 (Retail: 0x0051c3a0)
    void ComputeForces();
    // PDB: 0x0051e020 (Retail: 0x0051c4f0)
    int ComputeConstraints();
    // PDB: 0x0051d570 (Retail: 0x0051ba40)
    void ComputeRHS(int m);
    // PDB: 0x0051e520 (Retail: 0x0051c9f0)
    void ComputeConstraintForce(int m);
    // PDB: 0x0051e630 (Retail: 0x0051cb00)
    void SolveLCP(int m);
    // PDB: 0x0051d6e0 (Retail: 0x0051bbb0)
    void StoreLambda();

    static ParticleString* head; // 0x01116234

    ParticleString* next;                               // 0x0000
    ParticleStringParameters params;                    // 0x0004
    CollisionPlane collisionPlane[MAX_COLLISION_PLANES];// 0x0040
    int numCollisionPlanes;                             // 0x0080
    Particle particle[MAX_PARTICLES];                   // 0x0090
    cdc::Vector3 J[MAX_CONSTRAINTS][2];                 // 0x09f0
    float c[MAX_CONSTRAINTS];                           // 0x1670
    float b[MAX_CONSTRAINTS];                           // 0x1800
    float lo[MAX_CONSTRAINTS];                          // 0x1990
    float hi[MAX_CONSTRAINTS];                          // 0x1b20
    float lambda[MAX_CONSTRAINTS];                      // 0x1cb0
    float d[MAX_CONSTRAINTS];                           // 0x1e40
    float softness[MAX_CONSTRAINTS];                    // 0x1fd0
    int JMap[MAX_CONSTRAINTS][2];                       // 0x2160
    cdc::Vector3 fc[MAX_PARTICLES];                     // 0x2480
    float totalLength;                                  // 0x2610
    float minSegmentLength;                             // 0x2614
    float smallLength;                                  // 0x2618
    float inv_dt;                                       // 0x261c
    int n;                                              // 0x2620
    float sleepTimer;                                   // 0x2624
    bool sleeping;                                      // 0x2628

    static void ValidateLayout()
    {
        static_assert(offsetof(ParticleString, collisionPlane) == 0x40, "collisionPlane offset mismatch");
        static_assert(offsetof(ParticleString, numCollisionPlanes) == 0x80, "numCollisionPlanes offset mismatch");
        static_assert(offsetof(ParticleString, particle) == 0x90, "particle offset mismatch");
        static_assert(offsetof(ParticleString, J) == 0x9f0, "J offset mismatch");
        static_assert(offsetof(ParticleString, c) == 0x1670, "c offset mismatch");
        static_assert(offsetof(ParticleString, JMap) == 0x2160, "JMap offset mismatch");
        static_assert(offsetof(ParticleString, fc) == 0x2480, "fc offset mismatch");
        static_assert(offsetof(ParticleString, totalLength) == 0x2610, "totalLength offset mismatch");
        static_assert(offsetof(ParticleString, n) == 0x2620, "n offset mismatch");
    }
};

static_assert(sizeof(ParticleString::CollisionPlane) == 0x20, "CollisionPlane size mismatch");
static_assert(sizeof(ParticleString::Particle) == 0x60, "Particle size mismatch");
static_assert(sizeof(ParticleString) == 0x2630, "ParticleString size mismatch");

#endif // GAME_MULTIBODY_PARTICLE_PARTICLESTRING_H
