---
name: ui-ux-design
description: Visual identity, board/piece artwork specification, animation standards, and responsive layout rules for Chess Coach Pro (Windows GDI+ and Web).
---

# UI/UX & Design System — Chess Coach Pro

## 1. Visual Identity & Palette
Chess Coach Pro uses a warm, tactile **3D Tabletop Studio** aesthetic on a deep slate canvas:
- **Canvas & Surfaces**: Window `#0B0F17`, Panel `#131925`, Elevated Card `#1C2434`, Subtle Border `#2C3850`, Brass/Gold Trim `#D4AF60`.
- **Default Board Theme (`Classic Caramel`)**: Light squares `#F3E0BE`, Dark squares `#A26E4B`, Espresso beveled frame `#362216 → #563622`.
- **Alternate Themes**: `Emerald Club`, `Midnight Blue`, `Obsidian Gold` (switchable via `T`).
- **Semantic Accents**:
  - Best Move Arrow: Emerald `#4ADE80`
  - Prediction Step 1 (Your Move): Cyan `#22D3EE`
  - Prediction Step 2 / Threat Radar: Dashed Coral Red `#F87171`
  - Premove Squares: Crimson `#C34C56`
  - Right-Click Annotations: Warm Amber `#F59E0B`

## 2. Piece Artwork & Unicode Compliance
- **Primary Style (`Classic Vector`)**: Bold, chunky, glossy silhouettes with thick dark charcoal outlines (`7.6%` of square width), warm ivory (`#F8F6EE → #CEC8B8`) vs. deep slate-black (`#444A56 → #1A1D24`), and crisp top-left specular highlights.
  - Pawn: rounded teardrop head, subtle neck collar, wide skirt.
  - Rook: 3-battlement castle tower.
  - Knight: left-facing curved horse with pointed ear and round eye.
  - Bishop: notched-mitre dome with top finial ball.
  - Queen: 3-pointed crown with 3 round pearls.
  - King: 2-lobe crown topped with thick blocky cross.
- **Unicode Mode**: Must strictly map to **Unicode 18.0 `U+2654`–`U+265F`** (`♔♕♖♗♘♙♚♛♜♝♞♟`) and use standard `U+2600–U+26FF` symbols (`★`, `⚔`, `⚠`, `⚡`, `⚐`) for UI cues.

## 3. Motion & Rendering Standards
- **Zero Flicker (Win32)**: Always create the main window with `WS_CLIPCHILDREN`, render into a **persistent cached backbuffer**, and double-buffer custom `WM_DRAWITEM` buttons.
- **Purposeful, Fast Motion**:
  - Piece glides: `140–185ms` with `easeOutQuint` + subtle arc-lift and expanding soft shadow.
  - Castling: animate **both** King and Rook simultaneously.
  - Eval bar: smooth exponential interpolation (never abrupt snapping).
  - Grade badges: `220ms` `easeOutBack` spring pop-in on the destination square.
- **Respect Responsiveness**: Never add heavy blur/glow filters that drop frames below 60fps on laptops or mobile browsers.

## 4. Responsive & Accessibility Rules
- **Desktop**: Side-by-side layout (Eval Bar + Profile Bars + 3D Board on left; Coaching Dashboard on right).
- **Tablet & Mobile (Phase 1 priority)**: Intentionally redesigned vertical stack — full-width square board first, compact top/bottom player & clock bars, touch-friendly controls (`>= 44px` tap targets), and collapsible coaching/history tabs rather than shrinking desktop panels.
- **Keyboard Shortcuts**: `H` Predict, `T` Theme, `F` Flip, `M` Mute, `Ctrl+Z` Undo, `Left/Right/Home/End` Move Review.
