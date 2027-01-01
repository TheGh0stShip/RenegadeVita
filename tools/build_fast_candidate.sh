#!/usr/bin/env bash
set -Eeuo pipefail

rv_root=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
rv_managed_builder_root=${RENEGADE_BUILDER_ROOT:-"$rv_root/local-builder"}
if [ -d "$rv_managed_builder_root" ] && [ -w "$rv_managed_builder_root" ]; then
	rv_builder_root=$rv_managed_builder_root
else
	rv_builder_root=$rv_root
fi

rv_candidate_label=${RENEGADE_CANDIDATE_LABEL:-A3.5-dev110}
case "$rv_candidate_label" in A[0-9]*.[0-9]*-dev[0-9]*) ;; *) echo "Invalid candidate label: $rv_candidate_label" >&2; exit 2 ;; esac
rv_candidate_stem=$(printf '%s' "$rv_candidate_label" | tr '[:upper:]' '[:lower:]' | tr -d '.')
rv_vpk_content_id=EP9000-RNEGA3101_00-RENEGADEVITA0110
rv_bundle_fonts=${RENEGADE_BUNDLE_RETAIL_FONTS:-1}
case "$rv_bundle_fonts" in
	1) rv_font_report="original Regatta Condensed LET and Arial MT (private local use)" ;;
	0) rv_font_report="external fonts only" ;;
	*) echo "RENEGADE_BUNDLE_RETAIL_FONTS must be 0 or 1" >&2; exit 2 ;;
esac
rv_m00_demo=${RENEGADE_M00_DEMO:-0}
case "$rv_m00_demo" in 0|1) ;; *) echo "Invalid RENEGADE_M00_DEMO: $rv_m00_demo (expected 0 or 1)" >&2; exit 2 ;; esac
rv_development_checkpoint=${RENEGADE_DEVELOPMENT_CHECKPOINT:-0}
case "$rv_development_checkpoint" in 0|1) ;; *) echo "Invalid RENEGADE_DEVELOPMENT_CHECKPOINT: $rv_development_checkpoint (expected 0 or 1)" >&2; exit 2 ;; esac
rv_vitasdk=${RENEGADE_VITASDK:-/usr/local/vitasdk}
rv_build_jobs=${RENEGADE_BUILD_JOBS:-$(nproc)}
case "$rv_build_jobs" in ''|*[!0-9]*|0) echo "Invalid RENEGADE_BUILD_JOBS: $rv_build_jobs" >&2; exit 2 ;; esac
rv_fast_scope=${RENEGADE_FAST_SCOPE:-package}
case "$rv_fast_scope" in compile|package) ;; *) echo "Invalid RENEGADE_FAST_SCOPE: $rv_fast_scope (expected compile or package)" >&2; exit 2 ;; esac
rv_fast_tests=${RENEGADE_FAST_TESTS:-focused}
case "$rv_fast_tests" in focused|none) ;; *) echo "Invalid RENEGADE_FAST_TESTS: $rv_fast_tests (expected focused or none)" >&2; exit 2 ;; esac

rv_build=${RENEGADE_FAST_BUILD_DIR:-"$rv_root/build/vita-fast-candidate"}
rv_host_contract_build=${RENEGADE_FAST_HOST_CONTRACT_BUILD_DIR:-"$rv_root/build/host-a30-definitions-fast"}
rv_timestamp=$(date +%Y%m%d-%H%M%S)
rv_logs="$rv_builder_root/logs"
rv_dist="$rv_builder_root/dist"
rv_log="$rv_logs/${rv_candidate_stem}-fast-$rv_timestamp-build.log"
rv_runtime_log="ux0:data/renegade/user/logs/${rv_candidate_stem}-runtime.log"

mkdir -p "$rv_logs" "$rv_dist" "$rv_root/build"
exec > >(tee "$rv_log") 2>&1

on_error() {
	local rv_status=$?
	trap - ERR
	set +e
	echo
	echo "$rv_candidate_label FAST CANDIDATE BUILD FAILED (exit $rv_status)"
	echo "Complete log: $rv_log"
	echo "Causal output tail:"
	tail -n 120 "$rv_log"
	exit "$rv_status"
}
trap on_error ERR

