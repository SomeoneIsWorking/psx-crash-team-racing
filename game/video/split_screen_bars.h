#pragma once

class Core;

namespace ctr {

// The black between the views of a split screen, carried on into the margins. Retail's own bars are 512 columns wide:
// beside two views the bar between them goes on to both edges; three and four views keep their 4:3 places, and
// everything beside them is black instead of the level's clear colour. At 4:3 nothing is added.
class SplitScreenBars final {
public:
  // Once in a frame that draws the level of a race of two or more, before DrawOTag.
  void draw(Core &core) const;
};

} // namespace ctr
