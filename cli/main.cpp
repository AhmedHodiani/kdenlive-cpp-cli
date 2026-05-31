/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <QApplication>
#include <cli11_wrapper.h>

#include "app.h"
#include "commands/create/create.h"
#include "commands/list_profiles/list_profiles.h"
#include "commands/track/add.h"
#include "commands/track/remove.h"
#include "commands/assets/import.h"
#include "commands/assets/remove.h"
#include "commands/assets/list.h"
#include "commands/clips/add.h"
#include "commands/clips/remove.h"
#include "commands/clips/list.h"
#include "commands/clips/move.h"
#include "commands/clips/trim.h"
#include "commands/clips/cut.h"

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
    createCmd.registerCommand(cli);
    listProfilesCmd.registerCommand(cli);

    // track add / track remove
    auto* t = cli.add_subcommand("track", "Manage tracks");
    t->require_subcommand(1);
    TrackAddCommand trackAddCmd(kapp);
    TrackRemoveCommand trackRemoveCmd(kapp);
    trackAddCmd.registerCommand(*t);
    trackRemoveCmd.registerCommand(*t);

    // assets import / remove / list
    auto* a = cli.add_subcommand("assets", "Manage project bin assets");
    a->require_subcommand(1);
    AssetsImportCommand assetsImportCmd(kapp);
    AssetsRemoveCommand assetsRemoveCmd(kapp);
    AssetsListCommand assetsListCmd(kapp);
    assetsImportCmd.registerCommand(*a);
    assetsRemoveCmd.registerCommand(*a);
    assetsListCmd.registerCommand(*a);

    // clips add / remove / list / move / trim / cut
    auto* c = cli.add_subcommand("clips", "Manage timeline clips");
    c->require_subcommand(1);
    ClipsAddCommand clipsAddCmd(kapp);
    ClipsRemoveCommand clipsRemoveCmd(kapp);
    ClipsListCommand clipsListCmd(kapp);
    ClipsMoveCommand clipsMoveCmd(kapp);
    ClipsTrimCommand clipsTrimCmd(kapp);
    ClipsCutCommand clipsCutCmd(kapp);
    clipsAddCmd.registerCommand(*c);
    clipsRemoveCmd.registerCommand(*c);
    clipsListCmd.registerCommand(*c);
    clipsMoveCmd.registerCommand(*c);
    clipsTrimCmd.registerCommand(*c);
    clipsCutCmd.registerCommand(*c);

    CLI11_PARSE(cli, argc, argv);

    kapp.setVerbose(verbose);
    kapp.setQuiet(quiet);

    return kapp.exitCode();
}
