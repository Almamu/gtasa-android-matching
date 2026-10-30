# Float constant from a constant product

Family: 4.6

**Symptom:** a literal pool constant is one unit in the last place away from a round value (`0x3d23d70b` next to
`0.04f`'s `0x3d23d70a`, `0x2edbe6fe` next to `1e-10f`'s `0x2edbe6ff`).

**Try:** a product of two constants folded at compile time: `0.2f * 0.2f`, `0.1f * 0.1f`, `0.001f * 0.001f`
(`CCamera::CameraColDetAndReact` and its neighbours), `0.00001f * 0.00001f` (`CCamera::CopyCameraMatrixToRWCam`'s
squared clamps). Typically a squared distance compared with `MagnitudeSqr()`.
