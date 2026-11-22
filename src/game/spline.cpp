#include "game/spline.h"

#include <cmath>
#include <cfloat>

template <typename TSpline>
void SplineSetFrameNumber(SplineState* state, TSpline* spline, float frame)
{
    if (frame > spline->count) {
        frame = spline->count;
    }
    if (frame < 0.0f) {
        frame = 0.0f;
    }
    state->t = frame;

    const uint16_t numKeys = spline->numKeys;
    const int limit = static_cast<int>(numKeys) - 1;
    uint16_t keyIdx = 0;
    for (; static_cast<int>(keyIdx) < limit; ++keyIdx) {
        if (frame <= spline->keys[keyIdx + 1].t0) {
            state->currKey = keyIdx;
            return;
        }
    }
    state->currKey = static_cast<uint16_t>(numKeys - 1);
}

template <typename TSpline>
void SplineStep(SplineState* state, TSpline* spline, float delta)
{
    const uint16_t numKeys = spline->numKeys;
    if (numKeys == 1 || spline->count <= 0.0f) {
        state->t = 0.0f;
        state->currKey = 0;
        return;
    }

    float t = (state->t >= 0.0f) ? state->t : 0.0f;
    const uint16_t lastKey = static_cast<uint16_t>(numKeys - 1);
    uint16_t key = (lastKey < state->currKey) ? lastKey : state->currKey;
    t += delta;

    if (delta > 0.0f) {
        while (t > spline->keys[key].tf) {
            if (key == lastKey) {
                if ((spline->flags & 0x06) != 0) {
                    t -= spline->count;
                    key = 0;
                } else {
                    t = spline->count;
                    break;
                }
            } else {
                ++key;
            }
        }
    } else if (delta < 0.0f) {
        while (t < spline->keys[key].t0) {
            if (key == 0) {
                if ((spline->flags & 0x06) != 0) {
                    t += spline->count;
                    key = lastKey;
                } else {
                    t = 0.0f;
                    break;
                }
            } else {
                --key;
            }
        }
    }

    state->t = t;
    state->currKey = key;
}

// Explicit template instantiations matching PDB/retail symbols:
// 0x00468800 (PDB: 0x0046a1c0) & 0x00468890 (PDB: 0x0046a250)
template void SplineSetFrameNumber<Spline>(SplineState* state, Spline* spline, float frame);
template void SplineStep<Spline>(SplineState* state, Spline* spline, float delta);
// 0x00468a00 (PDB: 0x0046a3c0) & 0x00468a90 (PDB: 0x0046a450)
template void SplineSetFrameNumber<RSpline>(SplineState* state, RSpline* spline, float frame);
template void SplineStep<RSpline>(SplineState* state, RSpline* spline, float delta);

// 0x00467d50 (PDB: 0x00469710 / ?GetPoint@Spline@@QBE?AVVector3@cdc@@GM@Z)
cdc::Vector3 Spline::GetPoint(uint16_t key, float t) const
{
    const SplineKey& k0 = keys[key];
    const SplineKey& k1 = keys[key + 1];
    const float u = (t - k0.t0) * k0.invCount;

    if (u <= 0.0f || static_cast<int>(key) == static_cast<int>(numKeys) - 1) {
        return k0.point;
    }
    if (u >= 1.0f) {
        return k1.point;
    }

    const float u2 = u * u;
    if ((flags & 0x08) != 0) {
        const float omp = 1.0f - u;
        const float omp2 = omp * omp;
        return k0.point * (omp2 * omp)
             + k0.d2 * (3.0f * omp2 * u)
             + k1.d1 * (3.0f * omp * u2)
             + k1.point * (u2 * u);
    }

    const float u3 = u2 * u;
    const float threeU2 = 3.0f * u2;
    const float twoU3 = 2.0f * u3;
    return k0.point * (twoU3 - threeU2 + 1.0f)
         + k0.d1 * (u3 - 2.0f * u2 + u)
         + k1.d2 * (u3 - u2)
         + k1.point * (threeU2 - twoU3);
}

// 0x00467fd0 (PDB: 0x00469990 / ?GetPoint@Spline@@QBE?AVVector3@cdc@@PBUSplineState@@@Z)
cdc::Vector3 Spline::GetPoint(const SplineState& state) const
{
    return GetPoint(state.currKey, state.t);
}

