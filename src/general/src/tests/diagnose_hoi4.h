#pragma once
#include "hoi4_body_contracts.h"
#include "mp_guard.h"

// Diagnostic only: no cache, no contract regeneration, no live module.
static int DiagnoseHoi4Image(const char* path, bool include_layout, bool player=false) {
    std::vector<uint8_t> image;
    if (!MapPeImageOffline(path, image)) {
        puts("ERROR\timage-unreadable");
        return 2;
    }
    const auto base = reinterpret_cast<uintptr_t>(image.data());
    sig_engine::PeView pe;
    if (!pe.InitFromMappedImage(base, false)) {
        puts("ERROR\timage-incomplete");
        return 2;
    }
    hoi4_sigs::ResolvedSigs s{};
    // Resolve without automatic sleeping: report every failing entry, even after
    // the runtime's compact list of names would have been truncated.
    const bool core = hoi4_sigs::ResolveHoi4Sigs(base, false, nullptr, s, 0u);
    if (s.override_active || s.override_hash) {
        puts("ERROR\toverride-active");
        return 2;
    }
    printf("IMAGE\t%08X\t%08X\t%u\n", pe.timestamp, pe.size_of_image, unsigned(core));
    // A location can stay the same while a field consumed by the engine moves.
    // Reuse the resolver's AuditCoreStructOffsets result, never infer it from entry RVAs.
    const bool layout_ok = s.struct_layout_ok && s.struct_offsets_resolved == 6;
    if (include_layout) {
        printf("LAYOUT1\t%u\t%u\t%X\t%X\t%X\t%X\t%X\t%X\n",
               unsigned(layout_ok), s.struct_offsets_resolved,
               s.off_task_impl, s.off_task_state, s.off_worker_priority,
               s.off_present_vsync, s.off_gs_tag_to_idx, s.off_gs_countries);
    }
    bool mp_ok=true;
    if (player) {
        const auto b=heaf::mp::inspect(base,s);
        mp_ok=b.slot!=nullptr;
        printf("MPGUARD2\t%s\t%08X\t%08X\t%X\n",b.reason,s.rva_gamestate_ptr,
               s.rva_hourly_tick,heaf::mp::countOffset);
    }
    unsigned failed = 0, unknown = 0, slots = 0;
    auto entry = [&](const char* name, uint32_t rva, unsigned len,
                     const sig_engine::BodyContractEntry* spec) {
        const char* state = "located";
        if (!rva || len < 5 || !pe.IsTextRva(rva, len)) {
            state = rva ? "length" : "unresolved";
            ++failed;
        } else if (spec) {
            if (!sig_engine::VerifyBodyContract(pe, rva, *spec,
                                                sig_engine::BodyContractMode::kStructDispSafe)) {
                state = "mismatch";
                ++failed;
            } else state = "verified";
        } else ++unknown;
        printf("ENTRY\t%s\t%s\t%08X\t%u\n", name, state, rva, len);
    };
#define DIAG_BOUNDARY(k) entry(#k, s.rva_##k, s.near_##k, nullptr)
    DIAG_BOUNDARY(hourly_tick);
    DIAG_BOUNDARY(task_wait);
    DIAG_BOUNDARY(task_init);
    DIAG_BOUNDARY(worker_entry);
    DIAG_BOUNDARY(swapchain_present);
#undef DIAG_BOUNDARY
#define DIAG_SLOT(name, rf, nf, d1, d2, b1, b2) do { \
    const sig_engine::BodyContractEntry contract{name, 0u, d1, d2, b1, b2}; \
    entry(name, s.rf, s.nf, ((d1) || (b1)) ? &contract : nullptr); \
    ++slots; \
} while (false);
    HOI4_BODY_CONTRACT_SLOTS(DIAG_SLOT)
#undef DIAG_SLOT
    printf("END\t%u\t%u\t%u\n", slots, failed, unknown);
    return (!core || !mp_ok || failed || (include_layout && !layout_ok)) ? 3 : 0;
}
