#include "invoker.h"

#include "log.h"

#include <windows.h>

namespace shvi {
namespace {

struct FaultInfo { unsigned long code = 0; void* at = nullptr; unsigned long long touched = 0; };
int KeepFault(EXCEPTION_POINTERS* e, FaultInfo* f) {
    const EXCEPTION_RECORD* r = e->ExceptionRecord;
    f->code = r->ExceptionCode, f->at = r->ExceptionAddress;
    f->touched = r->NumberParameters >= 2 ? r->ExceptionInformation[1] : 0;
    return EXCEPTION_EXECUTE_HANDLER;
}
bool CallTargetSeh(const NativeTarget* t, rage::NativeCallContext* ctx, rage::VectorFixupFn fix, FaultInfo* info) {
    __try {
        if (t->handler) {
            t->handler(ctx);
            fix(ctx);
        } else {
            t->thunk(t->fn, ctx);
        }
        return true;
    } __except (KeepFault(GetExceptionInformation(), info)) {
        return false;
    }
}

}

NativeTarget Invoker::Lookup(std::uint64_t hash) {
    if (auto it = cache_.find(hash); it != cache_.end()) return it->second;
    NativeTarget h = resolver_ ? resolver_(hash) : NativeTarget{};
    cache_.emplace(hash, h);
    if (!h.Valid()) SHVI_LOG("invoker: native 0x%016llX is not registered in this build", hash);
    return h;
}

void Invoker::Begin(std::uint64_t hash) {
    requestedHash_ = hash;
    hash_ = crossmap_ ? crossmap_->Map(hash) : hash;
    ctx_ = {};
    ctx_.ret = ret_;
    ctx_.args = args_;
    std::memset(ret_, 0, sizeof(ret_));
    std::memset(args_, 0, sizeof(args_));
}

void Invoker::Push64(std::uint64_t v) {
    if (ctx_.argCount < kMaxArgs) args_[ctx_.argCount++] = v;
}

std::uint64_t* Invoker::CallImpl(bool gated) {
    lastFailed_ = true;
    if (gated && gate_ && !gate_()) return ret_;
    if (gated && denylist_ && (denylist_->Contains(hash_) || denylist_->Contains(requestedHash_))) {
        ++denied_;
        return ret_;
    }
    NativeTarget t = Lookup(hash_);
    if (!t.Valid()) {
        ++unresolved_;
        return ret_;
    }


    const int depth = lockDepth_ ? lockDepth_() : 0;
    FaultInfo info;
    if (!CallTargetSeh(&t, &ctx_, fixup_, &info)) {
        const int freed = lockRelease_ ? lockRelease_(depth) : 0;
        ++faults_;
        std::memset(ret_, 0, sizeof(ret_));
        SHVI_LOG("invoker: native 0x%016llX faulted (bad arguments?)", hash_);
        SHVI_LOG("invoker: fault %08lX at %p touching %llX; main lock was held %d deep, gave back %d", info.code, info.at, info.touched, depth, freed);
        return ret_;
    }
    lastFailed_ = false;
    return ret_;
}

}
