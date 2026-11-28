#pragma once
#include <string>
// Developer command channel used for automated testing from outside the game.
// Write commands (one per line) to BOMod_cmd.txt next to the DLL; they run on
// the game thread and the results are appended to BOMod_out.txt.
//
//   find <Class> [max]                 live instances of a class
//   props <target> [filter]            properties with values
//   get <target> <prop> / set <target> <prop> <value>
//   sig <target|Class> <Function>      parameters of a function
//   call <target> <Function> [p=v ...] call a function (ProcessEvent), prints out/return values
//   callall <Class> <Function> [p=v]   call on every live instance
//   attrs [filter] / setattr <name> <value>
//   pos / tp <x> <y> <z> / exec <console command> / wait <ms> / echo <text>
//   names <text> / dump <package>      FName search / reflection dump to BOMod_dump.txt
//   mods / modon <id> <0|1> / modtrust <id> <0|1> / modset / modpress / modreload
//   panelinfo / paneloffset <x> <y> / snapshot <tab>   (offscreen panel image)
//   anything else is offered to the enabled plugins (e.g. "plus ...")
// Commands that change the game (set, setattr, call, callall, tp, exec, modset, modpress)
// only run for an offline hero.
//
// Targets: pawn pc ps world engine gi attrset | cdo:<Class> | first:<Class> | idx:<n> | near:<Class>
namespace dev {

void PollCommandFile();  // worker thread
void RunPending();       // game thread
// Runs one command line right now (game thread) and returns its output. Used by the
// mod loader for "command" actions and by the in-panel developer console.
std::string Exec(const std::string& line);
// Resolves a target the same way the commands do (pawn, pc, cdo:Class, first:Class, idx:N, a.b.c paths).
void* ResolveTarget(const std::string& target);

}  // namespace dev
