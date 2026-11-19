#include "game/state.h"
#include "game/g2/emulateg2.h"
#include "game/instance.h"
#include "game/obtable.h"
#include "game/player/player.h"

extern bool STREAM_GetPMarkerPos(cdc::Vector3* outPos, int markerid, int unitid); // 0x005cf6a0 (PDB: 0x005d2160)

// Circular scratch buffer globals (state.obj)
alignas(16) signed char circBuf[32768] = {}; // 0x010f0f30 (PDB: 0x010f3d30)
signed char* circWhere = circBuf;            // 0x00f15a6c (PDB: 0x00f17da4)

// =========================================================================
// StateObj (0x00469350..0x004693a2)
// =========================================================================

// 0x00469350 (PDB: 0x0046ad10 / ??1StateObj@@UAE@XZ)
StateObj::~StateObj()
{
}

// 0x00469360 (PDB: 0x0046ad20 / ?MessageHandler@StateObj@@UAEPAUMessage@@PAUPlayerData@@PAU2@@Z)
Message* StateObj::MessageHandler(PlayerData* player, Message* message)
{
    if (m_superState != nullptr) {
        return m_superState->MessageHandler(player, message);
    }
    return message;
}

// 0x00469380 (PDB: 0x0046ad40 / ?Process@StateObj@@UAEXPAUPlayerData@@H@Z)
void StateObj::Process(PlayerData* player, int Data)
{
    if (m_superState != nullptr) {
        m_superState->Process(player, Data);
    }
}

// 0x004693a0 (PDB: 0x0055d060 / ?Entry@StateObj@@UAEXPAUPlayerData@@H@Z)
void StateObj::Entry(PlayerData* player, int Data)
{
    (void)player;
    (void)Data;
}

// 0x004693a0 (PDB: 0x0055d060 / ?Exit@StateObj@@UAEXPAUPlayerData@@H@Z)
void StateObj::Exit(PlayerData* player, int Data)
{
    (void)player;
    (void)Data;
}

// =========================================================================
// CIRC_Alloc & Event Payload Builders (0x00469420..0x0046a18c, 0x0046a420)
// =========================================================================

// 0x00469420 (PDB: 0x0046add0 / ?CIRC_Alloc@@YAPAXH@Z)
void* CIRC_Alloc(int size)
{
    size = (size + 15) & ~15;
    signed char* ret = circWhere;
    if (ret + size > circBuf + sizeof(circBuf)) {
        ret = circBuf;
    }
    circWhere = ret + size;
    return ret;
}

// 0x00469460 (PDB: 0x0046b5c0 / ?SetContactNotifyData@@YAHPAUContact@@H@Z)
int SetContactNotifyData(Contact* contact, int numContacts)
{
    evContactNotifyData* ptr = static_cast<evContactNotifyData*>(CIRC_Alloc(sizeof(evContactNotifyData)));
    ptr->contact = contact;
    ptr->numContacts = numContacts;
    return reinterpret_cast<int>(ptr);
}

// 0x004694b0 (PDB: 0x0046ae10 / ?SetMonsterHitData@@YAHPAUInstance@@00MHH0HHHHCPAVVector3@cdc@@PAUBaseInstance@@CHW4DamageCategory@@1_N@Z)
int SetMonsterHitData(Instance* Sender, Instance* weapon, Instance* lastHit, float Power,
                      int knockBackDistance, int knockBackFrames, Instance* hitAnimHost,
                      int hitAnim, int attackType, int elementType, int attackID,
                      signed char priority, cdc::Vector3* hitloc, BaseInstance* atom,
                      signed char iHPrimID, int uniqueAnimIndex, DamageCategory damageCategory,
                      cdc::Vector3* attackPos, bool bHeadshot)
{
    evMonsterHitData* ptr = static_cast<evMonsterHitData*>(CIRC_Alloc(sizeof(evMonsterHitData)));
    ptr->sender = Sender;
    ptr->weapon = weapon;
    ptr->lastHit = lastHit;
    ptr->knockBackDistance = knockBackDistance;
    ptr->power = Power;
    ptr->hitAnimHost = hitAnimHost;
    ptr->knockBackDuration = knockBackFrames;
    ptr->attackType = attackType;
    ptr->hitAnim = hitAnim;
    ptr->elementType = elementType;
    ptr->uniqueAnimIndex = uniqueAnimIndex;
    ptr->atom = atom;
    ptr->attackID = attackID;
    ptr->priority = priority;
    ptr->iHPrimID = iHPrimID;
    ptr->bHeadshot = bHeadshot ? 1 : 0;
    ptr->damageCategory = damageCategory;

    if (hitloc != nullptr) {
        ptr->bHasHitLoc = 1;
        ptr->hitloc = *hitloc;
    } else {
        ptr->bHasHitLoc = 0;
    }

    if (attackPos != nullptr) {
        ptr->bHasAttackPos = true;
        ptr->attackPos = *attackPos;
    } else {
        ptr->bHasAttackPos = false;
    }

    return reinterpret_cast<int>(ptr);
}

// 0x00469ad0 (PDB: 0x0046b770 / ?SetMarkerData@@YAHHHHH@Z)
int SetMarkerData(int markerid, int unitid, int radius, int pursueRadius)
{
    evMarkerData* ptr = static_cast<evMarkerData*>(CIRC_Alloc(sizeof(evMarkerData)));
    ptr->markerid = markerid;
    ptr->unitid = unitid;
    ptr->radius = radius;
    ptr->pursueRadius = pursueRadius;
    return reinterpret_cast<int>(ptr);
}

// 0x004695b0 (PDB: 0x0046af10 / ?SetMonsterGrabbedData@@YAHPAUInstance@@MHHHFCE@Z)
int SetMonsterGrabbedData(Instance* Sender, float damage, int anim, int grabType, int attackID,
                          short grabTime, signed char priority, unsigned char grabExitButtonPresses)
{
    evMonsterGrabbedData* ptr = static_cast<evMonsterGrabbedData*>(CIRC_Alloc(sizeof(evMonsterGrabbedData)));
    ptr->sender = Sender;
    ptr->damage = damage;
    ptr->anim = anim;
    ptr->grabType = grabType;
    ptr->attackID = attackID;
    ptr->grabTime = grabTime;
    ptr->priority = priority;
    ptr->grabExitButtonPresses = grabExitButtonPresses;
    return reinterpret_cast<int>(ptr);
}

