#pragma once

// The EA script commands deliberately expose an opaque ScriptableGameObj.
// These operations need Combat's object list or the current animation.
// Keep them out of the fixed ScriptCommands ABI.
class ScriptableGameObj;
namespace RenegadeScene {
int Nearest(ScriptableGameObj *owner, const char *preset);
float Frame(ScriptableGameObj *obj);
void Stop(ScriptableGameObj *obj);
void Message(const char *text, int team, int red, int green, int blue);
}
