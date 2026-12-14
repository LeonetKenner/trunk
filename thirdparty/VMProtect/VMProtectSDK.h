#pragma once

#define VMProtectBegin(x) ((void)0)
#define VMProtectBeginVirtualization(x) ((void)0)
#define VMProtectBeginMutation(x) ((void)0)
#define VMProtectBeginUltra(x) ((void)0)
#define VMProtectEnd() ((void)0)
#define VMProtectIsDebuggerPresent(x) (false)
#define VMProtectIsVirtualMachinePresent() (false)
#define VMProtectIsProtected() (false)
#define VMProtectIsValidImageCRC() (true)
