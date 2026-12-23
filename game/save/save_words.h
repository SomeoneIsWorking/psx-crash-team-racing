#pragma once

class Core;

namespace ctr::save {

// The game's card messages in words about saves (docs/plans/0052), written over its own strings once the language file
// is in memory: a run of neighbouring strings takes the new ones in the same bytes and its table entries follow them.
// The checking, formatting and loading messages, over in a few frames, name no string and so show nothing.
void rewordCardMessages(Core &core);

} // namespace ctr::save
