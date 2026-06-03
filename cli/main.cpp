/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <QApplication>
#include <cli11_wrapper.h>

#include "app.h"
#include "commands/create/create.h"
#include "commands/list_profiles/list_profiles.h"
#include "commands/list_effects/list_effects.h"
#include "commands/track/add.h"
#include "commands/track/remove.h"
#include "commands/track/effect_add.h"
#include "commands/track/effect_remove.h"
#include "commands/track/effect_list.h"
#include "commands/track/effect_set.h"
#include "commands/track/mute.h"
#include "commands/assets/import.h"
#include "commands/assets/remove.h"
#include "commands/assets/list.h"
#include "commands/clips/add.h"
#include "commands/clips/remove.h"
#include "commands/clips/list.h"
#include "commands/clips/move.h"
#include "commands/clips/trim.h"
#include "commands/clips/cut.h"
#include "commands/clips/extract_image.h"
#include "commands/clips/effect_add.h"
#include "commands/clips/effect_remove.h"
#include "commands/clips/effect_list.h"
#include "commands/clips/effect_set.h"
#include "commands/clips/align.h"
#include "commands/clips/shift.h"
#include "commands/clips/rename.h"
#include "commands/clips/volume.h"
// FIXME: fade-add/remove disabled — built-in fades (fadein/fadeout) don't persist
// in the MLT XML produced by testSaveFileAs. Use `clips effect add <id> avfilter.afade` instead.
// #include "commands/clips/fade_add.h"
// #include "commands/clips/fade_remove.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("kdenlive-cpp-cli"));
    app.setApplicationVersion(QStringLiteral("0.3.0"));

    CLI::App cli{"kdenlive-cpp-cli — headless Kdenlive project editor"};
    cli.set_version_flag("--version", "0.3.0");

    KdenliveApp kapp;

    bool verbose = false;
    bool quiet = false;
    cli.add_flag("-v,--verbose", verbose, "Enable debug output");
    cli.add_flag("-q,--quiet", quiet, "Suppress non-error output");

    // Top-level commands
    CreateCommand createCmd(kapp);
    ListProfilesCommand listProfilesCmd(kapp);
    ListEffectsCommand listEffectsCmd(kapp);
    createCmd.registerCommand(cli);
    listProfilesCmd.registerCommand(cli);
    listEffectsCmd.registerCommand(cli);

    // track add / remove / effect add|remove|list|set / mute
    auto* t = cli.add_subcommand("track", "Manage tracks");
    t->require_subcommand(1);
    TrackAddCommand trackAddCmd(kapp);
    TrackRemoveCommand trackRemoveCmd(kapp);
    TrackMuteCommand trackMuteCmd(kapp);
    trackAddCmd.registerCommand(*t);
    trackRemoveCmd.registerCommand(*t);
    trackMuteCmd.registerCommand(*t);
    auto* te = t->add_subcommand("effect", "Manage track effects");
    te->require_subcommand(1);
    TrackEffectAddCommand trackEffectAddCmd(kapp);
    TrackEffectRemoveCommand trackEffectRemoveCmd(kapp);
    TrackEffectListCommand trackEffectListCmd(kapp);
    TrackEffectSetCommand trackEffectSetCmd(kapp);
    trackEffectAddCmd.registerCommand(*te);
    trackEffectRemoveCmd.registerCommand(*te);
    trackEffectListCmd.registerCommand(*te);
    trackEffectSetCmd.registerCommand(*te);

    // assets import / remove / list
    auto* a = cli.add_subcommand("assets", "Manage project bin assets");
    a->require_subcommand(1);
    AssetsImportCommand assetsImportCmd(kapp);
    AssetsRemoveCommand assetsRemoveCmd(kapp);
    AssetsListCommand assetsListCmd(kapp);
    assetsImportCmd.registerCommand(*a);
    assetsRemoveCmd.registerCommand(*a);
    assetsListCmd.registerCommand(*a);

    // clips add / remove / list / move / trim / cut / volume / fade-add|remove
    // clips effect add|remove|list|set
    auto* c = cli.add_subcommand("clips", "Manage timeline clips");
    c->require_subcommand(1);
    ClipsAddCommand clipsAddCmd(kapp);
    ClipsRemoveCommand clipsRemoveCmd(kapp);
    ClipsListCommand clipsListCmd(kapp);
    ClipsMoveCommand clipsMoveCmd(kapp);
    ClipsTrimCommand clipsTrimCmd(kapp);
    ClipsCutCommand clipsCutCmd(kapp);
    ClipsExtractImageCommand clipsExtractImageCmd(kapp);
    ClipsAlignCommand clipsAlignCmd(kapp);
    ClipsShiftCommand clipsShiftCmd(kapp);
    ClipsRenameCommand clipsRenameCmd(kapp);
    ClipsVolumeCommand clipsVolumeCmd(kapp);
    // FIXME: disabled — fades don't persist (see include comment above)
    // ClipsFadeAddCommand clipsFadeAddCmd(kapp);
    // ClipsFadeRemoveCommand clipsFadeRemoveCmd(kapp);
    clipsAddCmd.registerCommand(*c);
    clipsRemoveCmd.registerCommand(*c);
    clipsListCmd.registerCommand(*c);
    clipsMoveCmd.registerCommand(*c);
    clipsTrimCmd.registerCommand(*c);
    clipsCutCmd.registerCommand(*c);
    clipsExtractImageCmd.registerCommand(*c);
    clipsAlignCmd.registerCommand(*c);
    clipsShiftCmd.registerCommand(*c);
    clipsRenameCmd.registerCommand(*c);
    clipsVolumeCmd.registerCommand(*c);
    // clipsFadeAddCmd.registerCommand(*c);
    // clipsFadeRemoveCmd.registerCommand(*c);
    auto* ce = c->add_subcommand("effect", "Manage clip effects");
    ce->require_subcommand(1);
    ClipsEffectAddCommand clipsEffectAddCmd(kapp);
    ClipsEffectRemoveCommand clipsEffectRemoveCmd(kapp);
    ClipsEffectListCommand clipsEffectListCmd(kapp);
    ClipsEffectSetCommand clipsEffectSetCmd(kapp);
    clipsEffectAddCmd.registerCommand(*ce);
    clipsEffectRemoveCmd.registerCommand(*ce);
    clipsEffectListCmd.registerCommand(*ce);
    clipsEffectSetCmd.registerCommand(*ce);

    CLI11_PARSE(cli, argc, argv);

    kapp.setVerbose(verbose);
    kapp.setQuiet(quiet);

    return kapp.exitCode();
}