// 0x00469620 (PDB: 0x0046af80 / ?SetMonsterAlarmData@@YAHPAUevMonsterAlarmData@@PAUInstance@@1PAVVector3@cdc@@2HPAUBaseInstance@@@Z)
int SetMonsterAlarmData(evMonsterAlarmData* Ptr, Instance* sender, Instance* about,
                        cdc::Vector3* position, cdc::Vector3* sensePos, int type, BaseInstance* victim)
{
    Ptr->about = about;
    Ptr->sender = sender;
    Ptr->position = *position;
    Ptr->sensePos = *sensePos;
    Ptr->type = type;
    Ptr->victim = victim;
    return reinterpret_cast<int>(Ptr);
}

// 0x00469460 (PDB: 0x0046b5c0 / ?SetMonsterNoticeData@@YAHPAUInstance@@H@Z)
int SetMonsterNoticeData(Instance* notice, int type)
{
    evMonsterNoticeData* ptr = static_cast<evMonsterNoticeData*>(CIRC_Alloc(sizeof(evMonsterNoticeData)));
    ptr->notice = notice;
    ptr->type = type;
    return reinterpret_cast<int>(ptr);
}

// 0x00469680 (PDB: 0x0046afe0 / ?SetObjectData@@YAHMMHPAUInstance@@H@Z)
int SetObjectData(float x, float y, int PathNumber, Instance* Force, int node)
{
    evObjectData* ptr = static_cast<evObjectData*>(CIRC_Alloc(sizeof(evObjectData)));
    ptr->x = x;
    ptr->y = y;
    ptr->PathNumber = PathNumber;
    ptr->Force = Force;
    ptr->LinkNode = node;
    return reinterpret_cast<int>(ptr);
}

// 0x004696d0 (PDB: 0x0046b030 / ?SetObjectDataI@@YAHHHH@Z)
int SetObjectDataI(int x, int y, int PathNumber)
{
    evObjectData* ptr = static_cast<evObjectData*>(CIRC_Alloc(sizeof(evObjectData)));
    ptr->x = static_cast<float>(x);
    ptr->y = static_cast<float>(y);
    ptr->PathNumber = PathNumber;
    ptr->Force = nullptr;
    ptr->LinkNode = 0;
    return reinterpret_cast<int>(ptr);
}

// 0x00469bd0 (PDB: 0x0046b570 / ?SetPositionData@@YAHMMM@Z)
int SetPositionData(float x, float y, float z)
{
    evPositionData* ptr = static_cast<evPositionData*>(CIRC_Alloc(sizeof(evPositionData)));
    ptr->x = x;
    ptr->y = y;
    ptr->z = z;
    return reinterpret_cast<int>(ptr);
}

// 0x00469720 (PDB: 0x0046b080 / ?SetPositionDataV4f@@YAHPAVVector3@cdc@@@Z)
int SetPositionDataV4f(cdc::Vector3* pos)
{
    evPositionData* ptr = static_cast<evPositionData*>(CIRC_Alloc(sizeof(evPositionData)));
    ptr->x = pos->x;
    ptr->y = pos->y;
    ptr->z = pos->z;
    return reinterpret_cast<int>(ptr);
}

// 0x00469770 (PDB: 0x0046b0d0 / ?SetPositionAtData@@YAHPAUInstance@@HHHHM@Z)
int SetPositionAtData(Instance* instance, int index, int xoffset, int zoffset, int zdepth, float weight)
{
    evPositionAtData* ptr = static_cast<evPositionAtData*>(CIRC_Alloc(sizeof(evPositionAtData)));
    ptr->instance = instance;
    ptr->segment = static_cast<short>(index);
    ptr->xoffset = static_cast<short>(xoffset);
    ptr->zoffset = static_cast<short>(zoffset);
    ptr->zdepth = static_cast<short>(zdepth);
    ptr->weight = weight;
    return reinterpret_cast<int>(ptr);
}

// 0x004697d0 (PDB: 0x0046b130 / ?SetLookAtData@@YAHHHHH@Z)
int SetLookAtData(int markerid, int unitid, int radius, int timeouttime)
{
    cdc::Vector3 pos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    if (!STREAM_GetPMarkerPos(&pos, markerid, unitid)) {
        return 0;
    }

    evPositionData* ptr = static_cast<evPositionData*>(CIRC_Alloc(sizeof(evPositionData)));
    ptr->x = pos.x;
    ptr->y = pos.y;
    ptr->z = pos.z;
    ptr->w = static_cast<float>((timeouttime << 16) | radius);
    return reinterpret_cast<int>(ptr);
}

// 0x00469890 (PDB: 0x0046b1f0 / ?SetPhysicsGravityData@@YAHMMMMMMM@Z)
int SetPhysicsGravityData(float UpperOffset, float LowerOffset, float FarLowerOffset,
                          float x, float y, float z, float slope)
{
    evPhysicsGravityData* ptr = static_cast<evPhysicsGravityData*>(CIRC_Alloc(sizeof(evPhysicsGravityData)));
    ptr->UpperOffset = UpperOffset;
    ptr->LowerOffset = LowerOffset;
    ptr->FarLowerOffset = FarLowerOffset;
    ptr->x = x;
    ptr->y = y;
    ptr->z = z;
    ptr->slipSlope = slope;
    ptr->inst = nullptr;
    ptr->worldNormal = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    return reinterpret_cast<int>(ptr);
}

