#include "synth_pe.h"

#include "pe_layout.h"

#include <cstring>

namespace shvi::nativedb::test {

namespace {

constexpr std::uint32_t kText = 0x1000, kTextSize = 0x2040;
constexpr std::uint32_t kRdata = 0x4000, kPdata = 0x5000, kData = 0x6000;
constexpr std::uint32_t kIndirectSlot = 0x4800;
constexpr std::uint64_t kId0 = 0x5A00000000000000ull;

struct Rf { std::uint32_t begin, end, unwind; };

struct Asm {
    std::vector<std::uint8_t>& t;
    std::uint32_t pc = kText;

    void Org(std::uint32_t rva) { pc = rva; }
    void B(std::initializer_list<std::uint8_t> bytes) {
        for (auto x : bytes) t[pc++ - kText] = x;
    }
    void D32(std::uint32_t v) { std::memcpy(&t[pc - kText], &v, 4); pc += 4; }
    void D64(std::uint64_t v) { std::memcpy(&t[pc - kText], &v, 8); pc += 8; }
    void Rel32To(std::uint32_t target) { D32(target - (pc + 4)); }

    void Call(std::uint32_t target) { B({0xE8}); Rel32To(target); }
    void Jmp(std::uint32_t target) { B({0xE9}); Rel32To(target); }
    void CallRipMem(std::uint32_t slot) { B({0xFF, 0x15}); Rel32To(slot); }
    void LeaRsiRip(std::uint32_t x) { B({0x48, 0x8D, 0x35}); Rel32To(x); }
    void LeaRcxRip(std::uint32_t x) { B({0x48, 0x8D, 0x0D}); Rel32To(x); }
    void MovRcxRsi() { B({0x48, 0x8B, 0xCE}); }
    void CmpArgc() { B({0x83, 0x79, 0x10, 0x00}); }
    std::uint32_t Js8() { B({0x78, 0x00}); return pc - 1; }
    void Patch8(std::uint32_t at, std::uint32_t target) {
        t[at - kText] = static_cast<std::uint8_t>(static_cast<std::int8_t>(target - (at + 1)));
    }
    void Js32(std::uint32_t target) { B({0x0F, 0x88}); Rel32To(target); }
    void ColdId(std::uint64_t id) {
        B({0x48, 0x8B, 0x01});
        B({0x48, 0xBA});
        D64(id);
        B({0x48, 0x89, 0x10});
    }
};

struct Built {
    std::vector<std::uint8_t> file;
    std::vector<Rf> pdata;
};

Built Build() {
    std::vector<std::uint8_t> text(kTextSize, 0xCC);
    std::vector<std::uint8_t> rdata(0x810, 0);
    Asm a{text};
    std::vector<Rf> pd;
    std::uint32_t unwindNext = kRdata;
    auto plainUnwind = [&] {
        std::uint32_t u = unwindNext;
        rdata[u - kRdata] = 0x01;
        unwindNext += 0x10;
        return u;
    };

    a.Org(kSynthAcquire); a.B({0xC3});
    pd.push_back({kSynthAcquire, kSynthAcquire + 1, plainUnwind()});
    a.Org(kSynthRelease); a.B({0xC3});
    a.Org(kSynthC1); a.B({0xC3});
    a.Org(kSynthC2); a.B({0xC3});

    {
        a.Org(0x1100);
        a.B({0x56});
        a.B({0x48, 0x83, 0xEC, 0x20});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.LeaRsiRip(kSynthLockGlobal);
        a.MovRcxRsi();
        a.Call(kSynthAcquire);
        a.Call(kSynthC1);
        a.MovRcxRsi();
        std::uint32_t epi = a.pc;
        a.B({0x48, 0x83, 0xC4, 0x20});
        a.B({0x5E});
        a.Jmp(kSynthRelease);
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 1);
        a.Jmp(epi);
        pd.push_back({0x1100, a.pc, plainUnwind()});
    }

    std::uint32_t h2Unwind = plainUnwind();
    {
        a.Org(0x1200);
        a.B({0x56});
        a.B({0x48, 0x83, 0xEC, 0x20});
        a.CmpArgc();
        a.Js32(0x3000);
        a.LeaRsiRip(kSynthLockGlobal);
        a.MovRcxRsi();
        a.Call(kSynthAcquire);
        a.Call(kSynthC1);
        a.Call(kSynthC2);
        a.MovRcxRsi();
        std::uint32_t epi = a.pc;
        a.B({0x48, 0x83, 0xC4, 0x20});
        a.B({0x5E});
        a.Jmp(kSynthRelease);
        Rf primary{0x1200, a.pc, h2Unwind};
        pd.push_back(primary);

        a.Org(0x3000);
        a.ColdId(kId0 + 2);
        a.Jmp(epi);
        std::uint32_t cu = unwindNext;
        unwindNext += 0x10;
        rdata[cu - kRdata] = 0x01 | (0x4 << 3);
        std::memcpy(&rdata[cu - kRdata + 4], &primary, 12);
        pd.push_back({0x3000, a.pc, cu});
    }

    {
        a.Org(0x1300);
        a.B({0x48, 0x8B, 0xC1});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.B({0x33, 0xC0});
        a.B({0xC3});
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 3);
        a.B({0xC3});
    }

