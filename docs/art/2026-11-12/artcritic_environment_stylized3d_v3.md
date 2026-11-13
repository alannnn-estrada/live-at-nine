# Artcritic: Stylized 3D Environment v3

Reviewed `exp_environment_stylized3d_v3.png` as a direction concept, not a UE screenshot. The user reference asks for more accomplished caricatured 3D detail and somewhat more realism, without fabric/plush cues.

| Criterion | Score |
|---|---:|
| Style coherence | 4 |
| Focal point | 4 |
| Palette | 3 |
| Materials / lighting | 4 |
| Composition | 4 |
| Readability | 4 |
| Average | 3.83 |

**Verdict:** direction pass; fix first for current `ART.md` compliance. Claude agrees this is closer to the user's reference: richer, caricatured 3D construction with differentiated materials and no cloth/plush feel. It reads as a polished diorama, though, and is not yet a production target.

## Required changes before an in-engine target

- Keep the existing locked palette. V3's beige plaza, lavender background, olive foliage and amber lights are not approved palette changes. Retint to the ART colors: mint ground steps, controlled coral/pink accents, cream key light, periwinkle fill and glow yellow only for lights.
- Restore the ink outline (`#1B1F3B`) at a restrained weight; retain the existing world camera, not the concept's plinth composition.
- Reduce details that threaten the iGPU budget: replace interior furniture with one emissive card, reduce vines to a few chunky cards, remove fine pipe runs and thin rails, simplify the tower lattice.
- Budget <=6 local lights. Use emissive/bloom for most small lamps; reserve a few real point lights for the focal area.
- Keep surfaces material-specific with modest detail: stone, painted metal, glass, asphalt and vegetation. Avoid baked AO in albedo and photo textures. Any suggested numeric material values require real UE inspection and measurement.

## Next prototype gate

After the editor recovery and error dialog are cleared and memory allows, prototype one bounded slice: a representative newsroom facade, adjacent plaza/sidewalk and the tower. Reuse existing assets where possible and use reversible material instances/light changes. Capture at the existing gameplay camera and 1280x720; check readability, palette, outline weight, light/draw-call budget, and >=30 fps before extending to the rest of the city. Keep `develop` unchanged until that review passes.

No project assets were changed by this review.
