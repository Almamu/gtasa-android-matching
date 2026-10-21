**Symptom:** a loop over a pool reloads the pool's pointer (`ldr r0, [r8]`) every iteration and reads size and flags with
one `ldrd`, while the original loads the pool once before the loop (`ldr r6, [r0]`) and reads the size and the flags
array separately.

**Try:** take the pool into a local before the loop (`CPedPool &PedPool = CPools::GetPedPool();`) and use it in the
loop, instead of calling `CPools::GetPedPool()` in it. `CPedToPlayerConversations::Update`'s search for a random ped.
