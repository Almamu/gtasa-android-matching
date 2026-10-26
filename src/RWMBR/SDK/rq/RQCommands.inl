// The render queue's commands: RQCOMMAND(name, size) for each, in RQCommand's order. size is the bytes a
// command's data takes in the queue, -1 when it varies. The line of each entry is the original's (from the
// DWARF line table).





RQCOMMAND(rqVertexBufferSelect, 4)
RQCOMMAND(rqVertexBufferCreate, 4)
RQCOMMAND(rqVertexBufferUpdate, -1)
RQCOMMAND(rqVertexBufferCPU, -1)
RQCOMMAND(rqVertexBufferDelete, 4)


RQCOMMAND(rqIndexBufferSelect, 4)
RQCOMMAND(rqIndexBufferCreate, 4)
RQCOMMAND(rqIndexBufferUpdate, -1)
RQCOMMAND(rqIndexBufferCPU, -1)
RQCOMMAND(rqIndexBufferDelete, 4)


RQCOMMAND(rqVertexStateCreate, 152)
RQCOMMAND(rqVertexStateApply, 4)
RQCOMMAND(rqVertexStateDelete, 4)


RQCOMMAND(rqSetVertexDescription, 144)

RQCOMMAND(rqDrawIndexed, 12)
RQCOMMAND(rqDrawNonIndexed, 12)

RQCOMMAND(rqBuildShader, 16)
RQCOMMAND(rqSelectShader, -1)
RQCOMMAND(rqDeleteShader, 4)





RQCOMMAND(rqInitTexture, 4)
RQCOMMAND(rqTextureMipMode, 8)
RQCOMMAND(rqTextureWrap, 12)
RQCOMMAND(rqTextureMip, -1)
RQCOMMAND(rqTextureAniso, 8)
RQCOMMAND(rqSelectTexture, 8)
RQCOMMAND(rqDeleteTexture, 4)


RQCOMMAND(rqTargetCreate, 4)
RQCOMMAND(rqTargetSelect, 4)
RQCOMMAND(rqTargetDelete, 4)



RQCOMMAND(rqTargetViewport, 16)
RQCOMMAND(rqTargetClear, 28)
RQCOMMAND(rqTargetScissor, 16)


RQCOMMAND(rqEnableDepthRead, 4)
RQCOMMAND(rqEnableDepthWrite, 4)
RQCOMMAND(rqEnableBlend, 4)
RQCOMMAND(rqBlendFunc, 8)
RQCOMMAND(rqDepthFunc, 4)
RQCOMMAND(rqSetCull, 4)
RQCOMMAND(rqDisableCull, 4)
RQCOMMAND(rqSetAlphaTest, 8)
RQCOMMAND(rqSetZBias, 4)
RQCOMMAND(rqSetWindingOrder, 4)


RQCOMMAND(rqFree, 4)
RQCOMMAND(rqCopy, 12)


RQCOMMAND(rqInit, 0)
RQCOMMAND(rqReadPixels, 20)
RQCOMMAND(rqSwapBuffers, 0)
RQCOMMAND(rqDebugMarker, 0)
RQCOMMAND(rqShutdown, 0)
RQCOMMAND(rqCleanup, 0)