// 0x00469900 (PDB: 0x0046b260 / ?SetPhysicsEdgeData@@YAHPAUevPhysicsEdgeData@@HHHHHHHPAVVector3@cdc@@11@Z)
int SetPhysicsEdgeData(evPhysicsEdgeData* in, int UpperOffset, int ForwardOffset, int AboveOffset,
                       int SideOffset, int x, int y, int z, cdc::Vector3* Normal1,
                       cdc::Vector3* Normal2, cdc::Vector3* Delta)
{
    evPhysicsEdgeData* ptr = in;
    if (ptr == nullptr) {
        ptr = static_cast<evPhysicsEdgeData*>(CIRC_Alloc(sizeof(evPhysicsEdgeData)));
    }
    ptr->UpperOffset = static_cast<float>(UpperOffset);
    ptr->ForwardOffset = static_cast<float>(ForwardOffset);
    ptr->AboveOffset = static_cast<float>(AboveOffset);
    ptr->SideOffset = static_cast<float>(SideOffset);
    ptr->XDistance = static_cast<float>(x);
    ptr->YDistance = static_cast<float>(y);
    ptr->ZDistance = static_cast<float>(z);
    ptr->Normal1 = *Normal1;
    ptr->Normal2 = *Normal2;
    ptr->Delta = *Delta;
    return reinterpret_cast<int>(ptr);
}

// 0x004699c0 (PDB: 0x0046b320 / ?SetPhysicsSwimData@@YAHHPAVVector3@cdc@@HHHH@Z)
int SetPhysicsSwimData(int CheckDepth, cdc::Vector3* iVelocity, int SwimDepth, int WadeDepth,
                       int TreadDepth, int DiveDepth)
{
    evPhysicsSwimData* ptr = static_cast<evPhysicsSwimData*>(CIRC_Alloc(sizeof(evPhysicsSwimData)));
    ptr->CheckDepth = static_cast<short>(CheckDepth);
    ptr->iVelocity = *iVelocity;
    ptr->SwimDepth = static_cast<short>(SwimDepth);
    ptr->WadeDepth = static_cast<short>(WadeDepth);
    ptr->TreadDepth = static_cast<short>(TreadDepth);
    ptr->DiveDepth = static_cast<short>(DiveDepth);
    return reinterpret_cast<int>(ptr);
}

// 0x00469a40 (PDB: 0x0046b3a0 / ?SetPhysicsDropOffData@@YAHPAUevPhysicsDropOffData@@ABVVector3@cdc@@MMMMM@Z)
int SetPhysicsDropOffData(evPhysicsDropOffData* in, const cdc::Vector3& dir, float xOffset,
                          float yOffset, float DropOffset, float slipSlope, float UpperOffset)
{
    evPhysicsDropOffData* ptr = in;
    if (ptr == nullptr) {
        ptr = static_cast<evPhysicsDropOffData*>(CIRC_Alloc(sizeof(evPhysicsDropOffData)));
    }
    ptr->probeDir = dir;
    ptr->xOffset = xOffset;
    ptr->yOffset = yOffset;
    ptr->DropOffset = DropOffset;
    ptr->slipSlope = slipSlope;
    ptr->UpperOffset = UpperOffset;
    ptr->flags = 0;
    ptr->data_set = 0;
    ptr->forward = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    ptr->left = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    return reinterpret_cast<int>(ptr);
}

// 0x00469ad0 (PDB: 0x0046b770 / ?SetAnimationControllerDoneData@@YAHPAUInstance@@HHH@Z)
int SetAnimationControllerDoneData(Instance* instance, int segment, int type, int data)
{
    evAnimationControllerDoneData* ptr =
        static_cast<evAnimationControllerDoneData*>(CIRC_Alloc(sizeof(evAnimationControllerDoneData)));
    ptr->instance = instance;
    ptr->segment = segment;
    ptr->type = type;
    ptr->data = data;
    return reinterpret_cast<int>(ptr);
}

// 0x00469b20 (PDB: 0x0046b430 / ?EvtSetAnimationInstanceSwitchData@@YAHPAUInstance@@PAUEventAnimInfo@@@Z)
int EvtSetAnimationInstanceSwitchData(Instance* instance, EventAnimInfo* info)
{
    evAnimationInstanceSwitchData* ptr =
        static_cast<evAnimationInstanceSwitchData*>(CIRC_Alloc(sizeof(evAnimationInstanceSwitchData)));
    ptr->instance = instance;
    ptr->anim = info->newAnim;
    ptr->frame = info->newFrame;
    ptr->frames = info->frames;
    ptr->mode = info->mode;
    return reinterpret_cast<int>(ptr);
}

// 0x00469b70 (PDB: 0x0046b480 / ?SetModifiableStimulusData@@YAHGIH@Z)
int SetModifiableStimulusData(unsigned short stimulus, unsigned int flags, int magnitude)
{
    evModifiableStimulusData* ptr =
        static_cast<evModifiableStimulusData*>(CIRC_Alloc(sizeof(evModifiableStimulusData)));
    ptr->stimulusEvent = stimulus;
    ptr->stimulusFlags = flags;
    ptr->magnitude = magnitude;
    return reinterpret_cast<int>(ptr);
}

// 0x00469bd0 (PDB: 0x0046b570 / ?SetWaterLevelData@@YAHHHH@Z)
int SetWaterLevelData(int method, int value, int rate)
{
    evWaterLevelData* ptr = static_cast<evWaterLevelData*>(CIRC_Alloc(sizeof(evWaterLevelData)));
    ptr->levelChangeType = method;
    ptr->levelChangeValue = value;
    ptr->levelDeltaPerSecond = rate;
    return reinterpret_cast<int>(ptr);
}

// 0x00469c20 (PDB: 0x0046b4e0 / ?SetWaterCurrentData@@YAHHHH@Z)
int SetWaterCurrentData(int inflowMarker, int outflowMarker, int speed)
{
    evWaterCurrentData* ptr = static_cast<evWaterCurrentData*>(CIRC_Alloc(sizeof(evWaterCurrentData)));
    ptr->inflowMarker = static_cast<short>(inflowMarker);
    ptr->outflowMarker = static_cast<short>(outflowMarker);
    ptr->speed = speed;
    return reinterpret_cast<int>(ptr);
}

// 0x00469c60 (PDB: 0x0046b520 / ?SetElectrificationData@@YAHFF@Z)
int SetElectrificationData(short electrification, short duration)
{
    evElectrificationData* ptr = static_cast<evElectrificationData*>(CIRC_Alloc(sizeof(evElectrificationData)));
    ptr->electrification = electrification;
    ptr->duration = duration;
    return reinterpret_cast<int>(ptr);
}

