#pragma once
#include "shvi.hpp"

#include <cstdint>
#include <cstring>

namespace shvi::natives {

struct Vec3 { float x, y, z, w; };
static_assert(sizeof(Vec3) == 16);

namespace detail {
inline void p(const shvi_api* a, std::uint64_t v) { a->native_push64(v); }
inline std::uint64_t pack_xy(const Vec3& v) { return to_slot(v.x) | (to_slot(v.y) << 32); }
template <class R> inline R ret(const std::uint64_t* r) {
    if constexpr (std::is_same_v<R, bool>) return (r[0] & 0xFF) != 0;
    else { R out; std::memcpy(&out, r, sizeof(R)); return out; }
}
}

namespace CLOCK {
inline std::int32_t GET_CLOCK_DAY_OF_MONTH() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_DAY_OF_MONTH"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_DAY_OF_WEEK() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_DAY_OF_WEEK"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_HOURS() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_HOURS"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_MINUTES() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_MINUTES"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_MONTH() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_MONTH"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_SECONDS() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_SECONDS"));
    return ret<std::int32_t>(a->native_call());
}
inline std::int32_t GET_CLOCK_YEAR() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_CLOCK_YEAR"));
    return ret<std::int32_t>(a->native_call());
}
inline void SET_CLOCK_TIME(std::int32_t a0, std::int32_t a1, std::int32_t a2, bool a3) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_CLOCK_TIME"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    p(a, to_slot(a2));
    p(a, to_slot(a3));
    a->native_call();
}
inline std::int32_t VI_GET_CLOCK_EPOCH_SECONDS() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("VI_GET_CLOCK_EPOCH_SECONDS"));
    return ret<std::int32_t>(a->native_call());
}
}

namespace DEBUG {
inline void PRINTBOOL(bool a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PRINTBOOL"));
    p(a, to_slot(a0));
    a->native_call();
}
inline void PRINTFLOAT(float a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PRINTFLOAT"));
    p(a, to_slot(a0));
    a->native_call();
}
inline void PRINTINT(std::int32_t a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PRINTINT"));
    p(a, to_slot(a0));
    a->native_call();
}
inline void PRINTSTRING(std::uint64_t a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PRINTSTRING"));
    p(a, a0);
    a->native_call();
}
inline void PRINTVECTOR(Vec3 a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PRINTVECTOR"));
    p(a, pack_xy(a0)); p(a, to_slot(a0.z));
    a->native_call();
}
}

namespace ENTITY {
inline Vec3 GET_ENTITY_COORDS(shvi_entity_ref a0, bool a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_COORDS"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    return ret<Vec3>(a->native_call());
}
inline std::int32_t GET_ENTITY_HEALTH(shvi_entity_ref a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_HEALTH"));
    p(a, a0.lo); p(a, a0.hi);
    return ret<std::int32_t>(a->native_call());
}
inline float GET_ENTITY_HEIGHT_ABOVE_GROUND(shvi_entity_ref a0, bool a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_HEIGHT_ABOVE_GROUND"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    return ret<float>(a->native_call());
}
inline std::int32_t GET_ENTITY_MAX_HEALTH(shvi_entity_ref a0, bool a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_MAX_HEALTH"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    return ret<std::int32_t>(a->native_call());
}
inline Vec3 GET_ENTITY_ROTATION(shvi_entity_ref a0, std::int32_t a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_ROTATION"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    return ret<Vec3>(a->native_call());
}
inline float GET_ENTITY_UPRIGHT_VALUE(shvi_entity_ref a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_ENTITY_UPRIGHT_VALUE"));
    p(a, a0.lo); p(a, a0.hi);
    return ret<float>(a->native_call());
}
inline Vec3 GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS(shvi_entity_ref a0, Vec3 a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, pack_xy(a1)); p(a, to_slot(a1.z));
    return ret<Vec3>(a->native_call());
}
inline Vec3 GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS(shvi_entity_ref a0, Vec3 a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_OFFSET_FROM_ENTITY_IN_WORLD_COORDS"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, pack_xy(a1)); p(a, to_slot(a1.z));
    return ret<Vec3>(a->native_call());
}
inline void SET_ENTITY_COORDS(shvi_entity_ref a0, Vec3 a1, bool a2, bool a3, bool a4, bool a5, float a6) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_ENTITY_COORDS"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, pack_xy(a1)); p(a, to_slot(a1.z));
    p(a, to_slot(a2));
    p(a, to_slot(a3));
    p(a, to_slot(a4));
    p(a, to_slot(a5));
    p(a, to_slot(a6));
    a->native_call();
}
inline void SET_ENTITY_HEALTH(shvi_entity_ref a0, std::int32_t a1, shvi_entity_ref a2, bool a3, bool a4) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_ENTITY_HEALTH"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    p(a, a2.lo); p(a, a2.hi);
    p(a, to_slot(a3));
    p(a, to_slot(a4));
    a->native_call();
}
inline void SET_ENTITY_INVINCIBLE(shvi_entity_ref a0, bool a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_ENTITY_INVINCIBLE"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    a->native_call();
}
inline Vec3 VI_GET_ENTITY_BONE_POSITION_PACKED(shvi_entity_ref a0, std::int32_t a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("VI_GET_ENTITY_BONE_POSITION_PACKED"));
    p(a, a0.lo); p(a, a0.hi);
    p(a, to_slot(a1));
    return ret<Vec3>(a->native_call());
}
}

