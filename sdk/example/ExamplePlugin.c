/* Example native plugin for the Broken Oath Mod Loader (see ../dml_plugin.h).
 * Build: cl /nologo /O2 /MD /LD ExamplePlugin.c /I.. /FeExamplePlugin.dll
 *
 * Keeps mana full while the "mana" toggle of its mod.json is on. The loader only enables
 * plugins for an offline hero; IsOfflineHero is checked as well to show how. */
#include <stdio.h>
#include "dml_plugin.h"

static const DmlHost* host;
static float sinceCheck;

static void OnEnable(void) { host->Log("example plugin enabled"); }
static void OnDisable(void) { host->Log("example plugin disabled"); }

static void OnTick(float seconds) {
    float mana, manaCur, max, maxCur;
    sinceCheck += seconds;
    if (sinceCheck < 0.25f) return;
    sinceCheck = 0;
    if (host->apiVersion >= 3 && !host->IsOfflineHero(NULL, 0)) return;
    if (host->GetControl("mana") == 0) return;
    if (host->GetAttribute("Mana", &mana, &manaCur) && host->GetAttribute("MaxMana", &max, &maxCur) && manaCur < maxCur)
        host->SetAttribute("Mana", maxCur, maxCur);
}

static void OnAction(const char* action) {
    if (action && action[0] == 'w') { /* "where" */
        char line[256];
        snprintf(line, sizeof(line), "you are at %s", host->Exec("pos")); /* output: "  x y z" */
        host->Log(line);
    }
}

__declspec(dllexport) int DmlInit(const DmlHost* h, DmlPlugin* plugin) {
    if (!h || h->apiVersion < 1) return 0;
    host = h;
    plugin->apiVersion = DML_API_VERSION;
    plugin->OnEnable = OnEnable;
    plugin->OnDisable = OnDisable;
    plugin->OnTick = OnTick;
    plugin->OnAction = OnAction;
    return 1;
}