// 0x00469bd0 (PDB: 0x0046b570 / ?SetObjectSoundData@@YAHPAUSoundInstanceData@@IH@Z)
int SetObjectSoundData(SoundInstanceData* soundInstance, unsigned int sndNum, int uniqueID)
{
    evObjectSoundData* ptr = static_cast<evObjectSoundData*>(CIRC_Alloc(sizeof(evObjectSoundData)));
    ptr->soundInstance = soundInstance;
    ptr->sndNum = sndNum;
    ptr->uniqueID = uniqueID;
    return reinterpret_cast<int>(ptr);
}

// 0x00469bd0 (PDB: 0x0046b570 / ?SetControlInitIdleData@@YAHHHH@Z)
int SetControlInitIdleData(int mode, int frame, int frames)
{
    evControlInitIdleData* ptr = static_cast<evControlInitIdleData*>(CIRC_Alloc(sizeof(evControlInitIdleData)));
    ptr->mode = mode;
    ptr->frame = frame;
    ptr->frames = frames;
    return reinterpret_cast<int>(ptr);
}

// 0x00469460 (PDB: 0x0046b5c0 / ?SetControlSaveDataData@@YAHHPAX@Z)
int SetControlSaveDataData(int length, void* data)
{
    evControlSaveDataData* ptr = static_cast<evControlSaveDataData*>(CIRC_Alloc(sizeof(evControlSaveDataData)));
    ptr->length = length;
    ptr->data = data;
    return reinterpret_cast<int>(ptr);
}

// 0x00469cb0 (PDB: 0x0046b610 / ?EvtSetActionPlayHostAnimationData@@YAHPAUInstance@@0PAUEventAnimInfo@@@Z)
int EvtSetActionPlayHostAnimationData(Instance* instance, Instance* host, EventAnimInfo* info)
{
    evActionPlayHostAnimationData* ptr =
        static_cast<evActionPlayHostAnimationData*>(CIRC_Alloc(sizeof(evActionPlayHostAnimationData)));
    ptr->instance = instance;
    ptr->host = host;
    ptr->newAnim = info->newAnim;
    ptr->newFrame = info->newFrame;
    ptr->frames = info->frames;
    ptr->speed = info->speed;
    ptr->mode = info->mode;
    ptr->mirror = info->mirror;
    return reinterpret_cast<int>(ptr);
}

// 0x00469d10 (PDB: 0x0046b670 / ?GenericPlayHostAnimationData@@YAXPAUevActionPlayHostAnimationData@@@Z)
void GenericPlayHostAnimationData(evActionPlayHostAnimationData* data)
{
    if ((data->instance->object->oflags2 & 0x80) == 0) {
        G2EmulationInstanceToInstanceSwitchAnimationCharacter(
            data->instance,
            data->host,
            data->newAnim,
            data->newFrame,
            data->frames,
            data->mode
        );
        G2EmulationInstanceSetAnimSpeed(data->instance, 0, data->speed);
    }
}

// 0x00469d60 (PDB: 0x0046b6c0 / ?SetCollideForceData@@YAHPAUInstance@@MMMHIFFHMMMMMMMHH@Z)
int SetCollideForceData(Instance* sender, float throwEnergy, float throwDir, float throwAngle,
                        int attackID, unsigned int throwType, short bounceThrowEnergy,
                        short bounceThrowAngle, int bSearch, float searchAngleDelta,
                        float searchEnergy, float searchThrowEnergy, float searchElevationDelta,
                        float searchTop, float searchBottom, float searchWidth,
                        int IsChargeMove, int damageType)
{
    evCollideForceData* ptr = static_cast<evCollideForceData*>(CIRC_Alloc(sizeof(evCollideForceData)));
    ptr->sender = sender;
    ptr->bSearch = bSearch;
    ptr->searchAngleDelta = searchAngleDelta;
    ptr->searchEnergy = searchEnergy;
    ptr->searchThrowEnergy = searchThrowEnergy;
    ptr->searchElevationDelta = searchElevationDelta;
    ptr->searchTop = searchTop;
    ptr->searchBottom = searchBottom;
    ptr->searchWidth = searchWidth;
    ptr->throwEnergy = throwEnergy;
    ptr->throwDir = throwDir;
    ptr->throwAngle = throwAngle;
    ptr->attackID = attackID;
    ptr->throwType = throwType;
    ptr->bounceThrowEnergy = bounceThrowEnergy;
    ptr->bounceThrowAngle = bounceThrowAngle;
    ptr->IsChargeMove = IsChargeMove;
    ptr->damageType = damageType;
    return reinterpret_cast<int>(ptr);
}

// 0x00469460 (PDB: 0x0046b5c0 / ?SetObjectEngagementData@@YAHPAUInstance@@I@Z)
int SetObjectEngagementData(Instance* instance, unsigned int mask)
{
    evObjectEngagementData* ptr = static_cast<evObjectEngagementData*>(CIRC_Alloc(sizeof(evObjectEngagementData)));
    ptr->instance = instance;
    ptr->mask = mask;
    return reinterpret_cast<int>(ptr);
}

// 0x00469ad0 (PDB: 0x0046b770 / ?SetMonsterAttackWaveData@@YAHIHHH@Z)
int SetMonsterAttackWaveData(unsigned int attackWave, int breakableID, int spawnType, int pmid)
{
    evMonsterAttackWaveData* ptr = static_cast<evMonsterAttackWaveData*>(CIRC_Alloc(sizeof(evMonsterAttackWaveData)));
    ptr->id = attackWave;
    ptr->breakableID = breakableID;
    ptr->spawnType = spawnType;
    ptr->pmid = pmid;
    return reinterpret_cast<int>(ptr);
}

