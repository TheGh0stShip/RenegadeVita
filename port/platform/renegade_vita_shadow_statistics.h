#ifndef RENEGADE_VITA_SHADOW_STATISTICS_H
#define RENEGADE_VITA_SHADOW_STATISTICS_H

// What the projected shadows of the last rendered frame asked for. Counted
// where the original scene applies its projectors; nothing reads it back into
// the game.
struct RenegadeVitaShadowStatistics {
	unsigned scenery;        // visible projectors of trees and other scenery
	unsigned objects;        // visible blob or rendered shadows of game objects
	unsigned rendered;       // of these: silhouettes rendered this frame
	unsigned receivers;      // objects that draw one more pass for a projector
	unsigned joined_passes;  // of these passes: drawn together with others
	unsigned joined_draws;   // in this many draws
	unsigned outline_meshes; // parts of objects collected for silhouettes
	unsigned outline_draws;  // in this many draws
	unsigned scenery_casters;
	unsigned scenery_total;  // projectors made for the level
	unsigned scenery_textures;
};

inline RenegadeVitaShadowStatistics g_renegade_vita_shadow_statistics = {};

#endif