    {
        a.Org(0x1400);
        a.B({0x53});
        a.B({0x41, 0x54});
        a.B({0x41, 0x55});
        a.B({0x41, 0x56});
        a.B({0x41, 0x57});
        a.B({0x48, 0x81, 0xEC, 0x00, 0x01, 0x00, 0x00});
        a.B({0x48, 0x8B, 0xD9});
        a.B({0x4C, 0x8B, 0xE2});
        a.B({0x4D, 0x8B, 0xE8});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.LeaRcxRip(kSynthLockGlobal);
        a.Call(kSynthAcquire);
        a.Call(kSynthC1);
        a.LeaRcxRip(kSynthLockGlobal);
        std::uint32_t epi = a.pc;
        a.B({0x48, 0x81, 0xC4, 0x00, 0x01, 0x00, 0x00});
        a.B({0x41, 0x5F, 0x41, 0x5E, 0x41, 0x5D, 0x41, 0x5C, 0x5B});
        a.Jmp(kSynthRelease);
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 4);
        a.Jmp(epi);
        pd.push_back({0x1400, a.pc, plainUnwind()});
    }

    {
        a.Org(0x1500);
        a.B({0x56});
        a.B({0x48, 0x83, 0xEC, 0x20});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.LeaRsiRip(kSynthLockGlobal);
        a.MovRcxRsi();
        a.Call(kSynthAcquire);
        a.CallRipMem(kIndirectSlot);
        a.MovRcxRsi();
        std::uint32_t epi = a.pc;
        a.B({0x48, 0x83, 0xC4, 0x20});
        a.B({0x5E});
        a.Jmp(kSynthRelease);
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 5);
        a.Jmp(epi);
        pd.push_back({0x1500, a.pc, plainUnwind()});
    }

    {
        a.Org(0x1600);
        a.B({0x56});
        a.B({0x48, 0x83, 0xEC, 0x20});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.LeaRsiRip(kSynthLockGlobal);
        a.MovRcxRsi();
        a.Call(kSynthAcquire);
        a.Call(kSynthC1);
        a.MovRcxRsi();
        a.Call(kSynthRelease);
        std::uint32_t epi = a.pc;
        a.B({0x48, 0x83, 0xC4, 0x20});
        a.B({0x5E});
        a.Jmp(kSynthC2);
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 6);
        a.Jmp(epi);
        pd.push_back({0x1600, a.pc, plainUnwind()});
    }

    {
        a.Org(0x1700);
        a.B({0x48, 0xB8, 0, 0, 0, 0, 0, 0});
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        a.B({0x33, 0xC0});
        a.B({0xC3});
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 7);
        a.B({0xC3});
    }

    {
        a.Org(kSynthC3); a.B({0xC3});
        a.Org(0x1800);
        a.CmpArgc();
        std::uint32_t js = a.Js8();
        std::uint32_t body = a.pc;
        a.B({0x48, 0x8B, 0x01});
        a.Jmp(kSynthC3);
        a.Patch8(js, a.pc);
        a.ColdId(kId0 + 8);
        a.Jmp(body);
    }

    std::vector<std::uint8_t> pdata;
    std::vector<Rf> sorted = pd;
    for (std::size_t i = 1; i < sorted.size(); ++i)
        for (std::size_t j = i; j > 0 && sorted[j].begin < sorted[j - 1].begin; --j) std::swap(sorted[j], sorted[j - 1]);
    pdata.resize(sorted.size() * 12);
    std::memcpy(pdata.data(), sorted.data(), pdata.size());

    PeLayout L;
    L.timeDateStamp = kSynthTimeDateStamp;
    L.sections.push_back({".text", kText, text, kRX});
    L.sections.push_back({".rdata", kRdata, rdata, kR});
    L.sections.push_back({".pdata", kPdata, pdata, kR});
    L.sections.push_back({".data", kData, std::vector<std::uint8_t>(0x10, 0), kRW});
    L.pdataRva = kPdata;
    L.pdataSize = static_cast<std::uint32_t>(pdata.size());
    return {LayoutPe(L), sorted};
}

const Built& Cached() {
    static const Built b = Build();
    return b;
}

}

std::vector<std::uint8_t> BuildSynthPe() { return Build().file; }

const std::vector<SynthExpect>& SynthExpected() {
    static const std::vector<SynthExpect> e = {
        {0x1100, kId0 + 1, true, {kSynthC1}, ""},
        {0x1200, kId0 + 2, true, {kSynthC1, kSynthC2}, ""},
        {0x1300, kId0 + 3, false, {}, "L"},
        {0x1400, kId0 + 4, true, {kSynthC1}, "M"},
        {0x1500, kId0 + 5, true, {std::nullopt}, ""},
        {0x1600, kId0 + 6, true, {kSynthC1, kSynthC2}, "T"},
        {0x1708, kId0 + 7, false, {}, "LS"},
        {0x1800, kId0 + 8, false, {kSynthC3}, "LT"},
    };
    return e;
}

std::uint32_t SynthSizeOf(std::uint32_t rva) {
    for (const auto& f : Cached().pdata)
        if (f.begin == rva) return f.end - f.begin;
    return 0;
}

}