// 0x00469e10 (PDB: 0x0046b7c0 / ?SetObjectChuckableCollideData@@YAHPAUInstance@@PAUBaseInstance@@PAVVector3@cdc@@HPAUHSphere@@2@Z)
int SetObjectChuckableCollideData(Instance* chuckable, BaseInstance* hit, cdc::Vector3* normal,
                                  int segment, HSphere* sphere, cdc::Vector3* offset)
{
    evObjectChuckableCollideData* ptr =
        static_cast<evObjectChuckableCollideData*>(CIRC_Alloc(sizeof(evObjectChuckableCollideData)));
    ptr->hit = hit;
    ptr->chuckable = chuckable;
    ptr->sphere = sphere;
    ptr->segment = segment;
    ptr->normal = *normal;
    ptr->offset = *offset;
    return reinterpret_cast<int>(ptr);
}

// 0x00469e90 (PDB: 0x0046b840 / ?SetObjectChuckableThrowData@@YAHPAUInstance@@0HPAVVector3@cdc@@MMHHHHHMFFFF0H_NMH@Z)
int SetObjectChuckableThrowData(Instance* thrower, Instance* target, int targetSegment,
                                cdc::Vector3* velocity, float gravity, float damage, int range,
                                int zDelta, int knockBackDist, int knockBackFrames, int trackTime,
                                float trackAccl, short noTrackTime, short throwType,
                                short throwEnergy, short throwAngle, Instance* hitAnimHost,
                                int hitAnim, bool blVelFromOrientation,
                                float enemyToEnemyDamageMult, int iweapon)
{
    evObjectChuckableThrowData* ptr =
        static_cast<evObjectChuckableThrowData*>(CIRC_Alloc(sizeof(evObjectChuckableThrowData)));
    ptr->thrower = thrower;
    ptr->target = target;
    ptr->targetSegment = targetSegment;
    ptr->vel = *velocity;
    ptr->gravity = gravity;
    ptr->damage = damage;
    ptr->range = range;
    ptr->knockBackDist = knockBackDist;
    ptr->knockBackFrames = knockBackFrames;
    ptr->trackTime = trackTime;
    ptr->trackAccl = trackAccl;
    ptr->noTrackTime = noTrackTime;
    ptr->zDelta = zDelta;
    ptr->throwType = throwType;
    ptr->throwEnergy = throwEnergy;
    ptr->throwAngle = throwAngle;
    ptr->hitAnim = hitAnim;
    ptr->hitAnimHost = hitAnimHost;
    ptr->blVelFromOrientation = blVelFromOrientation;
    ptr->enemyToEnemyDamageMult = enemyToEnemyDamageMult;
    ptr->iweapon = iweapon;
    return reinterpret_cast<int>(ptr);
}

// 0x00469f70 (PDB: 0x0046b920 / ?SetFlammableSpreadData@@YAHPAUInstance@@PAVVector3@cdc@@M@Z)
int SetFlammableSpreadData(Instance* sender, cdc::Vector3* position, float radius)
{
    evFlammableSpreadData* ptr = static_cast<evFlammableSpreadData*>(CIRC_Alloc(sizeof(evFlammableSpreadData)));
    ptr->sender = sender;
    if (position != nullptr) {
        ptr->position = cdc::Vector3::Make(position->x, position->y, position->z, 0.0f);
    } else {
        ptr->position = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }
    ptr->radius = radius;
    return reinterpret_cast<int>(ptr);
}

