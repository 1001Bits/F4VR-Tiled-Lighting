#pragma once

// ============================================================================
// VR Tiled Deferred Lighting Fix
// ============================================================================
// Fallout 4 VR disables the DFTiledLighting compute shader, limiting VR to
// forward rendering with max 4 shadow-casting lights per object.
//
// This fix removes five VR gates across three functions:
//
// 1. BSDFTiledLighting::InitSDM (RVA 0x2889a80) — shader/buffer init
//    - JZ at 0x2889acf: skips tile dimension calculation
//    - JZ at 0x2889b62: skips structured buffer creation (causes crash!)
//
// 2. Render target creation function (RVA 0x28a4a60)
//    - JZ at 0x28a5a86: skips VR tiled lighting render targets 0x6c/0x6d
//    - JZ at 0x28a5bcc: skips tiled lighting render targets 0x26/0x27
//
// 3. Light gathering + dispatch (RVA 0x27ee2f0)
//    - JNZ at 0x27ee5cc: skips tiled lighting dispatch in VR mode
// ============================================================================

namespace TiledLightingF4VR
{
    namespace TiledLightingFix
    {
        constexpr std::uint8_t NOP = 0x90;

        // --- InitSDM: tile dimension gate ---
        // JZ +0x2B (short jump, 2 bytes)
        constexpr std::uintptr_t InitSDM_JZ1_Offset = 0x2889acf;
        constexpr std::uint8_t InitSDM_JZ1_Old1 = 0x74;
        constexpr std::uint8_t InitSDM_JZ1_Old2 = 0x2B;

        // --- InitSDM: structured buffer creation gate ---
        // JZ near (6 bytes: 0F 84 FA 00 00 00)
        constexpr std::uintptr_t InitSDM_JZ2_Offset = 0x2889b62;
        constexpr std::uint8_t InitSDM_JZ2_Old[6] = { 0x0F, 0x84, 0xFA, 0x00, 0x00, 0x00 };

        // --- Render target creation: VR tiled lighting targets 0x6c/0x6d ---
        // JZ +0x3A (short jump, 2 bytes)
        constexpr std::uintptr_t RenderTargets_JZ1_Offset = 0x28a5a86;
        constexpr std::uint8_t RenderTargets_JZ1_Old1 = 0x74;
        constexpr std::uint8_t RenderTargets_JZ1_Old2 = 0x3A;

        // --- Render target creation: tiled lighting targets 0x26/0x27 ---
        // JZ +0x3A (short jump, 2 bytes)
        constexpr std::uintptr_t RenderTargets_JZ2_Offset = 0x28a5bcc;
        constexpr std::uint8_t RenderTargets_JZ2_Old1 = 0x74;
        constexpr std::uint8_t RenderTargets_JZ2_Old2 = 0x3A;

        // --- Render dispatch: VR mode skip ---
        // JNZ +0x16 (short jump, 2 bytes)
        constexpr std::uintptr_t Dispatch_JNZ_Offset = 0x27ee5cc;
        constexpr std::uint8_t Dispatch_JNZ_Old1 = 0x75;
        constexpr std::uint8_t Dispatch_JNZ_Old2 = 0x16;

        // Apply binary patches early (before ShaderSystemInit)
        // Must be called from onModLoaded
        bool ApplyEarlyPatches();

        // Apply INI setting override (after game is loaded)
        // Must be called from onGameLoaded
        bool ApplyGamePatches();
    }
}
