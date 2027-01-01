#pragma once

// Requests seen on both consoles in the same mission, ordered by median
// first frame. Preserve MIX spelling. The profiler replaces spaces with
// underscores. Only the five direct effects lack a normal definition entry.
// They can join the queue by leaf. Speech stays with the installed definitions.
struct A35OpeningSound {
	const char *mission;
	const char *name;
	bool direct;
};

static const A35OpeningSound A35OpeningSounds[] = {
	{ "M03.mix", "m00r3_r3r1gbmg_snd.wav", false },
	{ "M03.mix", "m00pori_002in_gomg_snd.wav", false },
	{ "M09.mix", "m00itos_003in_moac_snd.wav", false },
	{ "M09.mix", "m00itos_002in_mein_snd.wav", false },
	{ "M09.mix", "m00itos_008in_neft_snd.wav", false },
	{ "M09.mix", "m00itos_004in_moac_snd.wav", false },
	{ "M09.mix", "m00itos_005in_moac_snd.wav", false },
	{ "M09.mix", "m00itos_001in_mein_snd.wav", false },
	{ "M09.mix", "m00itos_002in_moac_snd.wav", false },
	{ "M09.mix", "m00itos_006in_nors_snd.wav", false },
	{ "M09.mix", "glass explosion2_2.wav", true },
	{ "M09.mix", "glass explosion2_1.wav", true },
	{ "M11.mix", "apache_loop.wav", true },
	{ "M11.mix", "door_1s_heavy3.wav", true },
	{ "M11.mix", "tank_mammoth_fire.wav", false },
	{ "M11.mix", "m11dsgn_dsgn0032a1ncxk_snd.wav", false },
	{ "M11.mix", "tank_stealth_cloak.wav", false },
	{ "M11.mix", "orca_loop.wav", true },
	{ "M11.mix", "m00stoc_007in_nsrs_snd.wav", false },
	{ "M11.mix", "000206_a.wav", false },
	{ "M11.mix", "m00itos_001in_nsrs_snd.wav", false },
	{ "M11.mix", "tank_flame_fire.wav", false },
	{ "M11.mix", "m00itos_003in_nsrs_snd.wav", false },
	{ "M11.mix", "m00itos_011in_nsrs_snd.wav", false },
	{ "M11.mix", "m00itos_002in_nsrs_snd.wav", false },
	{ "M11.mix", "m00itos_004in_nsmg_snd.wav", false },
	{ "M11.mix", "m00stoc_001in_nsrs_snd.wav", false },
	{ "M11.mix", "m00itos_007in_nsrs_snd.wav", false },
	{ "M11.mix", "tank_mammoth_reload.wav", false },
	{ "M11.mix", "m00itos_009in_nsrs_snd.wav", false },
	{ "M11.mix", "a10whistle3.wav", false },
	{ "M11.mix", "m11dsgn_dsgn0033a1nsmg_snd.wav", false },
	{ "M11.mix", "m00itos_010in_nsrs_snd.wav", false },
	{ "M11.mix", "a10whistle1.wav", false },
	{ "M11.mix", "m00itos_006in_nsrs_snd.wav", false },
	{ "M11.mix", "m00itos_005in_nsrs_snd.wav", false },
	{ "M11.mix", "vehicle_explo_med2.wav", false },
	{ "M11.mix", "stationary_rocket_turret_fire.wav", false },
};