// 0x00469ad0 (PDB: 0x0046b770 / ?SetMonsterSetPieceData@@YAHHHHH@Z)
int SetMonsterSetPieceData(int command, int param1, int param2, int param3)
{
    evMonsterSetPieceData* ptr = static_cast<evMonsterSetPieceData*>(CIRC_Alloc(sizeof(evMonsterSetPieceData)));
    ptr->command = command;
    ptr->param1 = param1;
    ptr->param2 = param2;
    ptr->param3 = param3;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a000 (PDB: 0x0046b9b0 / ?SetVectorData@@YAHABVVector@cdc@@@Z)
int SetVectorData(const cdc::Vector& vectorIn)
{
    cdc::Vector* ptr = static_cast<cdc::Vector*>(CIRC_Alloc(sizeof(cdc::Vector)));
    *ptr = vectorIn;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a050 (PDB: 0x0046ba00 / ?GetVectorData@@YAAAVVector@cdc@@I@Z)
cdc::Vector& GetVectorData(unsigned int dataIn)
{
    return *reinterpret_cast<cdc::Vector*>(static_cast<uintptr_t>(dataIn));
}

// 0x0046a060 (PDB: 0x0046ba10 / ?SetEnemyPanicData@@YAHPAUevEnemyPanicData@@PAUInstance@@1@Z)
int SetEnemyPanicData(evEnemyPanicData* Ptr, Instance* sender, Instance* hitter)
{
    Ptr->sender = sender;
    Ptr->hitter = hitter;
    return reinterpret_cast<int>(Ptr);
}

// 0x0046a080 (PDB: 0x0046ba30 / ?SetAnimationExData@@YAHPAUInstance@@HC@Z)
int SetAnimationExData(Instance* pInstance, int iVAnimIndex, signed char iAnimProcessor)
{
    evAnimationExData* ptr = static_cast<evAnimationExData*>(CIRC_Alloc(sizeof(evAnimationExData)));
    ptr->pInstance = pInstance;
    ptr->iVAnimIndex = iVAnimIndex;
    ptr->iAnimProcessor = iAnimProcessor;
    return reinterpret_cast<int>(ptr);
}

// 0x00469bd0 (PDB: 0x0046b570 / ?SetEnemyCollideWithPlayerData@@YAHPAUInstance@@PAUContact@@H@Z)
int SetEnemyCollideWithPlayerData(Instance* victim, Contact* contacts, int numContacts)
{
    evEnemyCollideWithPlayerData* ptr =
        static_cast<evEnemyCollideWithPlayerData*>(CIRC_Alloc(sizeof(evEnemyCollideWithPlayerData)));
    ptr->victim = victim;
    ptr->contacts = contacts;
    ptr->numContacts = numContacts;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a0d0 (PDB: 0x0046ba80 / ?SetMonsterHitObjectData@@YAHPAUInstance@@ABVVector3@cdc@@1@Z)
int SetMonsterHitObjectData(Instance* hit, const cdc::Vector3& pos, const cdc::Vector3& normal)
{
    evMonsterHitObjectData* ptr = static_cast<evMonsterHitObjectData*>(CIRC_Alloc(sizeof(evMonsterHitObjectData)));
    ptr->hit = hit;
    ptr->pos = pos;
    ptr->normal = normal;
    return reinterpret_cast<int>(ptr);
}

// 0x00469460 (PDB: 0x0046b5c0 / ?SetSenseTargetKilledData@@YAHIPAUSenseTarget@@@Z)
int SetSenseTargetKilledData(unsigned int uSenseType, SenseTarget* pTarget)
{
    evSenseTargetKilledData* ptr = static_cast<evSenseTargetKilledData*>(CIRC_Alloc(sizeof(evSenseTargetKilledData)));
    ptr->uSenseType = uSenseType;
    ptr->pTarget = pTarget;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a140 (PDB: 0x0046baf0 / ?SetObjectBulletStrikeData@@YAHPAUInstance@@ABVVector3@cdc@@@Z)
int SetObjectBulletStrikeData(Instance* pHitInst, const cdc::Vector3& vHitPos)
{
    evObjectBulletStrikeData* ptr =
        static_cast<evObjectBulletStrikeData*>(CIRC_Alloc(sizeof(evObjectBulletStrikeData)));
    ptr->pHitInst = pHitInst;
    ptr->vHitPos = vHitPos;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a140 (PDB: 0x0046baf0 / ?SetObjectTargetMissedData@@YAHPAUInstance@@ABVVector3@cdc@@@Z)
int SetObjectTargetMissedData(Instance* pWeaponInst, const cdc::Vector3& vMissPos)
{
    evObjectTargetMissedData* ptr =
        static_cast<evObjectTargetMissedData*>(CIRC_Alloc(sizeof(evObjectTargetMissedData)));
    ptr->pWeaponInst = pWeaponInst;
    ptr->vMissPos = vMissPos;
    return reinterpret_cast<int>(ptr);
}

// 0x0046a420 (PDB: 0x0046bdd0 / ?SetExternalForceData@@YAHIPAUInstance@@PBVVector3@cdc@@111PAUBaseInstance@@@Z)
int SetExternalForceData(unsigned int forceType, Instance* pInstSource,
                         const cdc::Vector3* pvImpactPos, const cdc::Vector3* pvImpulse,
                         const cdc::Vector3* pvForce, const cdc::Vector3* pvTorque,
                         BaseInstance* pAtom)
{
    static evExternalForceData storage; // 0x010f8f60 (PDB: 0x010fbd60)

    storage.pInstSource = pInstSource;
    if (pvImpactPos != nullptr) {
        storage.vImpactPos = *pvImpactPos;
    } else if (pInstSource != nullptr) {
        storage.vImpactPos = pInstSource->position;
    } else {
        storage.vImpactPos = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    if (pvImpulse != nullptr) {
        storage.vImpulse = *pvImpulse;
    } else {
        storage.vImpulse = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    if (pvForce != nullptr) {
        storage.vForce = *pvForce;
    } else {
        storage.vForce = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    if (pvTorque != nullptr) {
        storage.vTorque = *pvTorque;
    } else {
        storage.vTorque = cdc::Vector3::Make(0.0f, 0.0f, 0.0f, 0.0f);
    }

    storage.pAtom = pAtom;
    storage.forceType = forceType;
    return reinterpret_cast<int>(&storage);
}

// =========================================================================
// MessageQueue & C Wrappers (0x004693d0, 0x0046a190..0x0046a5b2)
// =========================================================================

// 0x004693d0 (PDB: 0x0046ad80 / ?Create@QueueEntry@MessageQueue@@SAPAU12@PBUMessage@@@Z)
MessageQueue::QueueEntry* MessageQueue::QueueEntry::Create(const Message* msg)
{
    QueueEntry* entry = static_cast<QueueEntry*>(
        s_MessageQueueAlloc.Alloc(sizeof(QueueEntry), cdc::kMemTagDefault));
    if (entry != nullptr) {
        entry->prev = nullptr;
        entry->next = nullptr;
        if (msg != nullptr) {
            entry->msg = *msg;
        }
    }
    return entry;
}

// 0x0046a190 (PDB: 0x0046bb40 / ?Push@MessageQueue@@QAEXPBUMessage@@@Z)
void MessageQueue::Push(const Message* msg)
{
    QueueEntry* entry = QueueEntry::Create(msg);
    LIST_InsertFunc(mTail->prev, entry);
}

// 0x0046a250 (PDB: 0x0046bc00 / ?DeMessageQueue@@YAPAUMessage@@PAVMessageQueue@@@Z)
Message* DeMessageQueue(MessageQueue* In)
{
    MessageQueue::QueueEntry* head = In->mHead;
    MessageQueue::QueueEntry* first = static_cast<MessageQueue::QueueEntry*>(head->next);
    if (first == In->mTail) {
        return nullptr;
    }

    head->msg = first->msg;
    LIST_DeleteFunc(first);
    MessageQueue::QueueEntry::s_MessageQueueAlloc.Free(first);
    return &In->mHead->msg;
}

// 0x0046a290 (PDB: 0x0046bc40 / ?Purge@MessageQueue@@QAEXIHH@Z)
void MessageQueue::Purge(unsigned int flags, int ID, int Data)
{
    QueueEntry* cur = static_cast<QueueEntry*>(mHead->next);
    while (cur != nullptr && cur != mTail) {
        QueueEntry* toDelete = cur;
        if (!(flags & PurgeAll) && (cur->msg.ID & 0xf0000000u) != 0) {
            toDelete = nullptr;
        } else if (flags & MatchByType) {
            if (cur->msg.ID != ID) {
                toDelete = nullptr;
            } else if ((flags & MatchByData) && cur->msg.Data != Data) {
                toDelete = nullptr;
            }
        }

        cur = static_cast<QueueEntry*>(cur->next);
        if (toDelete != nullptr) {
            LIST_DeleteFunc(toDelete);
            QueueEntry::s_MessageQueueAlloc.Free(toDelete);
        }
    }
}

// 0x0046a300 (PDB: 0x0046bcb0 / ?PushUnique@MessageQueue@@QAEXPBUMessage@@I@Z)
void MessageQueue::PushUnique(const Message* msg, unsigned int flags)
{
    const bool matchData = (flags & MatchByData) != 0;
    QueueEntry* cur = static_cast<QueueEntry*>(mHead->next);
    while (cur != nullptr && cur != mTail) {
        if (cur->msg.ID == msg->ID) {
            if (!matchData || cur->msg.Data == msg->Data) {
                return;
            }
        }
        cur = static_cast<QueueEntry*>(cur->next);
    }

    QueueEntry* entry = QueueEntry::Create(msg);
    LIST_InsertFunc(mTail->prev, entry);
}

// 0x0046a360 (PDB: 0x0046bd10 / ?EnMessageQueue@@YAXPAVMessageQueue@@PAUMessage@@I@Z)
void EnMessageQueue(MessageQueue* In, Message* msg, unsigned int flags)
{
    if (flags & MessageQueue::MatchByType) {
        In->PushUnique(msg, flags);
    } else {
        In->Push(msg);
    }
}

// 0x0046a390 (PDB: 0x0046bd40 / ?EnMessageQueueData@@YAXPAVMessageQueue@@HHI@Z)
void EnMessageQueueData(MessageQueue* In, int ID, int Data, unsigned int flags)
{
    Message msg;
    msg.ID = ID;
    msg.Data = Data;
    if (flags & MessageQueue::MatchByType) {
        In->PushUnique(&msg, flags);
    } else {
        In->Push(&msg);
    }
}

// 0x0046a3d0 (PDB: 0x0046bd80 / ?PurgeMessageQueueMessage@@YAXPAVMessageQueue@@H@Z)
void PurgeMessageQueueMessage(MessageQueue* In, int ID)
{
    In->Purge(MessageQueue::PurgeAll | MessageQueue::MatchByType, ID, 0);
}

// 0x0046a560 (PDB: 0x0046bf10 / ?InitMessageQueue@@YAXPAVMessageQueue@@@Z)
void InitMessageQueue(MessageQueue* In)
{
    MessageQueue::QueueEntry* cur = static_cast<MessageQueue::QueueEntry*>(In->mHead->next);
    while (cur != nullptr && cur != In->mTail) {
        MessageQueue::QueueEntry* toDelete = cur;
        cur = static_cast<MessageQueue::QueueEntry*>(cur->next);
        LIST_DeleteFunc(toDelete);
        MessageQueue::QueueEntry::s_MessageQueueAlloc.Free(toDelete);
    }
}

// 0x0046a5a0 (PDB: 0x0046bf50 / ?PurgeMessageQueue@@YAXPAVMessageQueue@@I@Z)
void PurgeMessageQueue(MessageQueue* In, unsigned int flags)
{
    In->Purge(flags, 0, 0);
}

// =========================================================================
// StateMachine (0x004693b0, 0x0046a600..0x0046ac8b)
// =========================================================================

// 0x004693b0 (PDB: 0x0046ad60 / ?GetStateHistory@StateMachine@@QBEHH@Z)
int StateMachine::GetStateHistory(int statesAgo) const
{
    if (statesAgo < 4) {
        return stateHistory[statesAgo];
    }
    return -1;
}

// 0x0046a600 (PDB: 0x0046bfb0 / ?CreateStatePools@StateMachine@@IAEXXZ)
void StateMachine::CreateStatePools()
{
    for (int i = 0; i < static_cast<int>(m_numStateBuffers); ++i) {
        StateNode node;
        node.flags = 0;
        node.pStateBuffer = reinterpret_cast<StateObj*>(
            static_cast<uint8_t*>(m_pStateObjPool) + i * m_stateObjSize);
        m_StateFreeList.push_back(node);
    }

    for (int i = 0; i < static_cast<int>(m_maxSubStateDepth); ++i) {
        StateNode node;
        node.flags = 0;
        node.pStateBuffer = reinterpret_cast<StateObj*>(
            static_cast<uint8_t*>(m_pSubStateObjPool) + i * m_subStateObjSize);
        m_SubStateFreeList.push_back(node);
    }
}

// 0x0046a690 (PDB: 0x0046c040 / ?AllocState@StateMachine@@IAEPAVStateObj@@XZ)
StateObj* StateMachine::AllocState()
{
    const StateNode node = m_StateFreeList.front();
    m_StateFreeList.pop_front();
    if (node.flags & 1u) {
        node.pStateBuffer->~StateObj();
    }
    return node.pStateBuffer;
}

// 0x0046a6f0 (PDB: 0x0046c0a0 / ?AllocSubState@StateMachine@@IAEPAVStateObj@@XZ)
StateObj* StateMachine::AllocSubState()
{
    const StateNode node = m_SubStateFreeList.front();
    m_SubStateFreeList.pop_front();
    if (node.flags & 1u) {
        node.pStateBuffer->~StateObj();
    }
    return node.pStateBuffer;
}

// 0x0046a750 (PDB: 0x0046c100 / ?SetInitState@StateMachine@@QAEXPAUPlayerData@@H@Z)
void StateMachine::SetInitState(PlayerData* player, int stateID)
{
    entryStateID = stateID;
    StateObj* stateObj = m_StateCreateFunc[stateID](AllocState(), 0);

    Message message;
    message.ID = 0x100001;
    message.Data = 0;

    m_pState->state = stateObj;
    m_pState->stateMachine = this;
    m_pState->laststate = nullptr;
    stateObj->m_stateID = stateID;
    mReturnState = -1;
    stateObj->Entry(player, reinterpret_cast<int>(&message));
}

// 0x0046a7c0 (PDB: 0x0046c170 / ?PushSubState@StateMachine@@QAEXPAUPlayerData@@HH@Z)
void StateMachine::PushSubState(PlayerData* player, int substateID, int data)
{
    Message message;
    message.ID = 0x100001;
    message.Data = data;

    StateObj* prevState = m_pState->state;
    StateObj* subState = m_SubStateCreateFunc[substateID - 0x40](AllocSubState(), data);
    m_pState->state = subState;
    prevState->m_subState = subState;
    subState->m_superState = prevState;
    subState->m_topState = prevState->m_topState;
    subState->m_stateID = substateID;

    m_pState->Event.Purge(MessageQueue::PurgeDefault, 0, 0);
    m_pState->state->Entry(player, reinterpret_cast<int>(&message));
}

// 0x0046a840 (PDB: 0x0046c1f0 / ?PopSubState@StateMachine@@QAEXPAUPlayerData@@HPAVStateObj@@@Z)
void StateMachine::PopSubState(PlayerData* player, int data, StateObj* subState)
{
    Message message;
    message.ID = 0x100004;
    message.Data = data;

    if (subState == nullptr) {
        subState = m_pState->state;
    }

    StateObj* superState = subState->m_superState;
    StateObj* cur = m_pState->state;
    while (cur != superState) {
        StateObj* exiting = cur;
        cur = cur->m_superState;
        exiting->Exit(player, reinterpret_cast<int>(&message));
        exiting->m_superState = nullptr;
        m_pState->state = cur;
        cur->m_subState = nullptr;

        StateNode node;
        node.flags = 1;
        node.pStateBuffer = exiting;
        m_SubStateFreeList.push_back(node);
    }
}

// 0x0046a8d0 (PDB: 0x0046c280 / ?SwitchSubStates@StateMachine@@QAEXPAUPlayerData@@HH@Z)
void StateMachine::SwitchSubStates(PlayerData* player, int substateID, int data)
{
    if (m_pState->state->m_superState != nullptr) {
        PopSubState(player, data, nullptr);
    }
    PushSubState(player, substateID, data);
}

// 0x0046a910 (PDB: 0x0046c2c0 / ?InitStates@StateMachine@@IAEXHPAP6APAVStateObj@@PAXH@ZHH1@Z)
void StateMachine::InitStates(int maxStateSize, StateCreateFunc* pStateCreateFuncs,
                              int maxSubStateSize, int subStateDepth,
                              StateCreateFunc* pSubStateCreateFuncs)
{
    m_stateObjSize = (maxStateSize + 15) & ~15;
    m_subStateObjSize = (maxSubStateSize + 15) & ~15;
    m_numStateBuffers = 3;
    m_pStateObjPool = cdc::Alloc::Default()->Alloc(
        static_cast<unsigned int>(m_numStateBuffers) * static_cast<unsigned int>(m_stateObjSize),
        cdc::kMemTagDefault
    );
    m_StateCreateFunc = pStateCreateFuncs;

    m_maxSubStateDepth = static_cast<unsigned char>(subStateDepth + 1);
    m_pSubStateObjPool = cdc::Alloc::Default()->Alloc(
        static_cast<unsigned int>(m_maxSubStateDepth) * static_cast<unsigned int>(m_subStateObjSize),
        cdc::kMemTagDefault
    );
    m_SubStateCreateFunc = pSubStateCreateFuncs;

    CreateStatePools();
}

// 0x0046a9b0 (PDB: 0x0046c360 / ??1StateMachine@@UAE@XZ)
StateMachine::~StateMachine()
{
    if (m_pStateObjPool != nullptr) {
        cdc::Alloc::Default()->Free(m_pStateObjPool);
    }
    m_pStateObjPool = nullptr;

    if (m_pSubStateObjPool != nullptr) {
        cdc::Alloc::Default()->Free(m_pSubStateObjPool);
    }
    m_pSubStateObjPool = nullptr;
}

// 0x0046aa20 (PDB: 0x0046c3d0 / ?FlushStates@StateMachine@@QAEXPAUPlayerData@@@Z)
void StateMachine::FlushStates(PlayerData* player)
{
    while (m_pState->state->m_superState != nullptr) {
        PopSubState(player, 0, nullptr);
    }

    Message message;
    message.ID = 0x100004;
    message.Data = 0;
    m_pState->state->Exit(player, reinterpret_cast<int>(&message));

    StateNode node;
    node.flags = 1;
    node.pStateBuffer = m_pState->state;
    m_StateFreeList.push_back(node);

    m_pState->laststate = nullptr;
    m_pState->state = nullptr;
    m_pState->stateMachine = nullptr;
    m_pState->Event.Purge(MessageQueue::PurgeDefault, 0, 0);
    m_pState->Defer.Purge(MessageQueue::PurgeDefault, 0, 0);
    mReturnState = -1;
    m_pState = nullptr;
}

// 0x0046aae0 (PDB: 0x0046c490 / ?SwitchStates@StateMachine@@QAEXPAUPlayerData@@HH@Z)
void StateMachine::SwitchStates(PlayerData* player, int stateID, int data)
{
    Message message;
    message.Data = data;

    entryStateID    = stateHistory[3];
    stateHistory[3] = stateHistory[2];
    stateHistory[2] = stateHistory[1];
    stateHistory[1] = stateHistory[0];
    stateHistory[0] = stateID;
    mNextState      = stateID;

    while (m_pState->state->m_superState != nullptr) {
        PopSubState(player, data, nullptr);
    }

    m_pState->Event.Purge(MessageQueue::PurgeDefault, 0, 0);

    message.ID = 0x100004;
    m_pState->state->Exit(player, reinterpret_cast<int>(&message));

    m_pState->laststate = m_pState->state;

    StateNode node;
    node.flags = 1;
    node.pStateBuffer = m_pState->state;
    m_StateFreeList.push_back(node);

    StateObj* newState = m_StateCreateFunc[stateID](AllocState(), data);
    m_pState->Event.Purge(MessageQueue::PurgeDefault, 0, 0);
    m_pState->state = newState;
    newState->m_stateID = stateID;

    message.ID = 0x100001;
    m_pState->state->Entry(player, reinterpret_cast<int>(&message));

    if (mNextState != -1) {
        gPlayer->interpoBlend->ChangePlayerState(stateID, -1, true);
    }
    mNextState = -1;

    if (m_InProcess) {
        m_StateSwitchedWhileInProcess = true;
    }
}