require_command() {
	command -v "$1" >/dev/null 2>&1 || {
		echo "Required host command is unavailable: $1" >&2
		exit 2
	}
}

require_linked_symbol() {
	grep -Fq -- "$1" "$rv_symbols" || {
		echo "Required $rv_candidate_label linked symbol is absent: $1" >&2
		exit 8
	}
}

echo "Renegade Vita $rv_candidate_label fast incremental candidate build"
echo "Workspace: $rv_root"
echo "Build dir: $rv_build"
echo "Log: $rv_log"
echo "Fast scope: $rv_fast_scope"
echo "Fast tests: $rv_fast_tests"
echo "Development checkpoint launch enabled: $rv_development_checkpoint (public packages require 0)"
echo "This diagnostic run is not canonical acceptance."
echo "Scope: diagnostic iteration only; retail-content inventory/admission remains OPEN. No play testing."

for rv_command in cmake ninja python3 git unzip sha256sum grep find tee wc ccache curl tar make convert; do
	require_command "$rv_command"
done
python3 "$rv_root/tools/run_host_tests.py" --check-manifest
python3 "$rv_root/tools/renegade_patch_inventory.py" --root "$rv_root" --count
python3 "$rv_root/tools/check_m13_script_coverage.py" --root "$rv_root" \
	> "$rv_root/build/${rv_candidate_label}-fast-m13-script-source-coverage.json"
for rv_sdk_path in \
	"$rv_vitasdk/bin/arm-vita-eabi-readelf" \
	"$rv_vitasdk/bin/arm-vita-eabi-nm" \
	"$rv_vitasdk/share/vita.toolchain.cmake" \
	"$rv_vitasdk/share/vita.cmake" \
	"$rv_vitasdk/arm-vita-eabi/lib/libvitaGL.a" \
	"$rv_vitasdk/arm-vita-eabi/lib/libvitashark.a" \
	"$rv_vitasdk/arm-vita-eabi/lib/libSceShaccCgExt.a"; do
	test -e "$rv_sdk_path" || {
		echo "Required VitaSDK dependency is missing: $rv_sdk_path" >&2
		exit 2
	}
done
export VITASDK="$rv_vitasdk"
# Opt-in shared compiler cache (cmake/RenegadeCcache.cmake); default per tree.
rv_ccache_dir=${RENEGADE_CCACHE_DIR:-"$rv_root/build/ccache"}
export CCACHE_DIR="$rv_ccache_dir"
export CCACHE_BASEDIR="$rv_root"

echo "Verifying the pinned Bink-enabled Vita FFmpeg dependency..."
bash "$rv_root/tools/build_ffmpeg_bink_vita.sh"
bash "$rv_root/tools/build_vitagl_demo.sh"
if [[ "$rv_m00_demo" == "0" ]]; then
	bash "$rv_root/tools/build_ttfs_https_vita.sh"
fi

rv_upstream="$rv_root/upstream/CnC_Renegade"
test "$(git -C "$rv_upstream" rev-parse --show-toplevel)" = "$rv_upstream"
if [[ -n "$(git -C "$rv_upstream" status --porcelain)" ]]; then
	echo "Canonical upstream checkout is dirty; refusing fast candidate build." >&2
	git -C "$rv_upstream" status --short >&2
	exit 3
fi
rv_revision_actual=$(git -C "$rv_upstream" rev-parse HEAD)
echo "Upstream revision: $rv_revision_actual"

if [[ "${RENEGADE_FAST_RESTAGE:-0}" == "1" ]] || [[ ! -f "$rv_root/staging/wwlib/mixfile.cpp" ]] || \
	! python3 "$rv_root/tools/renegade_patch_inventory.py" --root "$rv_root" --check-staging > /dev/null 2>&1 || \
	! python3 "$rv_root/tools/staging_fingerprint.py" --root "$rv_root" check; then
	echo "Fast restage requested, missing, or staging inputs/outputs changed: running deterministic staging."
	RENEGADE_INCREMENTAL_STAGE="${RENEGADE_INCREMENTAL_STAGE:-1}" bash "$rv_root/tools/stage_sources.sh"
