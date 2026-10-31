# A local "the DWARF doesn't have" in a function that's inlined

Family: 4.11

**Symptom:** a draft only matches with a local (a raster, a matrix pointer, a sequence) that an issue or a FAKEMATCH
comment says the DWARF doesn't list, so the value is read early or kept in a register for no visible reason.

**Try:** look again with `tools/locals.py` on the *caller*: when the function is inlined (a `static` helper, an
in-class method), its locals are in the abstract origin and print as `[abstract only]` under the caller's
`inlined` line, with their declaration lines; older tools and a look at the out-of-line copy miss them. Three
FAKEMATCHes were such locals: `openglMatFXApplyEnvMapES2` (inlined into `openglMatFXEnvMapRenderMP`) has
`envMapTexture` (line 776) and `envMapRaster` (778), the raster read on line 784 before `GetMobileEffectSetting()`
(#503); `CameraBuildPerspViewMatrix` and `CameraBuildParallelViewMatrix` (inlined into `CameraSync`) have
`viewMatrix` after `scale`, `vVector` and `const RwMatrix *cameraLTM` (#480). In a function that isn't inlined, read
the whole listing too: `ComputeDraggedOutCarResponse` has a `pSeq` in each of three blocks (1251, 1285, 1327) and a
`pSequence` at 1396 (#631), where the issue had seen only the first two.
