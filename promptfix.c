/*
 * PromptFix: makes the Fusion Fix name the right controller button in True Crime: New York City's prompts.
 *
 * Prompts name a control through the game's function at NAME_FN (console button mask -> name), which the Fusion Fix
 * hooks: while the controller is in use it looks up the action in the current action map and names the controller
 * object in the action's dwObjID. Under Proton those dwObjID fields are not the controller's: the action map holds
 * whatever the last device to build it left there (dwHow is "unmapped"), so every name is off. "Pick Up Weapon"
 * said Back for Y, the map's Back said Y for B, menus said LB for A, lock-on said Shift.
 *
 * The Fusion Fix itself puts each controller action on a button through its semantic, DIBUTTON_ANY(n) with n in the
 * order of the bundled Xidi (A B X Y LB RB Back Start LS RS LT RT), and that is what the game's controls follow. So
 * around each call this sets dwObjID of those actions to button n, the object the Fusion Fix reads its name from,
 * and puts the old values back afterwards.
 *
 * The game reaches NAME_FN only through the jump at THUNK; this plugin points that jump at its own function.
 * Nothing is changed unless the game's bytes are as expected.
 */
#include <windows.h>

#define THUNK        0x4a0090   /* jmp NAME_FN */
#define NAME_FN      0x63ed90   /* const char *__cdecl (int mask) */
#define FORMAT_INDEX 0x75ccc0   /* int: the current action map, 0 on foot, 1 driving, 2 menus */
#define FORMATS      0x84a118   /* DIACTIONFORMATA[3] */
#define FORMAT_SIZE  328        /* sizeof(DIACTIONFORMATA) */
#define ACTION_SIZE  40         /* sizeof(DIACTIONA) */
#define BUTTONS      12         /* Xidi's buttons: A B X Y LB RB Back Start LS RS LT RT */
#define ANY_BUTTON   0xFF004400 /* DIBUTTON_ANY(0) */
#define PSHBUTTON    0x00000004 /* DIDFT_PSHBUTTON */

typedef const char *(__cdecl *NameFn)(int mask);

static const char *__cdecl ButtonName(int mask)
{
    DWORD *objects[64], saved[64];
    int count = 0;
    const int format = *(const int *)FORMAT_INDEX;
    const char *name;

    if (format >= 0 && format < 3) {
        const BYTE *actionFormat = (const BYTE *)FORMATS + FORMAT_SIZE * format;
        const DWORD actions = *(const DWORD *)(actionFormat + 12);
        BYTE *action = *(BYTE *const *)(actionFormat + 16);
        DWORD i;

        for (i = 0; action && i < actions && count < 64; i++, action += ACTION_SIZE) {
            const DWORD semantic = *(const DWORD *)(action + 4);
            if ((semantic & 0xFFFFFF00) != ANY_BUTTON || (semantic & 0xFF) >= BUTTONS)
                continue;
            objects[count] = (DWORD *)(action + 32);
            saved[count] = *objects[count];
            *objects[count] = ((semantic & 0xFF) << 8) | PSHBUTTON;
            count++;
        }
    }
    name = ((NameFn)NAME_FN)(mask);
    while (count--)
        *objects[count] = saved[count];
    return name;
}

static BOOL Expected(void)
{
    /* NAME_FN, after its first instruction (mov eax, [FORMAT_INDEX], which the Fusion Fix may have hooked already) */
    static const BYTE body[] = { 0x8B, 0x54, 0x24, 0x04, 0x8D, 0x0C, 0x80, 0x8D, 0x0C, 0xC8, 0x03, 0xC9, 0x56, 0x57,
        0x03, 0xC9, 0x8B, 0xBC, 0x09 };
    const BYTE *fn = (const BYTE *)NAME_FN, *thunk = (const BYTE *)THUNK;

    if (GetModuleHandleA(NULL) != (HMODULE)0x400000)
        return FALSE;
    if (thunk[0] != 0xE9 || (DWORD)(THUNK + 5 + *(const LONG *)(thunk + 1)) != NAME_FN)
        return FALSE;
    if (!((fn[0] == 0xA1 && *(const DWORD *)(fn + 1) == FORMAT_INDEX) || fn[0] == 0xE9))
        return FALSE;
    return memcmp(fn + 5, body, sizeof body) == 0 && *(const DWORD *)(fn + 5 + sizeof body) == FORMATS + 16;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved)
{
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        BYTE *thunk = (BYTE *)THUNK;
        DWORD old;

        if (!Expected() || !VirtualProtect(thunk, 5, PAGE_EXECUTE_READWRITE, &old)) {
            OutputDebugStringA("PromptFix: the game is not as expected, nothing changed\n");
            return TRUE;
        }
        *(LONG *)(thunk + 1) = (LONG)((DWORD)ButtonName - (THUNK + 5));
        VirtualProtect(thunk, 5, old, &old);
        FlushInstructionCache(GetCurrentProcess(), thunk, 5);
        OutputDebugStringA("PromptFix: patched\n");
    }
    return TRUE;
}