else
	echo "Fast restage skipped: reusing current staged source pool."
fi
python3 "$rv_root/tools/renegade_patch_inventory.py" --root "$rv_root" --check-staging
if find "$rv_root/staging" -type f \( -name '*.orig' -o -name '*.rej' \) -print -quit | grep -q .; then
	echo "Staging contains patch backup/reject debris." >&2
	exit 5
fi

if [[ "$rv_fast_tests" == "focused" ]]; then
	echo "Running focused fast contracts..."
	python3 -m unittest \
		tools.test_m13_script_coverage tools.test_m13_mission_inventory \
		tools.test_audit_campaign_source_surface tools.test_renegade_script_dsp_cmake \
		tools.test_campaign_script_link \
		tools.test_requested_mission_owner_contract \
		tools.test_mission_content_bindings tools.test_m13_level_owners tools.test_deep_content_audit \
		tools.test_mission_conversations \
		tools.test_mission_text_routes \
		tools.test_cinematic_slots \
		tools.test_script_lookup_telemetry \
		tools.test_thread_publication_contract tools.test_mission_research \
		tools.test_mission_event_routes \
		tools.test_mission_voice_routes \
		tools.test_mission_wave_headers \
		tools.test_conversation_transition_telemetry \
		tools.test_conversation_transition_analysis \
		tools.test_script_parameter_names \
		tools.test_observer_timer_miss_telemetry \
		tools.test_action_observer_miss_telemetry \
		tools.test_required_level_load_failure \
		tools.test_cinematic_filename_diagnostics \
		tools.test_cinematic_save tools.test_script_load_capacity \
		tools.test_m03_pointer_exchange tools.test_custom_event_delivery tools.test_script_portability \
		tools.test_m09_camera tools.test_script_binding_occurrences \
		tools.test_script_warning_routes \
		tools.test_logical_stimulus_telemetry \
		tools.test_vita_mission_ranks \
		tools.test_vita_text_readiness \
		tools.test_wwui_resource_styles \
		tools.test_vita_user_settings \
		tools.test_vita_text_entry \
		tools.test_vita_select_tap \
		tools.test_objective_message_abi \
		tools.test_npc_path_frame \
		tools.test_vita_demo_ending \
		tools.test_demo_menu_return \
		tools.test_loading_animation_abi \
		tools.test_frame_capture_source \
		tools.test_vita_mp3_decode \
		tools.test_vita_sampler_cache \
		tools.test_vita_material_cache \
		tools.test_vita_index_preparation \
		tools.test_vita_bink_audio_output \
		tools.test_vita_tutorial_help \
		tools.test_vitagl_compact_vertices \
		tools.test_vita_projective_coordinates \
		tools.test_vita_animation_clock \
		tools.test_original_dazzle_lifecycle \
		tools.test_vita_mesh_batch \
		tools.test_vitagl_full_upload \
		tools.test_vitagl_dds_chain \
		tools.test_vita_bink_scheduler \
		tools.test_subtitle_parser tools.test_movie_subtitle_abi tools.test_eva_map_markers \
		tools.diagnostics.test_renegade_vita_performance_ledger \
		tools.test_compare_capture_bundles \
		tools.test_vita_loading_screen_contract \
		tools.test_vita_indexed_state_contract \
		tools.test_vita_skin_submission_contract \
		tools.test_vita_hanim_combo_guard \
		tools.test_animation_action_completion_contract \
		tools.test_mission_conversation_diagnostics_contract \
		tools.test_vita_texture_provenance_contract \
		tools.test_vita_texture_surface_contract \
		tools.test_vita_surface_lock \
		tools.test_a4_original_frontend_contract \
		tools.test_vita_camera_input_contract \
		tools.test_vita_touch_presentation \
		tools.test_vita_debug_navigator tools.test_development_checkpoint \
		tools.test_input_route_contract \
		tools.test_validate_vita_input_route \
		tools.test_stage_sources_incremental_contract \
		tools.test_staging_fingerprint \
		tools.test_vita_audio_provider \
		tools.test_validate_campaign_flight_bundle \
		tools.test_explosion_effect_recycler_patch \
		tools.test_vita3k_build_install_contract
	echo "Running original DDSFileClass and render-state executable contracts..."
	cmake -S "$rv_root/tools/host_a30_definitions" -B "$rv_host_contract_build" -G Ninja \
		-DCMAKE_BUILD_TYPE=RelWithDebInfo \
		-DRENEGADE_USE_CCACHE=ON
	cmake --build "$rv_host_contract_build" \
		--target a35_ddsfile_tga_alias_contract_selftest a35_vita_render_state_contract_selftest \
		--parallel "$rv_build_jobs"
	"$rv_host_contract_build/a35_ddsfile_tga_alias_contract_selftest"
	"$rv_host_contract_build/a35_vita_render_state_contract_selftest"