// 0x00468020 (PDB: 0x004699e0 / ?FindTargetGlobal@Spline@@QBE?AVVector3@cdc@@PAUSplineState@@ABV23@@Z)
cdc::Vector3 Spline::FindTargetGlobal(SplineState* state, const cdc::Vector3& target) const
{
    if (numKeys == 1) {
        state->t = 0.0f;
        state->currKey = 0;
        return keys[0].point;
    }

    float bestDistSq = FLT_MAX;
    uint16_t closestKey = 0;
    for (uint16_t i = 0; i < numKeys; ++i) {
        const cdc::Vector3 diff = keys[i].point - target;
        const float distSq = cdc::Dot3(diff, diff);
        if (distSq <= bestDistSq) {
            bestDistSq = distSq;
            closestKey = i;
        }
    }

    uint16_t startKey;
    uint16_t endKey;
    if (closestKey == 0) {
        startKey = 0;
        endKey = 1;
    } else if (static_cast<int>(closestKey) == static_cast<int>(numKeys) - 1) {
        startKey = static_cast<uint16_t>(numKeys - 2);
        endKey = static_cast<uint16_t>(numKeys - 1);
    } else {
        startKey = static_cast<uint16_t>(closestKey - 1);
        endKey = static_cast<uint16_t>(closestKey + 1);
    }

    uint16_t bestKey = startKey;
    float bestT = keys[startKey].t0;
    float minSampleDistSq = FLT_MAX;

    for (uint16_t k = startKey; k < endKey; ++k) {
        float t = keys[k].t0;
        while (t <= keys[k].tf) {
            const cdc::Vector3 p = GetPoint(k, t);
            const cdc::Vector3 diff = p - target;
            const float distSq = cdc::Dot3(diff, diff);
            if (distSq <= minSampleDistSq) {
                minSampleDistSq = distSq;
                bestKey = k;
                bestT = t;
            }
            t += 1.0f;
        }
    }

    state->currKey = bestKey;
    state->t = bestT;
    return GetPoint(bestKey, bestT);
}

// 0x004681f0 (PDB: 0x00469bb0 / ?GetQuaternion@RSpline@@QBE?AVQuat@cdc@@GM@Z)
cdc::Quat RSpline::GetQuaternion(uint16_t key, float t) const
{
    const RSplineKey& k0 = keys[key];
    const RSplineKey& k1 = keys[key + 1];
    const float u = (t - k0.t0) * k0.invCount;

    if (u <= 0.0f || numKeys == 1) {
        return k0.q;
    }
    if (u >= 1.0f) {
        return k1.q;
    }
    return cdc::Slerp(k0.q, k1.q, u);
}

// 0x004682a0 (PDB: 0x00469c60 / ?GetQuaternion@RSpline@@QBE?AVQuat@cdc@@PBUSplineState@@@Z)
cdc::Quat RSpline::GetQuaternion(const SplineState& state) const
{
    return GetQuaternion(state.currKey, state.t);
}

// 0x004682c0 (PDB: 0x00469c80 / ?GetNumFrames@MultiSpline@@QBEMXZ)
float MultiSpline::GetNumFrames() const
{
    if (positional != nullptr) {
        return positional->count;
    }
    if (rotational != nullptr) {
        return rotational->count;
    }
    if (scaling != nullptr) {
        return scaling->count;
    }
    return 0.0f;
}

// 0x004682f0 (PDB: 0x00469cb0 / ?GetFrameNumber@MultiSpline@@QBEMXZ)
float MultiSpline::GetFrameNumber() const
{
    if (positional != nullptr) {
        return curPositional.t;
    }
    if (rotational != nullptr) {
        return curRotational.t;
    }
    if (scaling != nullptr) {
        return curScaling.t;
    }
    return 0.0f;
}

// 0x00468320 (PDB: 0x00469ce0 / ?AtBegin@MultiSpline@@QBE_NXZ)
bool MultiSpline::AtBegin() const
{
    bool result = false;
    if (scaling != nullptr) {
        result = (curScaling.t <= 0.0f);
    }
    if (rotational != nullptr) {
        result = (curRotational.t <= 0.0f);
    }
    if (positional != nullptr) {
        result = (curPositional.t <= 0.0f);
    }
    return result;
}

// 0x00468380 (PDB: 0x00469d40 / ?AtEnd@MultiSpline@@QBE_NXZ)
bool MultiSpline::AtEnd() const
{
    bool result = false;
    if (scaling != nullptr) {
        result = (curScaling.t >= scaling->count);
    }
    if (rotational != nullptr) {
        result = (curRotational.t >= rotational->count);
    }
    if (positional != nullptr) {
        result = (curPositional.t >= positional->count);
    }
    return result;
}