namespace GRAPHICS {
inline float _GET_ASPECT_RATIO() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("_GET_ASPECT_RATIO"));
    return ret<float>(a->native_call());
}
}

namespace MISC {
inline float GET_FRAME_TIME() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_FRAME_TIME"));
    return ret<float>(a->native_call());
}
inline std::int32_t GET_GAME_TIMER() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_GAME_TIMER"));
    return ret<std::int32_t>(a->native_call());
}
inline void SET_WEATHER_TYPE(std::uint32_t a0, bool a1, bool a2, bool a3, float a4, bool a5, bool a6) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_WEATHER_TYPE"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    p(a, to_slot(a2));
    p(a, to_slot(a3));
    p(a, to_slot(a4));
    p(a, to_slot(a5));
    p(a, to_slot(a6));
    a->native_call();
}
}

namespace PAD {
inline void DISABLE_CONTROL_ACTION(std::int32_t a0, std::uint32_t a1, bool a2) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("DISABLE_CONTROL_ACTION"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    p(a, to_slot(a2));
    a->native_call();
}
inline void ENABLE_CONTROL_ACTION(std::int32_t a0, std::uint32_t a1, bool a2) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("ENABLE_CONTROL_ACTION"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    p(a, to_slot(a2));
    a->native_call();
}
inline bool IS_CONTROL_JUST_PRESSED(std::int32_t a0, std::uint32_t a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("IS_CONTROL_JUST_PRESSED"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    return ret<bool>(a->native_call());
}
inline bool IS_CONTROL_PRESSED(std::int32_t a0, std::uint32_t a1) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("IS_CONTROL_PRESSED"));
    p(a, to_slot(a0));
    p(a, to_slot(a1));
    return ret<bool>(a->native_call());
}
}

namespace PED {
inline std::int32_t _GET_NUM_FREE_SLOTS_IN_PED_POOL() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("_GET_NUM_FREE_SLOTS_IN_PED_POOL"));
    return ret<std::int32_t>(a->native_call());
}
}

namespace PLAYER {
inline void CLEAR_PLAYER_WANTED_LEVEL(shvi_entity_ref a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("CLEAR_PLAYER_WANTED_LEVEL"));
    p(a, a0.lo); p(a, a0.hi);
    a->native_call();
}
inline std::int32_t GET_PLAYER_WANTED_LEVEL(shvi_entity_ref a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_PLAYER_WANTED_LEVEL"));
    p(a, a0.lo); p(a, a0.hi);
    return ret<std::int32_t>(a->native_call());
}
inline shvi_entity_ref GET_PLAYERS_LAST_VEHICLE() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("GET_PLAYERS_LAST_VEHICLE"));
    return ret<shvi_entity_ref>(a->native_call());
}
inline shvi_entity_ref PLAYER_PED_ID() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("PLAYER_PED_ID"));
    return ret<shvi_entity_ref>(a->native_call());
}
inline void SET_MAX_WANTED_LEVEL(std::int32_t a0) {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("SET_MAX_WANTED_LEVEL"));
    p(a, to_slot(a0));
    a->native_call();
}
inline shvi_entity_ref VI_GET_PLAYERS_LAST_VEHICLE_B() {
    using namespace detail;
    const shvi_api* a = ::shvi::api();
    a->native_init(::shvi::sdk::EngineHash("VI_GET_PLAYERS_LAST_VEHICLE_B"));
    return ret<shvi_entity_ref>(a->native_call());
}
}

}
