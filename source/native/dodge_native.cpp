// Manual Dodging for KCD1: native directional dodge and independent free backstep.
// Native calls are restricted to the verified retail ABI.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <bcrypt.h>
#include <array>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "dodge_input.h"
#include "backstep_animation.h"
#include "dodge_timing.h"
#include "backstep_motion.h"
#include "dodge_stamina.h"
#pragma comment(lib, "bcrypt.lib")
namespace {
using namespace manualdodging;
static_assert(sizeof(void*) == 8);
#ifdef MANUAL_DODGING_DIAGNOSTICS
constexpr bool diagnostics=true;
#else
constexpr bool diagnostics=false;
#endif
struct Build final {
    static constexpr std::uintptr_t playerInputTable = 0x26B1388;
    static constexpr std::uintptr_t onAction = 0x1FFEE0;
    static constexpr std::uintptr_t gameServices = 0x34FFD10;
    static constexpr std::uintptr_t consoleSlot = 0x29D1768;
    static constexpr std::uintptr_t consoleTable = 0x26968C8;
    static constexpr std::uintptr_t registerCommand = 0xEC0720;
    static constexpr std::uintptr_t executeString = 0xEC6920;
    static constexpr std::uintptr_t actorTable=0x2228BE8;
    static constexpr std::uintptr_t admitAction=0x432020, handClass=0x303AD8;
    // Exact guard action vtables from stock RTTI. Native selector checks the
    // active primary action (slot zero), not passive auxiliary triggers.
    static constexpr std::array<std::uintptr_t,9> guardTables{0x21AEF00,0x21AEEB8,0x21AEE80,
        0x21AB900,0x21AB8B8,0x21AB880,0x21AB6A8,0x21AB660,0x21AB628};
    static constexpr std::uintptr_t perfectBlockAction=0x21B33E0;
    static constexpr std::uintptr_t attackTable=0x21AECA8, syncAttackTable=0x21AD970;
    static constexpr std::uintptr_t attackWindow=0x5CE2D8, syncAttackWindow=0xF49A94;
    // CSoul accessor and state setter are the original game functions.
    // State 1 is stamina; the setter clamps it and resets native regen on decrease.
    static constexpr std::uintptr_t soulGetter=0x33B518, soulTable=0x2228260, setSoulState=0x229CD0;
    static constexpr std::uintptr_t gameSlot=0x29D1750, entitySystemSlot=0x29D1760;
    static constexpr std::uintptr_t entitySystemTable=0x2796808, entityLookup=0x378490, entityTable=0x21A54C8;
    static constexpr std::uintptr_t clientId=0x306470, entityPhysics=0x36FA40;
    static constexpr std::uintptr_t livingTable=0x21CAC58, livingAction=0x437280;
    static constexpr std::uintptr_t skeletonTable=0x21B21B8,skeletonStart=0x4A9F64;
    static constexpr std::array<unsigned char,32> hash{
        0xcf,0x9f,0x6d,0xc3,0x84,0xed,0xcf,0x35,0xc2,0x06,0x47,0xa9,0x12,0x74,0x5d,0xdb,
        0x8a,0xdb,0x5b,0xa6,0x59,0x53,0xe3,0x29,0xc2,0x4e,0x89,0xdd,0x9c,0x43,0x81,0xaa};
};
using ActionCallback = void(__fastcall*)(void*, const void*, int, float);
using RegisterCommand = void(__fastcall*)(void*, const char*, void(*)(void*), int, const char*);
HMODULE game{}, own{};
HANDLE logFile = INVALID_HANDLE_VALUE;
UINT_PTR startupTimer{};
ULONGLONG started{};
std::atomic_bool installed{false}, armed{false}, startupDone{false};
std::atomic_uint epoch{0}, actionLogLines{0}, backLogLines{0}, timingLogLines{0};
std::atomic_bool registryReported{false}, registryRejected{false}, freeBackstepEnabled{false};
ActionCallback original{};
using WindowCallback=float(__fastcall*)(void*,int);
// Retail CLivingEntity::Action receives type 1, three floats, jump mode and dt.
struct MoveRequest final {int type;float x,y,z;int jump;float dt;};
static_assert(sizeof(MoveRequest)==24&&offsetof(MoveRequest,jump)==16);
using PhysicsAction=int(__fastcall*)(void*,const void*,int);
PhysicsAction originalPhysicsAction{};
std::atomic_bool motionHookReady{false},animationHookReady{false};
using StartAnimationCallback=bool(__fastcall*)(void*,int,const void*);
StartAnimationCallback originalStartAnimation{};
struct AnimationScope final {bool consumed{},accepted{};};
thread_local AnimationScope* animationScope{};
struct FreeMotion final {
    std::uintptr_t physics{},entity{},actor{},target{};
    unsigned entityId{};
    Vec2 backwards{};
    float distance{}, duration{},baseline{.9f};
    ULONGLONG started{};
    bool sampled{},modified{};
    unsigned generation{};
    void reset() noexcept {*this={};}
};
FreeMotion freeMotion{};
SRWLOCK motionLock=SRWLOCK_INIT;
std::atomic<std::uintptr_t> motionIdentity{};
unsigned motionGeneration{};
void resetFreeMotion(unsigned expected=0) noexcept {
    AcquireSRWLockExclusive(&motionLock);
    if(!expected||freeMotion.generation==expected){freeMotion.reset();motionIdentity.store(0,std::memory_order_release);}
    ReleaseSRWLockExclusive(&motionLock);
}
void publishFreeMotion(FreeMotion motion) noexcept {
    AcquireSRWLockExclusive(&motionLock);
    motion.generation=++motionGeneration;
    freeMotion=motion;motionIdentity.store(motion.physics,std::memory_order_release);
    ReleaseSRWLockExclusive(&motionLock);
}
FreeMotion snapshotFreeMotion() noexcept {
    AcquireSRWLockShared(&motionLock);const auto copy=freeMotion;ReleaseSRWLockShared(&motionLock);return copy;
}
void updateFreeMotion(const FreeMotion& motion) noexcept {
    AcquireSRWLockExclusive(&motionLock);
    if(freeMotion.generation==motion.generation)freeMotion=motion;
    ReleaseSRWLockExclusive(&motionLock);
}
WindowCallback originalAttackWindow{},originalSyncAttackWindow{};
thread_local std::uintptr_t localCombatActorIdentity{};
using AdmitAction=bool(__fastcall*)(void*, const void*);
AdmitAction originalAdmit{};
std::atomic_bool admissionReady{false};
struct AdmissionScope final {
    void* actor{};
    bool accepted{};
};
thread_local AdmissionScope* admissionScope=nullptr;
bool __fastcall observedAdmission(void* self,const void* action) noexcept {
    const bool accepted=originalAdmit(self,action);
    if(admissionScope&&admissionScope->actor==self&&accepted)admissionScope->accepted=true;
    return accepted;
}
std::uintptr_t base() noexcept { return reinterpret_cast<std::uintptr_t>(game); }
template<class T> T read(std::uintptr_t a) noexcept {
    T value{}; SIZE_T bytes{};
    if (!a || !ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(a),&value,sizeof(value),&bytes) || bytes != sizeof(value)) return {};
    return value;
}
bool readExact(std::uintptr_t a, void* dst, std::size_t n) noexcept {
    SIZE_T bytes{};
    return a && ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(a),dst,n,&bytes) && bytes==n;
}
void log(const char* msg) noexcept {
    OutputDebugStringA(msg);
    if (logFile==INVALID_HANDLE_VALUE) return;
    DWORD sent{}; WriteFile(logFile,msg,static_cast<DWORD>(std::strlen(msg)),&sent,nullptr);
    WriteFile(logFile,"\r\n",2,&sent,nullptr);
}
void backLog(const char* msg) noexcept {
    if constexpr(diagnostics) if(backLogLines.fetch_add(1,std::memory_order_relaxed)<256)log(msg);
}
void openLog() noexcept {
    wchar_t path[32768]{};
    auto n=GetModuleFileNameW(own,path,static_cast<DWORD>(std::size(path)));
    if (!n || n>=std::size(path)) return;
    wchar_t* last=wcsrchr(path,L'\\');
    if (!last) return;
    constexpr wchar_t name[]=L"manual_dodging.log";
    const auto offset=static_cast<std::size_t>(last+1-path);
    if (offset+std::size(name)>std::size(path)) return;
    std::memcpy(last+1,name,sizeof(name));
    logFile=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
}
bool hashMatches() noexcept {
    wchar_t path[32768]{};
    if (!GetModuleFileNameW(game,path,static_cast<DWORD>(std::size(path)))) return false;
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    BCRYPT_ALG_HANDLE alg{}; BCRYPT_HASH_HANDLE hash{}; std::array<unsigned char,32> result{};
    bool good=false;
    if(BCryptOpenAlgorithmProvider(&alg,BCRYPT_SHA256_ALGORITHM,nullptr,0)>=0 &&
       BCryptCreateHash(alg,&hash,nullptr,0,nullptr,0,0)>=0) {
        std::array<unsigned char,65536> buf{}; DWORD n{}; bool ok=true;
        do {
            if(!ReadFile(file,buf.data(),static_cast<DWORD>(buf.size()),&n,nullptr) ||
               (n && BCryptHashData(hash,buf.data(),n,0)<0)) {ok=false;break;}
        } while(n);
        good=ok && BCryptFinishHash(hash,result.data(),static_cast<ULONG>(result.size()),0)>=0 && result==Build::hash;
    }
    if(hash)BCryptDestroyHash(hash);
    if(alg)BCryptCloseAlgorithmProvider(alg,0);
    CloseHandle(file);
    return good;
}
bool exactBytes(std::uintptr_t addr,const unsigned char* expected,std::size_t count) noexcept {
    std::array<unsigned char,32> actual{};
    return count<=actual.size() && readExact(addr,actual.data(),count) && std::memcmp(actual.data(),expected,count)==0;
}
struct ActionIds final {
    std::uintptr_t registry{},left{},right{},back{},jump{},block{};
    bool valid() const noexcept {return registry&&left&&right&&back&&jump&&block;}
    const void* slot(Action a) const noexcept {
        if(a==Action::Left)return reinterpret_cast<const void*>(registry+8);
        if(a==Action::Right)return reinterpret_cast<const void*>(registry+0x10);
        if(a==Action::Back)return reinterpret_cast<const void*>(registry+0x20);
        return nullptr;
    }
    Action identify(std::uintptr_t a) const noexcept {
        if(!a)return Action::Other;
        if(a==left)return Action::Left;
        if(a==right)return Action::Right;
        if(a==back)return Action::Back;
        if(a==jump)return Action::Jump;
        if(a==block)return Action::Block;
        return Action::Other;
    }
};
bool exactName(std::uintptr_t ptr,const char* expected) noexcept {
    char actual[24]{}; const auto length=std::strlen(expected)+1;
    return length<=sizeof(actual)&&readExact(ptr,actual,length)&&std::memcmp(actual,expected,length)==0;
}
ActionIds ids() noexcept {
    const auto services=read<std::uintptr_t>(base()+Build::gameServices);
    if(!services)return {};
    const auto reg=read<std::uintptr_t>(services+0x30);
    if(!reg)return {};
    ActionIds i{reg,read<std::uintptr_t>(reg+8),read<std::uintptr_t>(reg+0x10),
        read<std::uintptr_t>(reg+0x20),read<std::uintptr_t>(reg+0x28),read<std::uintptr_t>(reg+0x148)};
    // These are engine interned ActionId objects, not raw keyboard scan codes.
    if(!i.valid()||!exactName(i.left,"moveleft")||!exactName(i.right,"moveright")||
       !exactName(i.back,"moveback")||!exactName(i.jump,"jump")||!exactName(i.block,"block")) return {};
    return i;
}
std::uintptr_t activeOpponent(void* listener) noexcept {
    // Verified pointer chain in moveback callback and native selection (0x5634A6).
    // Only presence/identity is used; engine still performs its full admission.
    // Whether the opponent is a hard lock versus soft combat target is not yet
    // established, so this is strictly an opt-in experimental mode.
    auto input=read<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(listener)+0x20);
    if(!input)return 0;
    auto actor=read<std::uintptr_t>(input+0x10);
    if(!actor)return 0;
    auto state=read<std::uintptr_t>(actor+0x4B8);
    if(!state)return 0;
    auto target=read<std::uintptr_t>(state+0xCA8);
    if(!target||target==actor||!read<std::uintptr_t>(target+0x4B8))return 0;
    return target;
}
BOOL CALLBACK findGameWindow(HWND w,LPARAM value) noexcept {
    DWORD pid{}; const auto thread=GetWindowThreadProcessId(w,&pid);
    if(pid!=GetCurrentProcessId()||!IsWindowVisible(w))return TRUE;
    wchar_t title[128]{};
    GetWindowTextW(w,title,static_cast<int>(std::size(title)));
    if(wcscmp(title,L"Kingdom Come: Deliverance")!=0)return TRUE;
    *reinterpret_cast<DWORD*>(value)=thread;
    return FALSE;
}
bool ownerThread() noexcept {
    DWORD thread{};
    EnumWindows(findGameWindow,reinterpret_cast<LPARAM>(&thread));
    return thread!=0&&thread==GetCurrentThreadId();
}
bool foreground() noexcept {
    DWORD pid{}; const HWND w=GetForegroundWindow();
    if(w)GetWindowThreadProcessId(w,&pid);
    return pid==GetCurrentProcessId();
}
const char* label(Action a) noexcept {
    switch(a){case Action::Left:return "left";case Action::Right:return "right";
    case Action::Back:return "back";case Action::Jump:return "jump";case Action::Block:return "block";default:return "other";}
}
struct LocalContext final {
    InputRouter router{};
    BlockInterlock block{};
    NativeDodgePlayback nativeDodge{};
    std::uintptr_t listener{},target{};
    unsigned generation{};
    void match(void* self,std::uintptr_t opponent,unsigned g) noexcept {
        const auto id=reinterpret_cast<std::uintptr_t>(self);
        if(id!=listener||g!=generation){block.reset();nativeDodge.reset();}
        if(id!=listener||opponent!=target||g!=generation) {
            router.reset();resetFreeMotion();listener=id;target=opponent;generation=g;
        }
    }
};
// No game pointers are retained for dereferencing; identities only, on the
// input thread. A change of actor/opponent/arming generation resets the policy.
thread_local LocalContext context{};
thread_local BackstepPlayback backstepPlayback{};
// Same actor pointer used by native moveback 0x5B913C/0x5633D0; it is not a retained reference.
std::uintptr_t combatActor(void* listener) noexcept {
    const auto input=read<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(listener)+0x20);
    const auto actor=input?read<std::uintptr_t>(input+0x10):0;
    return actor&&read<std::uintptr_t>(actor+0x4B8)?actor:0;
}
int weaponClass(std::uintptr_t actor,int hand) noexcept {
    const auto state=read<std::uintptr_t>(actor+0x4B8);
    if(!state)return -1;
    // The original actor class getter reads the cached class of each hand when
    // available. Otherwise it resolves the native item and database row.
    if(read<unsigned char>(state+0xBD8)){
        int result=-1;
        return readExact(state+0xC80+4*hand,&result,sizeof(result))?result:-1;
    }
    constexpr unsigned char sig[]={0x40,0x53,0x48,0x83,0xEC,0x20};
    if(!exactBytes(base()+Build::handClass,sig,sizeof(sig)))return -1;
    using GetClass=std::uintptr_t(__fastcall*)(void*,int);
    const auto cls=reinterpret_cast<GetClass>(base()+Build::handClass)(reinterpret_cast<void*>(actor),hand);
    return cls?read<int>(cls):-1;
}
float scaleWindowForPlayer(void* source,int kind,float originalWindow) noexcept {
    if(!armed.load(std::memory_order_relaxed)||!localCombatActorIdentity||(kind!=6&&kind!=7)||originalWindow<=0)return originalWindow;
    // Native attack constructors store the owning action manager at C0; stock
    // action virtual +A0 reads actor+4A8 through the actor pointer at F0.
    const auto action=reinterpret_cast<std::uintptr_t>(source);
    const auto attacker=read<std::uintptr_t>(action+0xF0);
    if(!attacker||attacker==localCombatActorIdentity)return originalWindow;
    const auto manager=read<std::uintptr_t>(action+0xC0);
    if(!manager||read<std::uintptr_t>(attacker+0x4A8)!=manager)return originalWindow;
    const auto state=read<std::uintptr_t>(attacker+0x4B8);
    const auto liveDefender=state?read<std::uintptr_t>(state+0xCA8):0;
    // Compare identity only; do not dereference a cached actor pointer. The
    // defender below comes from the live native attack owner's opponent.
    if(!liveDefender||liveDefender!=localCombatActorIdentity||!read<std::uintptr_t>(liveDefender+0x4B8))return originalWindow;
    auto row=read<std::uintptr_t>(action+0xD8);
    float unscaled{};
    if(!row||!readExact(row+0xC8,&unscaled,sizeof(unscaled)))return originalWindow;
    const auto right=weaponClass(liveDefender,0),left=weaponClass(liveDefender,1);
    const auto adjusted=adjustedDodgeWindow(originalWindow,unscaled,kind,right,left);
    if constexpr(diagnostics) if(adjusted!=originalWindow&&timingLogLines.fetch_add(1,std::memory_order_relaxed)<64){
        char line[160]{};std::snprintf(line,sizeof(line),"ManualDodging player window kind=%d right=%d left=%d original=%.4f adjusted=%.4f",kind,right,left,originalWindow,adjusted);log(line);
    }
    return adjusted;
}
float __fastcall attackWindowHook(void* self,int kind) noexcept {
    return scaleWindowForPlayer(self,kind,originalAttackWindow(self,kind));
}
float __fastcall syncAttackWindowHook(void* self,int kind) noexcept {
    return scaleWindowForPlayer(self,kind,originalSyncAttackWindow(self,kind));
}
template<std::size_t N> bool knownTable(std::uintptr_t table,const std::array<std::uintptr_t,N>& tables) noexcept {
    for(auto offset:tables)if(table==base()+offset)return true;
    return false;
}
std::uintptr_t primaryAction(std::uintptr_t actor) noexcept {
    // Native 0x5635F4 -> 0x21C308 -> 0x21C340 reads this exact slot.
    const auto manager=read<std::uintptr_t>(actor+0x4A8);
    if(!manager)return 0;
    std::uintptr_t begin{},end{};
    if(!readExact(manager+0x68,&begin,sizeof(begin))||!readExact(manager+0x70,&end,sizeof(end))||
       !begin||end<=begin||(end-begin)%8||end-begin>32*8)return 0;
    return read<std::uintptr_t>(begin);
}
bool idleGuard(std::uintptr_t actor) noexcept {
    const auto action=primaryAction(actor);
    if(!action)return false;
    const auto table=read<std::uintptr_t>(action);
    if(knownTable(table,Build::guardTables))return true;
    // A real native block, hit or attack in progress still owns the animation.
    // An auxiliary block trigger is not an active action and never vetoes the step.
    char line[128]{};std::snprintf(line,sizeof(line),"ManualDodging primary action busy: RVA=%llx",static_cast<unsigned long long>(table>=base()?table-base():0));backLog(line);return false;
}
unsigned localEntityId() noexcept {
    auto gameObject=read<std::uintptr_t>(base()+Build::gameSlot);
    const auto gameTable=read<std::uintptr_t>(gameObject);
    const auto getter=read<std::uintptr_t>(gameTable+15*sizeof(void*));
    if(!gameObject||!gameTable||getter<base()+0x1000||getter>=base()+0x2186000)return 0;
    using Framework=void*(__fastcall*)(void*);
    const auto framework=reinterpret_cast<std::uintptr_t>(reinterpret_cast<Framework>(getter)(reinterpret_cast<void*>(gameObject)));
    const auto table=read<std::uintptr_t>(framework);
    if(!framework||!table||read<std::uintptr_t>(table+69*sizeof(void*))!=base()+Build::clientId)return 0;
    using ClientId=unsigned(__fastcall*)(void*);
    return reinterpret_cast<ClientId>(base()+Build::clientId)(reinterpret_cast<void*>(framework));
}
// Local-player-only stamina access: resolve the current entity on every request.
struct StaminaSnapshot final {
    unsigned entityId{};
    std::uintptr_t soul{};
    float value{};
    bool valid() const noexcept {return entityId&&soul&&validStamina(value);}
};
std::uintptr_t nativeMethod(std::uintptr_t object,std::size_t slot) noexcept {
    const auto table=read<std::uintptr_t>(object);
    const auto fn=read<std::uintptr_t>(table?table+slot*sizeof(void*):0);
    return fn>=base()+0x1000&&fn<base()+0x2186000?fn:0;
}
StaminaSnapshot currentStamina() noexcept {
    if(!ownerThread()||!foreground())return {};
    const auto id=localEntityId();
    if(!id)return {};
    const auto gameObject=read<std::uintptr_t>(base()+Build::gameSlot);
    const auto frameworkMethod=nativeMethod(gameObject,15);
    if(!frameworkMethod)return {};
    using GetObject=void*(__fastcall*)(void*);
    const auto framework=reinterpret_cast<std::uintptr_t>(reinterpret_cast<GetObject>(frameworkMethod)(reinterpret_cast<void*>(gameObject)));
    const auto actorSystemMethod=nativeMethod(framework,25);
    if(!actorSystemMethod)return {};
    const auto actorSystem=reinterpret_cast<std::uintptr_t>(reinterpret_cast<GetObject>(actorSystemMethod)(reinterpret_cast<void*>(framework)));
    if(!nativeMethod(actorSystem,3))return {};
    constexpr unsigned char getterSig[]={0x40,0x53,0x48,0x83,0xEC,0x20,0x48,0x8B,0x0D};
    constexpr unsigned char setterSig[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x08,0x57,0x48,0x83,0xEC,0x60};
    if(!exactBytes(base()+Build::soulGetter,getterSig,sizeof(getterSig))
       ||!exactBytes(base()+Build::setSoulState,setterSig,sizeof(setterSig)))return {};
    using GetSoul=void*(__fastcall*)(void*,unsigned);
    const auto soul=reinterpret_cast<std::uintptr_t>(reinterpret_cast<GetSoul>(base()+Build::soulGetter)(nullptr,id));
    if(!soul||read<std::uintptr_t>(soul)!=base()+Build::soulTable)return {};
    float value{};
    // Original CSoul::GetState reads state 1 from this field. Never mutate it directly.
    if(!readExact(soul+0x508,&value,sizeof(value))||!validStamina(value))return {};
    return {id,soul,value};
}
bool chargeDodge(const StaminaSnapshot& before,DodgeKind kind) noexcept {
    if(!before.valid())return false;
    const auto now=currentStamina();
    if(!now.valid()||now.entityId!=before.entityId||now.soul!=before.soul)return false;
    const auto amount=remainingDodgeCost(kind,before.value,now.value);
    const auto target=now.value-amount;
    float actual=now.value;
    if(amount>0.f){
        using SetState=float(__fastcall*)(void*,int,float);
        actual=reinterpret_cast<SetState>(base()+Build::setSoulState)(reinterpret_cast<void*>(now.soul),1,target);
    }
#ifdef MANUAL_DODGING_STAMINA_DIAGNOSTICS
    static std::atomic_uint lines{0};
    if(lines.fetch_add(1,std::memory_order_relaxed)<128){
        char line[180]{};
        std::snprintf(line,sizeof(line),"ManualDodging stamina %s before=%.2f nativeAfter=%.2f requested=%.2f resulting=%.2f",
            kind==DodgeKind::FreeBackstep?"free backstep":"perfect dodge",before.value,now.value,amount,actual);
        log(line);
    }
#endif
    return validStamina(actual)&&actual<=target+.01f;
}
void prepareFreeMotion(std::uintptr_t actor,int right,int left,const BackstepAnimation& clip) noexcept {
    resetFreeMotion();
    const float distance=backstepTargetDistance(right,left);
    if(!motionHookReady.load()||distance<=0)return;
    const auto id=localEntityId();
    const auto system=read<std::uintptr_t>(base()+Build::entitySystemSlot);
    if(!id||!system||read<std::uintptr_t>(system)!=base()+Build::entitySystemTable||
       read<std::uintptr_t>(base()+Build::entitySystemTable+0x60)!=base()+Build::entityLookup){backLog("ManualDodging motion: local entity unavailable");return;}
    using FindEntity=void*(__fastcall*)(void*,unsigned);
    const auto entity=reinterpret_cast<std::uintptr_t>(reinterpret_cast<FindEntity>(base()+Build::entityLookup)(reinterpret_cast<void*>(system),id));
    if(!entity||read<std::uintptr_t>(entity)!=base()+Build::entityTable||read<unsigned>(entity+0x0C)!=id)return;
    constexpr unsigned char sig[]={0x40,0x53,0x48,0x83,0xEC,0x20};
    if(!exactBytes(base()+Build::entityPhysics,sig,sizeof(sig)))return;
    using GetPhysics=void*(__fastcall*)(void*);
    const auto phys=reinterpret_cast<std::uintptr_t>(reinterpret_cast<GetPhysics>(base()+Build::entityPhysics)(reinterpret_cast<void*>(entity)));
    if(!phys||read<std::uintptr_t>(phys)!=base()+Build::livingTable)return;
    // Native GetWorldDir 1D4D2C4 extracts column Y of the world matrix.
    const float x=read<float>(entity+0x5C), y=read<float>(entity+0x6C);
    const float length=std::hypot(x,y);
    if(!std::isfinite(length)||length<.5f)return;
    FreeMotion motion{};
    motion.physics=phys;motion.entity=entity;motion.actor=actor;motion.target=context.target;
    motion.entityId=id;motion.backwards={-x/length,-y/length};motion.distance=distance;
    motion.duration=clip.duration/clip.speed;motion.started=GetTickCount64();
    publishFreeMotion(motion);
    char line[128]{};std::snprintf(line,sizeof(line),"ManualDodging motion armed target=%.2f m duration=%.3f",static_cast<double>(distance),static_cast<double>(motion.duration));backLog(line);
}
int __fastcall physicsActionHook(void* self,const void* action,int threadSafe) noexcept {
    if(!motionIdentity.load(std::memory_order_acquire)||!action)return originalPhysicsAction(self,action,threadSafe);
    auto motion=snapshotFreeMotion();
    if(!motion.physics)return originalPhysicsAction(self,action,threadSafe);
    const float elapsed=static_cast<float>(GetTickCount64()-motion.started)*.001f;
    if(elapsed>=motion.duration||!armed.load(std::memory_order_relaxed)){resetFreeMotion(motion.generation);return originalPhysicsAction(self,action,threadSafe);}
    const auto physical=reinterpret_cast<std::uintptr_t>(self);
    // Foreign type 0 is an IEntity; exact live entity identity limits the
    // adjustment even if the animation and input run on different threads.
    if(physical!=motion.physics&&
       (read<short>(physical+0x28)!=0||read<std::uintptr_t>(physical+0x20)!=motion.entity))return originalPhysicsAction(self,action,threadSafe);
    if(!foreground()||read<unsigned>(motion.entity+0x0C)!=motion.entityId||
       (read<short>(physical+0x28)==0&&read<std::uintptr_t>(physical+0x20)!=motion.entity)){
        backLog("ManualDodging motion cancelled: physical owner or focus changed");resetFreeMotion(motion.generation);return originalPhysicsAction(self,action,threadSafe);}
    const auto actorState=read<std::uintptr_t>(motion.actor+0x4B8);
    const auto primary=primaryAction(motion.actor);
    if(!actorState||read<std::uintptr_t>(actorState+0xCA8)!=motion.target||!primary||
       !knownTable(read<std::uintptr_t>(primary),Build::guardTables)){
        backLog("ManualDodging motion cancelled by native action/context");resetFreeMotion(motion.generation);return originalPhysicsAction(self,action,threadSafe);
    }
    if(read<int>(reinterpret_cast<std::uintptr_t>(action))!=1)return originalPhysicsAction(self,action,threadSafe);
    MoveRequest request{};
    if(!readExact(reinterpret_cast<std::uintptr_t>(action),&request,sizeof(request))||(request.jump!=0&&request.jump!=3))return originalPhysicsAction(self,action,threadSafe);
    const float projected=request.x*motion.backwards.x+request.y*motion.backwards.y;
    if(!motion.sampled&&projected>.15f){motion.baseline=std::clamp(projected,.54f,1.8f);motion.sampled=true;}
    const auto result=scaleBackstepMotion({request.x,request.y},motion.backwards,motion.baseline,motion.distance,elapsed,motion.duration);
    if(result.x!=request.x||result.y!=request.y){request.x=result.x;request.y=result.y;
        if(!motion.modified){backLog("ManualDodging native living velocity scaled");motion.modified=true;}
        updateFreeMotion(motion);
        return originalPhysicsAction(self,&request,threadSafe);
    }
    return originalPhysicsAction(self,action,threadSafe);
}
bool __fastcall startAnimationHook(void* self,int id,const void* parameters) noexcept {
    if(!animationScope||animationScope->consumed)return originalStartAnimation(self,id,parameters);
    animationScope->consumed=true;
    alignas(16) std::array<unsigned char,64> params{};
    if(!readExact(reinterpret_cast<std::uintptr_t>(parameters),params.data(),params.size()))return originalStartAnimation(self,id,parameters);
    // Retail flags at +18h: allow restart, retain the final key for the
    // higher-layer fade-out, and never loop the one-shot free step.
    // CA_FADEOUT and CA_REPEAT_LAST_KEY are the documented CryEngine pair.
    unsigned flags{};std::memcpy(&flags,params.data()+0x18,sizeof(flags));flags=backstepOverlayFlags(flags);
    std::memcpy(params.data()+0x18,&flags,sizeof(flags));
    const bool accepted=originalStartAnimation(self,id,params.data());
    animationScope->accepted=accepted;
    return accepted;
}
bool startFreeBackstep(void* self) noexcept {
    if(!animationHookReady.load()){backLog("ManualDodging free animation overlay unavailable");return false;}
    if (!ownerThread() || !foreground()){backLog("ManualDodging backstep rejected: thread/focus");return false;}
    const auto actor=combatActor(self);
    if(!actor){backLog("ManualDodging backstep rejected: actor state");return false;}
    const auto state=read<std::uintptr_t>(actor+0x4B8);
    int guardType=-1,stance=-1,zone=-1;
    if(!state||!readExact(state+0xBE0,&guardType,sizeof(guardType))||guardType!=0){backLog("ManualDodging backstep rejected: not main guard");return false;}
    if(!idleGuard(actor))return false;
    const auto stamina=currentStamina();
    if(!stamina.valid()||!canAffordDodge(DodgeKind::FreeBackstep,stamina.value)){
        backLog("ManualDodging free backstep rejected: insufficient stamina or unavailable soul");
        return false;
    }
    // The original actor virtual +68 (0x4936C0) returns state+0xBEC.
    // +0xBF0 is RequestedGuardZoneId and normally -1 after a request resolves.
    if(!readExact(state+0xBE8,&stance,sizeof(stance))||!readExact(state+0xBEC,&zone,sizeof(zone)))return false;
    const auto right=weaponClass(actor,0),left=weaponClass(actor,1);
    const auto clip=selectBackstep(right,left,stance,zone);
    if(!clip.valid()){
        char line[160]{};std::snprintf(line,sizeof(line),"ManualDodging no exact clip right=%d left=%d stance=%d zone=%d",right,left,stance,zone);backLog(line);return false;
    }
    const auto c=read<std::uintptr_t>(base()+Build::consoleSlot);
    if(!c||read<std::uintptr_t>(c)!=base()+Build::consoleTable||
       read<std::uintptr_t>(base()+Build::consoleTable+35*sizeof(void*))!=base()+Build::executeString) return false;
    constexpr unsigned char sig[]={0x48,0x89,0x5c,0x24,0x10,0x48,0x89,0x74,0x24,0x18};
    if(!exactBytes(base()+Build::executeString,sig,sizeof(sig))) return false;
    // The input adapter admits only fresh edges after the previous full clip.
    // Native hits, blocks and timed dodges still own their original actions.
    char command[192]{};
    std::snprintf(command,sizeof(command),"!g_localActor:StartAnimation(0,'%s',%d,%.2f,%.2f,0)",clip.name,backstepOverlayLayer,static_cast<double>(clip.blend),static_cast<double>(clip.speed));
    using Execute=void(__fastcall*)(void*, const char*, bool, bool);
    AnimationScope scope{};
    animationScope=&scope;
    reinterpret_cast<Execute>(base()+Build::executeString)(reinterpret_cast<void*>(c),command,false,false);
    animationScope=nullptr;
    if(animationHookReady.load()&&(!scope.consumed||!scope.accepted)){
        backLog(scope.consumed?"ManualDodging animation request declined by engine":"ManualDodging restart hook not reached");resetFreeMotion();return false;
    }
    // The animation was accepted. This is the single cost transaction for a free backstep.
    if(!chargeDodge(stamina,DodgeKind::FreeBackstep)){
        backLog("ManualDodging stamina transaction unavailable; free motion cancelled");
        resetFreeMotion();return false;
    }
    backstepPlayback.start(actor,GetTickCount64(),clip);
    prepareFreeMotion(actor,right,left,clip);
    char line[192]{};std::snprintf(line,sizeof(line),"ManualDodging free backstep clip=%s right=%d left=%d stance=%d zone=%d",clip.name,right,left,stance,zone);backLog(line);
    return true;
}
void __fastcall hookedAction(void* self,const void* actionId,int mode,float value) noexcept {
    // Native action activation modes are press=1, release=2, hold=4.
    // Only the verified block action needs hold interception.
    if(mode!=1&&mode!=2&&mode!=4){original(self,actionId,mode,value);return;}
    if(mode==4){
        const auto services=read<std::uintptr_t>(base()+Build::gameServices);
        const auto registry=services?read<std::uintptr_t>(services+0x30):0;
        const auto blockId=registry?read<std::uintptr_t>(registry+0x148):0;
        if(!blockId||read<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(actionId))!=blockId){original(self,actionId,mode,value);return;}
    }
    const auto actions=ids();
    if(!actions.valid()){
        if(!registryRejected.exchange(true))log("ManualDodging ActionId registry not verified; preserving original input.");
        original(self,actionId,mode,value);return;
    }
    if(!registryReported.exchange(true))log("ManualDodging ActionId registry verified.");
    const auto event=actions.identify(read<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(actionId)));
    auto target=foreground()?activeOpponent(self):0;
    // Only the native local player input listener supplies this identity.
    localCombatActorIdentity=target?combatActor(self):0;
    if(event==Action::Other){original(self,actionId,mode,value);return;}
    context.match(self,target,epoch.load(std::memory_order_relaxed));
    const auto actor=combatActor(self);
    const auto primary=actor?primaryAction(actor):0;
    const bool nativePlaying=context.nativeDodge.active(actor,primary);
    const bool freePlaying=backstepPlayback.active(actor,GetTickCount64());
    if(event==Action::Block){
        const auto edge=mode==1?Edge::Press:mode==2?Edge::Release:Edge::Hold;
        const bool forbid=armed.load()&&target&&(nativePlaying||freePlaying);
        if(context.block.route(edge,forbid))original(self,actionId,mode,value);
        else if(mode==1)backLog("ManualDodging block ignored during dodge");
        return;
    }
    if(mode==4){original(self,actionId,mode,value);return;}
    char line[180]{};
    std::snprintf(line,sizeof(line),"ManualDodging %s %s target=%s armed=%s",label(event),mode==1?"press":"release",
        target?"yes":"no",armed.load()?"yes":"no");
    if constexpr(diagnostics) if((target||event==Action::Jump)&&actionLogLines.fetch_add(1,std::memory_order_relaxed)<512)log(line);
    if(!armed.load()||!target) {
        context.router.reset();
        original(self,actionId,mode,value);
        return;
    }
    const auto result=context.router.route(event,mode==1?Edge::Press:Edge::Release,true,freeBackstepEnabled.load());
    if(result.reactiveEdge==Edge::Press && result.reactive!=Action::Other && context.block.held()){
        context.router.cancelPendingReactive();
        backLog("ManualDodging dodge ignored while block held");
        return;
    }
    if(result.freeBackstep){
        if(freePlaying||nativePlaying){
            context.router.cancelPendingReactive();
            backLog("ManualDodging back chord ignored: free animation still playing");
            return;
        }
        auto* nativeId=actions.slot(Action::Back);
        backLog("ManualDodging back chord dispatched");
        // Do not suppress the stock moveback callback because an additional
        // prototype-only actor check fails. Engine owns the reactive action.
        if(!nativeId)return;
        const auto stamina=currentStamina();
        if(stamina.valid()&&!canAffordDodge(DodgeKind::PerfectDodge,stamina.value)){
            context.router.cancelPendingReactive();return;
        }
        const auto priorAction=actor?primaryAction(actor):0;
        AdmissionScope scope{reinterpret_cast<void*>(actor),false};
        admissionScope=&scope;
        original(self,nativeId,1,1.0f);
        admissionScope=nullptr;
        if(scope.accepted){
            const auto admitted=primaryAction(actor);
            if(admitted&&admitted!=priorAction&&read<std::uintptr_t>(admitted)==base()+Build::perfectBlockAction){
                context.nativeDodge.start(actor,admitted);
                chargeDodge(stamina,DodgeKind::PerfectDodge);
            }
            resetFreeMotion();backLog("ManualDodging native timed back dodge accepted");return;
        }
        if(!actor||combatActor(self)!=actor||activeOpponent(self)!=target){backLog("ManualDodging backstep rejected: actor/target changed");return;}
        const auto action=primaryAction(actor);
        // KCD1 routes native Dodge through C_CombatActorActionPerfectBlock.
        // Never start a second animation if the original just selected one.
        if(action&&action!=priorAction&&read<std::uintptr_t>(action)==base()+Build::perfectBlockAction){
            context.nativeDodge.start(actor,action);chargeDodge(stamina,DodgeKind::PerfectDodge);
            resetFreeMotion();backLog("ManualDodging native timed back dodge accepted (primary action)");return;
        }
        if(!startFreeBackstep(self))backLog("ManualDodging free backstep not started");
        return;
    }
    if(result.reactive!=Action::Other) {
        const void* nativeId=actions.slot(result.reactive);
        if(nativeId) {
            // Call the ORIGINAL engine action listener with a verified native
            // ActionId. Native timing, trigger checks and ownership are unchanged.
            const auto nativeMode=result.reactiveEdge==Edge::Press?1:2;
            if(nativeMode==1&&(nativePlaying||freePlaying)){context.router.cancelPendingReactive();return;}
            const auto stamina=nativeMode==1?currentStamina():StaminaSnapshot{};
            if(nativeMode==1&&stamina.valid()&&!canAffordDodge(DodgeKind::PerfectDodge,stamina.value)){
                context.router.cancelPendingReactive();return;
            }
            original(self,nativeId,nativeMode,nativeMode==1?1.0f:0.0f);
            if(nativeMode==1&&actor){
                const auto admitted=primaryAction(actor);
                if(admitted&&admitted!=primary&&read<std::uintptr_t>(admitted)==base()+Build::perfectBlockAction){
                    context.nativeDodge.start(actor,admitted);
                    chargeDodge(stamina,DodgeKind::PerfectDodge);
                    backLog("ManualDodging native timed lateral dodge accepted");
                }
            }
            if constexpr(diagnostics) if(actionLogLines.load(std::memory_order_relaxed)<512)
                log(result.reactive==Action::Back?"ManualDodging native back release dispatched":nativeMode==1?"ManualDodging native lateral request dispatched":"ManualDodging native lateral release dispatched");
        }
    }
    if(result.forwardOriginal)original(self,actionId,mode,value);
}
void enable(void*) noexcept {
    armed.store(true);freeBackstepEnabled.store(true);epoch.fetch_add(1);
    log("ManualDodging 1.0.0 enabled; use manualdodging_test_off to disable.");
}
void disable(void*) noexcept {
    armed.store(false);freeBackstepEnabled.store(false);localCombatActorIdentity=0;resetFreeMotion();backstepPlayback.reset();epoch.fetch_add(1);log("ManualDodging disabled; original action dispatch restored.");
}
bool installAdmissionHook() noexcept {
    auto** slot=reinterpret_cast<void**>(base()+Build::actorTable+0x6A8);
    auto* expected=reinterpret_cast<void*>(base()+Build::admitAction);
    constexpr unsigned char sig[]={0x48,0x8B,0x89,0xA8,0x04,0x00,0x00};
    if(read<void*>(reinterpret_cast<std::uintptr_t>(slot))!=expected||!exactBytes(base()+Build::admitAction,sig,sizeof(sig)))return false;
    originalAdmit=reinterpret_cast<AdmitAction>(expected);
    DWORD old{};if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    const auto prior=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&observedAdmission),expected);
    DWORD ignored{};const bool restored=VirtualProtect(slot,sizeof(void*),old,&ignored)!=FALSE;
    if(prior!=expected||!restored){if(prior==expected&&!restored){InterlockedCompareExchangePointer(slot,expected,reinterpret_cast<void*>(&observedAdmission));VirtualProtect(slot,sizeof(void*),old,&ignored);}return false;}
    return true;
}
bool installWindowHook(std::uintptr_t table,std::uintptr_t native,WindowCallback hook,WindowCallback& saved) noexcept {
    auto** slot=reinterpret_cast<void**>(base()+table+0xE0);
    auto* expected=reinterpret_cast<void*>(base()+native);
    constexpr unsigned char sig[]={0x48,0x89,0x5c,0x24,0x08,0x57,0x48,0x83,0xec,0x20};
    if(read<void*>(reinterpret_cast<std::uintptr_t>(slot))!=expected||!exactBytes(base()+native,sig,sizeof(sig)))return false;
    saved=reinterpret_cast<WindowCallback>(expected);
    DWORD old{};if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    const auto hookPointer=reinterpret_cast<void*>(hook);
    const auto prior=InterlockedCompareExchangePointer(slot,hookPointer,expected);
    DWORD ignored{};const bool restored=VirtualProtect(slot,sizeof(void*),old,&ignored)!=FALSE;
    if(prior!=expected||!restored){if(prior==expected&&!restored){InterlockedCompareExchangePointer(slot,expected,hookPointer);VirtualProtect(slot,sizeof(void*),old,&ignored);}return false;}
    return true;
}
bool installMotionHook() noexcept {
    auto** slot=reinterpret_cast<void**>(base()+Build::livingTable+0x38);
    auto* expected=reinterpret_cast<void*>(base()+Build::livingAction);
    constexpr unsigned char sig[]={0x48,0x8B,0xC4,0x48,0x89,0x58,0x10,0x55,0x56,0x57};
    if(read<void*>(reinterpret_cast<std::uintptr_t>(slot))!=expected||!exactBytes(base()+Build::livingAction,sig,sizeof(sig)))return false;
    originalPhysicsAction=reinterpret_cast<PhysicsAction>(expected);
    DWORD old{};if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    auto* hook=reinterpret_cast<void*>(&physicsActionHook);
    const auto prior=InterlockedCompareExchangePointer(slot,hook,expected);
    DWORD ignored{};const bool restored=VirtualProtect(slot,sizeof(void*),old,&ignored)!=FALSE;
    if(prior!=expected||!restored){if(prior==expected&&!restored){InterlockedCompareExchangePointer(slot,expected,hook);VirtualProtect(slot,sizeof(void*),old,&ignored);}return false;}
    return true;
}
bool installAnimationHook() noexcept {
    auto** slot=reinterpret_cast<void**>(base()+Build::skeletonTable+0x48);
    auto* expected=reinterpret_cast<void*>(base()+Build::skeletonStart);
    constexpr unsigned char sig[]={0x48,0x89,0x5C,0x24,0x20,0x55,0x56,0x57};
    if(read<void*>(reinterpret_cast<std::uintptr_t>(slot))!=expected||!exactBytes(base()+Build::skeletonStart,sig,sizeof(sig)))return false;
    originalStartAnimation=reinterpret_cast<StartAnimationCallback>(expected);
    DWORD old{};if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    auto* hook=reinterpret_cast<void*>(&startAnimationHook);
    const auto prior=InterlockedCompareExchangePointer(slot,hook,expected);
    DWORD ignored{};const bool restored=VirtualProtect(slot,sizeof(void*),old,&ignored)!=FALSE;
    if(prior!=expected||!restored){if(prior==expected&&!restored){InterlockedCompareExchangePointer(slot,expected,hook);VirtualProtect(slot,sizeof(void*),old,&ignored);}return false;}
    return true;
}
bool installHook(void* console) noexcept {
    constexpr unsigned char sig[]={0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x74,0x24,0x10,0x57,0x48,0x83,0xec,0x60};
    if(!exactBytes(base()+Build::onAction,sig,sizeof(sig)))return false;
    auto** slot=reinterpret_cast<void**>(base()+Build::playerInputTable+sizeof(void*));
    auto* expected=reinterpret_cast<void*>(base()+Build::onAction);
    if(read<void*>(reinterpret_cast<std::uintptr_t>(slot))!=expected)return false;
    // Pin the ASI before publishing its function pointer. The loader must not
    // unload a DLL whose vtable entry remains installed; process exit cleans it.
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&hookedAction),&own))return false;
    original=reinterpret_cast<ActionCallback>(expected);
    DWORD old{};
    if(!VirtualProtect(slot,sizeof(void*),PAGE_READWRITE,&old))return false;
    const auto previous=InterlockedCompareExchangePointer(slot,reinterpret_cast<void*>(&hookedAction),expected);
    DWORD ignored{};const bool restored=VirtualProtect(slot,sizeof(void*),old,&ignored)!=FALSE;
    if(previous!=expected||!restored) {
        // Rollback our pointer if the page remained writable; never overwrite
        // another mod's pointer on a collision.
        if(previous==expected&&!restored) {
            InterlockedCompareExchangePointer(slot,expected,reinterpret_cast<void*>(&hookedAction));
            VirtualProtect(slot,sizeof(void*),old,&ignored);
        }
        return false;
    }
    const auto reg=reinterpret_cast<RegisterCommand>(base()+Build::registerCommand);
    if constexpr(diagnostics){
    reg(console,"manualdodging_test_on",enable,0,"Enable manual dodging diagnostics mode");
    reg(console,"manualdodging_test_off",disable,0,"Disable manual dodging");
    }
    admissionReady.store(installAdmissionHook());
    animationHookReady.store(installAnimationHook());
    log(animationHookReady.load()?"ManualDodging native animation overlay/restart active.":"ManualDodging native animation restart unavailable.");
    motionHookReady.store(installMotionHook());
    log(motionHookReady.load()?"ManualDodging native living movement hook active.":"ManualDodging movement hook unavailable; original movement preserved.");
    const bool attackTiming=installWindowHook(Build::attackTable,Build::attackWindow,attackWindowHook,originalAttackWindow);
    const bool syncTiming=installWindowHook(Build::syncAttackTable,Build::syncAttackWindow,syncAttackWindowHook,originalSyncAttackWindow);
    log(attackTiming&&syncTiming?"ManualDodging equipment timing active for native normal and sync attack windows.":"ManualDodging equipment timing partially unavailable: original path preserved on mismatched slot.");
    installed.store(true);armed.store(true);freeBackstepEnabled.store(true);
    log(animationHookReady.load()&&motionHookReady.load()?"ManualDodging 1.0.0 active.":"ManualDodging 1.0.0 active with reduced functionality; an optional native hook is unavailable.");
    return true;
}
void finish() noexcept {
    startupDone.store(true);
    if(startupTimer){KillTimer(nullptr,startupTimer);startupTimer=0;}
}
void CALLBACK tick(HWND,UINT,UINT_PTR id,DWORD) noexcept {
    if(startupDone.load()||!startupTimer||id!=startupTimer)return;
    if(GetTickCount64()-started>120000){finish();log("ManualDodging startup timed out.");return;}
    if(!ownerThread())return;
    if(!game){
        game=GetModuleHandleW(L"WHGame.dll");
        if(!game)return;
        if(!hashMatches()){finish();log("ManualDodging disabled: unsupported game fingerprint.");return;}
    }
    auto c=read<std::uintptr_t>(base()+Build::consoleSlot);
    if(!c||read<std::uintptr_t>(c)!=base()+Build::consoleTable||
       !read<std::uintptr_t>(c+0x200)||!read<std::uintptr_t>(c+0x208))return;
    if(read<std::uintptr_t>(base()+Build::consoleTable+33*sizeof(void*))!=base()+Build::registerCommand){
        finish();log("ManualDodging disabled: unexpected console ABI.");return;
    }
    finish();
    if(!installHook(reinterpret_cast<void*>(c)))log("ManualDodging disabled: vtable collision or signature mismatch.");
}
} // namespace
extern "C" __declspec(dllexport) void InitializeASI() noexcept {
    if(startupDone.load()||startupTimer||installed.load())return;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
         reinterpret_cast<LPCWSTR>(&InitializeASI),&own))return;
    if constexpr(diagnostics)openLog();
    started=GetTickCount64();
    startupTimer=SetTimer(nullptr,0,250,tick);
    if(!startupTimer){startupDone.store(true);log("ManualDodging startup scheduling failed.");}
}
BOOL WINAPI DllMain(HINSTANCE,DWORD,LPVOID){return TRUE;}