// 0x004683e0 (PDB: 0x00469da0 / ?GetVelocity@Spline@@QBE?AVVector3@cdc@@GM@Z)
cdc::Vector3 Spline::GetVelocity(uint16_t key, float t) const
{
    const SplineKey& k0 = keys[key];
    const SplineKey& k1 = keys[key + 1];
    const float u = (t - k0.t0) * k0.invCount;

    if (k0.count <= 0.0f || static_cast<int>(key) == static_cast<int>(numKeys) - 1) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const float u2 = u * u;
    cdc::Vector3 v;
    if ((flags & 0x08) != 0) {
        const float threeU2 = 3.0f * u2;
        const float sixU = 6.0f * u;
        const float nineU2 = 9.0f * u2;
        v = k0.point * (sixU - threeU2 - 3.0f)
          + k0.d2 * (3.0f - 12.0f * u + nineU2)
          + k1.d1 * (sixU - nineU2)
          + k1.point * threeU2;
    } else {
        const float threeU2 = 3.0f * u2;
        const float sixU = 6.0f * u;
        const float sixU2 = 6.0f * u2;
        v = k0.point * (sixU2 - sixU)
          + k0.d1 * (threeU2 - 4.0f * u + 1.0f)
          + k1.d2 * (threeU2 - 2.0f * u)
          + k1.point * (sixU - sixU2);
    }
    return v * k0.invCount;
}

// 0x004685f0 (PDB: 0x00469fb0 / ?GetAcceleration@Spline@@QBE?AVVector3@cdc@@GM@Z)
cdc::Vector3 Spline::GetAcceleration(uint16_t key, float t) const
{
    const SplineKey& k0 = keys[key];
    const SplineKey& k1 = keys[key + 1];
    const float u = (t - k0.t0) * k0.invCount;

    if (k0.count <= 0.0f || static_cast<int>(key) == static_cast<int>(numKeys) - 1) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const float invCountSq = k0.invCount * k0.invCount;
    cdc::Vector3 a;
    if ((flags & 0x08) != 0) {
        const float sixU = 6.0f * u;
        const float eighteenU = 18.0f * u;
        a = k0.point * (6.0f - sixU)
          + k0.d2 * (eighteenU - 12.0f)
          + k1.d1 * (6.0f - eighteenU)
          + k1.point * sixU;
    } else {
        const float twelveU = 12.0f * u;
        const float sixU = 6.0f * u;
        a = k0.point * (twelveU - 6.0f)
          + k0.d1 * (sixU - 4.0f)
          + k1.d2 * (sixU - 2.0f)
          + k1.point * (6.0f - twelveU);
    }
    return a * invCountSq;
}

// 0x004687e0 (PDB: 0x0046a1a0 / ?GetVelocity@Spline@@QBE?AVVector3@cdc@@PBUSplineState@@@Z)
cdc::Vector3 Spline::GetVelocity(const SplineState& state) const
{
    return GetVelocity(state.currKey, state.t);
}

// 0x00468c00 (PDB: 0x0046a5c0 / ?SetFrameNumber@Spline@@QBEXPAUSplineState@@M@Z)
void Spline::SetFrameNumber(SplineState* state, float frame) const
{
    SplineSetFrameNumber(state, const_cast<Spline*>(this), frame);
}

// 0x00468c20 (PDB: 0x0046a5e0 / ?Step@Spline@@QBEXPAUSplineState@@M@Z)
void Spline::Step(SplineState* state, float delta) const
{
    SplineStep(state, const_cast<Spline*>(this), delta);
}

