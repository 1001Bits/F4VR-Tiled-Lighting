#include "PCH.h"
#include "TiledLighting.h"

namespace TiledLightingF4VR
{
    static bool patchByte(std::uintptr_t base, std::uintptr_t offset,
                          std::uint8_t oldVal, std::uint8_t newVal, const char* label)
    {
        auto* addr = reinterpret_cast<std::uint8_t*>(base + offset);
        if (*addr == newVal) {
            logger::info("  {} already patched (0x{:02X})", label, newVal);
            return true;
        }
        if (*addr != oldVal) {
            logger::warn("  {} unexpected byte at RVA 0x{:X}: 0x{:02X} (expected 0x{:02X})",
                label, offset, *addr, oldVal);
            return false;
        }
        DWORD oldProtect;
        if (!VirtualProtect(addr, 1, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            logger::error("  {} VirtualProtect failed", label);
            return false;
        }
        *addr = newVal;
        VirtualProtect(addr, 1, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), addr, 1);
        logger::info("  {} patched: 0x{:02X} -> 0x{:02X}", label, oldVal, newVal);
        return true;
    }

    static bool patchBytes(std::uintptr_t base, std::uintptr_t offset,
                           const std::uint8_t* oldVals, std::size_t count,
                           std::uint8_t newVal, const char* label)
    {
        auto* addr = reinterpret_cast<std::uint8_t*>(base + offset);

        // Check if already patched
        bool alreadyPatched = true;
        for (std::size_t i = 0; i < count; i++) {
            if (addr[i] != newVal) { alreadyPatched = false; break; }
        }
        if (alreadyPatched) {
            logger::info("  {} already patched ({} bytes)", label, count);
            return true;
        }

        // Verify old bytes
        for (std::size_t i = 0; i < count; i++) {
            if (addr[i] != oldVals[i]) {
                logger::warn("  {} unexpected byte at RVA 0x{:X}+{}: 0x{:02X} (expected 0x{:02X})",
                    label, offset, i, addr[i], oldVals[i]);
                return false;
            }
        }

        DWORD oldProtect;
        if (!VirtualProtect(addr, count, PAGE_EXECUTE_READWRITE, &oldProtect)) {
            logger::error("  {} VirtualProtect failed", label);
            return false;
        }
        for (std::size_t i = 0; i < count; i++) {
            addr[i] = newVal;
        }
        VirtualProtect(addr, count, oldProtect, &oldProtect);
        FlushInstructionCache(GetCurrentProcess(), addr, count);
        logger::info("  {} patched: {} bytes -> NOP", label, count);
        return true;
    }

    bool TiledLightingFix::ApplyEarlyPatches()
    {
        auto base = REL::Module::get().base();
        int applied = 0;
        int total = 5;

        logger::info("Applying early binary patches (before shader init)...");

        // 1. InitSDM: tile dimension calculation gate
        logger::info("Patch 1/5: InitSDM tile dimension gate (JZ -> NOP NOP)...");
        if (patchByte(base, InitSDM_JZ1_Offset, InitSDM_JZ1_Old1, NOP, "InitSDM JZ1 byte1") &&
            patchByte(base, InitSDM_JZ1_Offset + 1, InitSDM_JZ1_Old2, NOP, "InitSDM JZ1 byte2"))
            applied++;

        // 2. InitSDM: structured buffer creation gate (6-byte near JZ)
        logger::info("Patch 2/5: InitSDM buffer creation gate (JZ near -> 6x NOP)...");
        if (patchBytes(base, InitSDM_JZ2_Offset, InitSDM_JZ2_Old, 6, NOP, "InitSDM JZ2"))
            applied++;

        // 3. Render target creation: VR tiled lighting targets 0x6c/0x6d
        logger::info("Patch 3/5: Render targets 0x6c/0x6d gate (JZ -> NOP NOP)...");
        if (patchByte(base, RenderTargets_JZ1_Offset, RenderTargets_JZ1_Old1, NOP, "RT JZ1 byte1") &&
            patchByte(base, RenderTargets_JZ1_Offset + 1, RenderTargets_JZ1_Old2, NOP, "RT JZ1 byte2"))
            applied++;

        // 4. Render target creation: tiled lighting targets 0x26/0x27
        logger::info("Patch 4/5: Render targets 0x26/0x27 gate (JZ -> NOP NOP)...");
        if (patchByte(base, RenderTargets_JZ2_Offset, RenderTargets_JZ2_Old1, NOP, "RT JZ2 byte1") &&
            patchByte(base, RenderTargets_JZ2_Offset + 1, RenderTargets_JZ2_Old2, NOP, "RT JZ2 byte2"))
            applied++;

        // 5. Render dispatch: VR mode skip
        logger::info("Patch 5/5: Render dispatch VR gate (JNZ -> NOP NOP)...");
        if (patchByte(base, Dispatch_JNZ_Offset, Dispatch_JNZ_Old1, NOP, "Dispatch JNZ byte1") &&
            patchByte(base, Dispatch_JNZ_Offset + 1, Dispatch_JNZ_Old2, NOP, "Dispatch JNZ byte2"))
            applied++;

        if (applied == total) {
            logger::info("Tiled deferred lighting: {}/{} binary patches applied successfully", applied, total);
            return true;
        }
        logger::warn("Tiled deferred lighting: only {}/{} binary patches applied", applied, total);
        return false;
    }

    bool TiledLightingFix::ApplyGamePatches()
    {
        logger::info("Applying game-loaded patches...");

        // Force the INI setting to TRUE as a safety net
        auto* setting = RE::GetINISetting("bComputeShaderDeferredTiledLighting:Display");
        if (setting) {
            logger::info("  bComputeShaderDeferredTiledLighting = {} (current)", setting->GetInt());
            setting->SetInt(1);
            logger::info("  bComputeShaderDeferredTiledLighting -> TRUE");
        } else {
            logger::warn("  bComputeShaderDeferredTiledLighting not found");
        }

        logger::info("TiledLightingF4VR initialization complete");
        return true;
    }

} // namespace TiledLightingF4VR