else
	echo "Focused fast contracts skipped by RENEGADE_FAST_TESTS=none."
fi

echo "Configuring stable Vita fast build tree..."
cmake -S "$rv_root" -B "$rv_build" -G Ninja \
	-DCMAKE_EXPORT_COMPILE_COMMANDS=ON \
	-DCMAKE_BUILD_TYPE=RelWithDebInfo \
	-DCMAKE_TOOLCHAIN_FILE="$rv_vitasdk/share/vita.toolchain.cmake" \
	-DRENEGADE_USE_CCACHE=ON \
	-DRENEGADE_CANDIDATE_LABEL="$rv_candidate_label" \
	-DRENEGADE_VITA_M00_DEMO="$rv_m00_demo" \
	-DRENEGADE_VITA_DEVELOPMENT_CHECKPOINT="$rv_development_checkpoint" \
	-DRENEGADE_BUNDLE_RETAIL_FONTS="$rv_bundle_fonts" \
	-DRENEGADE_RETAIL_ROOT="${RENEGADE_RETAIL_ROOT:-$rv_root/retail-pc}" \
	-DRENEGADE_VITA_CONTENT_ID="$rv_vpk_content_id"
grep -Fq "CCACHE_DIR=$rv_ccache_dir" "$rv_build/build.ninja"

if [[ "$rv_fast_scope" == "compile" ]]; then
	echo "Building Vita ELF target incrementally; SELF/VPK packaging is skipped."
	cmake --build "$rv_build" --target RenegadeVitaA31 --parallel "$rv_build_jobs"
else
	echo "Building Vita target incrementally through SELF/VPK packaging."
	cmake --build "$rv_build" --parallel "$rv_build_jobs"
fi
echo "ccache statistics after fast Vita build:"
ccache --show-stats

rv_vpk="$rv_build/RenegadeVita-$rv_candidate_label.vpk"
rv_elf="$rv_build/RenegadeVitaA31"
rv_self="$rv_build/eboot.bin"
rv_map="$rv_build/RenegadeVita-$rv_candidate_label.map"
rv_elf_header="$rv_build/RenegadeVita-$rv_candidate_label.elf-header.txt"
rv_symbols="$rv_build/RenegadeVita-$rv_candidate_label.symbols.txt"
rv_vpk_contents="$rv_build/RenegadeVita-$rv_candidate_label.vpk-contents.txt"
rv_identity_report="$rv_build/$rv_candidate_label-FAST-IDENTITY-VERIFICATION.json"
rv_compile_report="$rv_build/$rv_candidate_label-FAST-COMPILE-REPORT.txt"
rv_build_report="$rv_build/$rv_candidate_label-FAST-BUILD-REPORT.txt"
test -s "$rv_elf"
test -s "$rv_map"

echo "Validating fast candidate ELF identity..."
"$rv_vitasdk/bin/arm-vita-eabi-readelf" -h "$rv_elf" > "$rv_elf_header"
grep -q 'Class:.*ELF32' "$rv_elf_header"
grep -q 'Data:.*little endian' "$rv_elf_header"
grep -q 'Machine:.*ARM' "$rv_elf_header"
"$rv_vitasdk/bin/arm-vita-eabi-nm" -C "$rv_elf" > "$rv_symbols"
python3 "$rv_root/tools/check_m13_script_coverage.py" --root "$rv_root" --symbols "$rv_symbols" \
	> "$rv_build/m13-script-link-coverage.json"