// 0x00468c40 (PDB: 0x0046a600 / ?FindKey@Spline@@QBEHM@Z)
int Spline::FindKey(float t) const
{
    if (t > count) {
        t = count;
    }
    if (t < 0.0f) {
        t = 0.0f;
    }

    int lo = 0;
    int hi = static_cast<int>(numKeys) - 1;
    while (lo < hi) {
        const int mid = (lo + hi) >> 1;
        if (keys[mid].tf < t) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    return lo;
}

// 0x00468cd0 (PDB: 0x0046a690 / ?FindTargetLocal@Spline@@QBE?AVVector3@cdc@@PAUSplineState@@ABV23@@Z)
cdc::Vector3 Spline::FindTargetLocal(SplineState* state, const cdc::Vector3& target) const
{
    if (numKeys == 1) {
        state->t = 0.0f;
        state->currKey = 0;
        return keys[0].point;
    }

    uint16_t key = state->currKey;
    float t = state->t;

    cdc::Vector3 p = GetPoint(key, t);
    cdc::Vector3 v = GetVelocity(key, t);
    cdc::Vector3 a = GetAcceleration(key, t);

    int iter = 0;
    float dist = 0.0f;
    cdc::Vector3 diff;
    float dotVD = 0.0f;
    float vLen = 0.0f;

    while (true) {
        diff = p - target;
        dotVD = cdc::Dot3(v, diff);
        const float denom = cdc::Dot3(v, v) + cdc::Dot3(diff, a);

        float step = (denom > 0.0f) ? (-dotVD / denom) : (-dotVD);
        if (step > 10.0f) {
            step = 10.0f;
        } else if (step < -10.0f) {
            step = -10.0f;
        }

        t += step;
        bool clamped = false;
        if (t <= 0.0f || t >= count) {
            clamped = true;
            if (t > count) {
                t = count;
            }
            if (t < 0.0f) {
                t = 0.0f;
            }
        }

        key = static_cast<uint16_t>(FindKey(t));
        p = GetPoint(key, t);
        v = GetVelocity(key, t);
        a = GetAcceleration(key, t);

        const cdc::Vector3 newDiff = p - target;
        dist = std::sqrt(cdc::Dot3(newDiff, newDiff));
        vLen = std::sqrt(cdc::Dot3(v, v));
        dotVD = cdc::Dot3(v, newDiff);

        ++iter;
        if (clamped) {
            break;
        }
        if (dist <= 1.0f) {
            break;
        }
        if (std::fabs(dotVD) <= vLen * dist * 0.001f) {
            break;
        }
        if (iter > 15) {
            return FindTargetGlobal(state, target);
        }
    }

    if (iter > 15 || dist > 1000.0f) {
        return FindTargetGlobal(state, target);
    }

    state->currKey = key;
    state->t = t;
    return p;
}

// 0x00469110 (PDB: 0x0046aad0 / ?Step@MultiSpline@@QAEXM@Z)
void MultiSpline::Step(float delta)
{
    if (positional != nullptr) {
        SplineStep(&curPositional, positional, delta);
    }
    if (rotational != nullptr) {
        SplineStep(&curRotational, rotational, delta);
    }
    if (scaling != nullptr) {
        SplineStep(&curScaling, scaling, delta);
    }
}

// 0x00469160 (PDB: 0x0046ab20 / ?SetFrameNumber@MultiSpline@@QAEXM@Z)
void MultiSpline::SetFrameNumber(float frame)
{
    if (positional != nullptr) {
        SplineSetFrameNumber(&curPositional, positional, frame);
    }
    if (rotational != nullptr) {
        SplineSetFrameNumber(&curRotational, rotational, frame);
    }
    if (scaling != nullptr) {
        SplineSetFrameNumber(&curScaling, scaling, frame);
    }
}

// 0x004691b0 (PDB: 0x0046ab70 / ?FindTargetGlobal@MultiSpline@@QAE?AVVector3@cdc@@ABV23@@Z)
cdc::Vector3 MultiSpline::FindTargetGlobal(const cdc::Vector3& target)
{
    if (positional == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const cdc::Vector3 pt = positional->FindTargetGlobal(&curPositional, target);
    if (rotational != nullptr) {
        SplineSetFrameNumber(&curRotational, rotational, curPositional.t);
    }
    if (scaling != nullptr) {
        SplineSetFrameNumber(&curScaling, scaling, curPositional.t);
    }
    return pt;
}

// 0x00469280 (PDB: 0x0046ac40 / ?FindTargetLocal@MultiSpline@@QAE?AVVector3@cdc@@ABV23@@Z)
cdc::Vector3 MultiSpline::FindTargetLocal(const cdc::Vector3& target)
{
    if (positional == nullptr) {
        return cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    const cdc::Vector3 pt = positional->FindTargetLocal(&curPositional, target);
    if (rotational != nullptr) {
        SplineSetFrameNumber(&curRotational, rotational, curPositional.t);
    }
    if (scaling != nullptr) {
        SplineSetFrameNumber(&curScaling, scaling, curPositional.t);
    }
    return pt;
}