(cd "$rv_root" && python3 -m tools.check_campaign_script_link \
	--elf "$rv_elf" --compile-commands "$rv_build/compile_commands.json" \
	--readelf "$rv_vitasdk/bin/arm-vita-eabi-readelf" \
	--output "$rv_build/campaign-script-link-coverage.json")
while IFS= read -r rv_symbol; do
	require_linked_symbol "$rv_symbol"
done <<'EOF'
A31_Vita_Run_Interactive_Runtime(int, bool, bool, char const*, char const*, unsigned char const*, unsigned int, int, char const*, bool)
EncyclopediaMgrClass::Initialize()
EncyclopediaMgrClass::Shutdown()
RenegadeVitaAudio::Open_Mpeg_Playback
scePowerSetArmClockFrequency
CombatManager::Load_Level_Threaded(char const*, bool)
CombatGameModeClass::Vita_Finalize_Loaded_Level(void*, bool)
RenegadeDialogMgrClass::Goto_Location(RenegadeDialogMgrClass::LOCATION)
MainMenuDialogClass::Display()
StartSPGameDialogClass::On_Command(int, int, unsigned long)
DlgMPTeamSelect::DoDialog(
ServerSaveLoadMenuClass::On_Init_Dialog()
InputConfigClass::Save(ChunkSaveClass&)
InputConfigClass::Load(ChunkLoadClass&)
MenuGameModeClass2::Init()
MovieGameModeClass::Startup_Movies()
vglRenegadeEndIndexed
vglRenegadeUploadDXTChain
MovieGameModeClass::Start_Movie(char const*)
BINKMovie::Play(char const*, char const*, FontCharsClass*)
SubTitleManagerClass::Create(char const*, char const*, FontCharsClass*)
SubTitleManagerClass::Process(unsigned long)
SubTitleManagerClass::Render()
SubTitleManagerClass::~SubTitleManagerClass()
SubTitleParserClass::Get_Sub_Titles(char const*)
SubTitleClass::Set_Caption(wchar_t*)
Renegade_Movie_Subtitles_Create
Renegade_Movie_Subtitles_Process
Renegade_Movie_Subtitles_Render
Renegade_Movie_Subtitles_Destroy
A4_Frontend_Latch_Start_Game(char const*, int, unsigned long)
A4_Frontend_Pump_WWUI_Key_Transitions()
WW3D::Render(SceneClass*
MeshClass::Render(RenderInfoClass&)
MeshLoaderClass::Load_W3D(ChunkLoadClass&)
MeshModelClass::Load_W3D(ChunkLoadClass&)
RenegadeVitaRenderer::Submit_Mesh(MeshClass&, RenderInfoClass&)
MenuBackDropClass::Render()
CampaignManager::Select_Backdrop_Number(int)
Render2DClass::Render()
WWAudioClass::WWAudioClass(bool)
AIL_startup()
RenegadeVitaAudio::Decode_Wave_With_Info(unsigned char const*, unsigned int, RenegadeVitaAudio::DecodedWave*, RenegadeVitaAudio::WaveInfo*, char const**)
EOF
if [[ "$rv_fast_scope" == "compile" ]]; then
	{
		echo "Renegade Vita $rv_candidate_label FAST COMPILE REPORT"
		echo "Result: SUCCESS"
		echo "Scope: compile/link iteration only; SELF/VPK packaging and deployment artifacts were intentionally skipped."
		echo "Build dir: $rv_build"
		echo "Upstream revision: $rv_revision_actual"
		echo "Restage mode: ${RENEGADE_FAST_RESTAGE:-0}"
		echo "Fast tests: $rv_fast_tests"
		echo "Built target: RenegadeVitaA31"
		echo "ELF: $rv_elf"
		echo "Runtime log if later packaged: $rv_runtime_log"
	} > "$rv_compile_report"
	cp -- "$rv_elf" "$rv_dist/RenegadeVita-$rv_candidate_label.elf"
	cp -- "$rv_map" "$rv_dist/RenegadeVita-$rv_candidate_label.map"
	cp -- "$rv_elf_header" "$rv_dist/RenegadeVita-$rv_candidate_label.elf-header.txt"
	cp -- "$rv_symbols" "$rv_dist/RenegadeVita-$rv_candidate_label.symbols.txt"
	cp -- "$rv_compile_report" "$rv_dist/$rv_candidate_label-FAST-COMPILE-REPORT.txt"
	cp -- "$rv_build/campaign-script-link-coverage.json" "$rv_dist/$rv_candidate_label-FAST-COMPILE-SCRIPT-LINK.json"
	cp -- "$rv_log" "$rv_dist/$rv_candidate_label-FAST-COMPILE_LOG.txt"
	(
		cd "$rv_dist"
		sha256sum RenegadeVita-"$rv_candidate_label".elf \
			RenegadeVita-"$rv_candidate_label".map \
			RenegadeVita-"$rv_candidate_label".elf-header.txt \
			RenegadeVita-"$rv_candidate_label".symbols.txt \
			"$rv_candidate_label"-FAST-COMPILE-REPORT.txt \
			"$rv_candidate_label"-FAST-COMPILE-SCRIPT-LINK.json \
			"$rv_candidate_label"-FAST-COMPILE_LOG.txt > "$rv_candidate_label"-FAST-COMPILE-SHA256SUMS.txt
		sha256sum -c "$rv_candidate_label"-FAST-COMPILE-SHA256SUMS.txt
	)
	trap - ERR
	echo
	echo "$rv_candidate_label FAST COMPILE SUCCESS"
	echo "ELF linked: $rv_dist/RenegadeVita-$rv_candidate_label.elf"
	echo "Package only when needed: RENEGADE_FAST_SCOPE=package bash tools/build_fast_candidate.sh"
	exit 0
fi

test -s "$rv_vpk"
test -s "$rv_self"
echo "Validating fast candidate SELF/VPK package identity..."
unzip -tq "$rv_vpk"
unzip -Z1 "$rv_vpk" > "$rv_vpk_contents"
grep -Fxq 'eboot.bin' "$rv_vpk_contents"
grep -Fxq 'sce_sys/param.sfo' "$rv_vpk_contents"
for rv_asset in sce_sys/icon0.png sce_sys/pic0.png sce_sys/livearea/contents/bg0.png sce_sys/livearea/contents/startup.png sce_sys/livearea/contents/template.xml; do
	grep -Fxq "$rv_asset" "$rv_vpk_contents"
done
test "$(wc -l < "$rv_vpk_contents")" -eq "$((7 + 2 * rv_bundle_fonts))"
unzip -p "$rv_vpk" sce_sys/param.sfo | strings | grep -Fxq "$rv_vpk_content_id"
if grep -Eiq '(^|/)(retail|data)(/|$)|(^|/)(always[^/]*\.(dat|dbs)|[^/]+\.(mix|w3d|rva))$' "$rv_vpk_contents"; then
	echo "Retail or custom asset content was unexpectedly packaged in the VPK." >&2
	exit 9
fi
python3 "$rv_root/tools/verify_candidate_identity.py" \
	--elf "$rv_elf" --self "$rv_self" --vpk "$rv_vpk" \
	--candidate "$rv_candidate_label" --runtime-log "$rv_runtime_log" \
	--bundled-fonts "$rv_bundle_fonts" --output "$rv_identity_report"
grep -Fq '"status": "PASS"' "$rv_identity_report"

{
	echo "Renegade Vita $rv_candidate_label FAST BUILD REPORT"
	echo "Result: SUCCESS"
	echo "Scope: diagnostic iteration only; content completeness and play-test readiness are not established."
	echo "Build dir: $rv_build"
	echo "Upstream revision: $rv_revision_actual"
	echo "Restage mode: ${RENEGADE_FAST_RESTAGE:-0}"
	echo "Fast tests: $rv_fast_tests"
	echo "Focused contracts: loading screen, CombatGameMode load-finalization, shader cache/prewarm, indexed state, direct mesh base-pass replay, stage-1 multitexture boundary, streamed-dialogue fact/duration runtime metadata, skin submission, animation combo guard, conversation diagnostics, texture provenance, texture surface copy/upload ownership, retail DDS top-down upload ownership, DDS retained surface levels, camera/input route, audio provider, DDS-first texture boundary, original DDSFileClass tga-to-dds alias, original Commando frontend source/movie/menu/tutorial route"
	echo "VPK fonts: $rv_font_report"
	echo "Runtime log: $rv_runtime_log"
} > "$rv_build_report"

cp -- "$rv_vpk" "$rv_dist/RenegadeVita-$rv_candidate_label.vpk"
cp -- "$rv_elf" "$rv_dist/RenegadeVita-$rv_candidate_label.elf"
cp -- "$rv_map" "$rv_dist/RenegadeVita-$rv_candidate_label.map"
cp -- "$rv_elf_header" "$rv_dist/RenegadeVita-$rv_candidate_label.elf-header.txt"
cp -- "$rv_symbols" "$rv_dist/RenegadeVita-$rv_candidate_label.symbols.txt"
cp -- "$rv_vpk_contents" "$rv_dist/RenegadeVita-$rv_candidate_label.vpk-contents.txt"
cp -- "$rv_identity_report" "$rv_dist/$rv_candidate_label-FAST-IDENTITY-VERIFICATION.json"
cp -- "$rv_build/campaign-script-link-coverage.json" "$rv_dist/$rv_candidate_label-FAST-SCRIPT-LINK.json"
cp -- "$rv_build_report" "$rv_dist/$rv_candidate_label-FAST-BUILD-REPORT.txt"
cp -- "$rv_log" "$rv_dist/$rv_candidate_label-FAST-COMPILER_LOG.txt"
{
	echo "Renegade Vita $rv_candidate_label diagnostic checkpoint"
	echo "Status: diagnostic package only; retail-content inventory/admission OPEN; play testing HELD."
	echo "VPK: RenegadeVita-$rv_candidate_label.vpk"
	echo "Runtime log: $rv_runtime_log"
	echo "No physical Vita filesystem was accessed and no physical deployment was attempted."
} > "$rv_dist/$rv_candidate_label-FAST-HARDWARE-CANDIDATE.txt"
(
	cd "$rv_dist"
	sha256sum RenegadeVita-"$rv_candidate_label".vpk RenegadeVita-"$rv_candidate_label".elf \
		RenegadeVita-"$rv_candidate_label".map RenegadeVita-"$rv_candidate_label".elf-header.txt \
		RenegadeVita-"$rv_candidate_label".symbols.txt RenegadeVita-"$rv_candidate_label".vpk-contents.txt \
		"$rv_candidate_label"-FAST-IDENTITY-VERIFICATION.json \
		"$rv_candidate_label"-FAST-SCRIPT-LINK.json \
		"$rv_candidate_label"-FAST-BUILD-REPORT.txt "$rv_candidate_label"-FAST-COMPILER_LOG.txt \
		"$rv_candidate_label"-FAST-HARDWARE-CANDIDATE.txt > "$rv_candidate_label"-FAST-SHA256SUMS.txt
	sha256sum -c "$rv_candidate_label"-FAST-SHA256SUMS.txt
)

rv_vita3k_install_result=$(bash "$rv_root/tools/install_vita3k_candidate.sh" \
	"$rv_candidate_label" "$rv_dist/RenegadeVita-$rv_candidate_label.vpk")
printf '%s\n' "$rv_vita3k_install_result"
rv_vita3k_receipt=$(python3 -c 'import json,sys; print(json.loads(sys.argv[1])["receipt"])' "$rv_vita3k_install_result")

trap - ERR
echo
echo "$rv_candidate_label FAST CANDIDATE BUILD SUCCESS"
echo "Vita3K installed and hash-verified; launch was not requested."
echo "Vita3K receipt: $rv_vita3k_receipt"
echo "Canonical acceptance remains: bash ./tools/build.sh plus physical Vita evidence."
