/*
 * SPDX-FileCopyrightText: 2025 kdenlive-cpp-cli contributors
 * SPDX-License-Identifier: GPL-3.0-only
 */

#include <QApplication>
#include <cli11_wrapper.h>

#include "app.h"
#include "commands/create.h"
#include "commands/add_track.h"
#include "commands/remove_track.h"
#include "commands/list_profiles.h"
#include "commands/assets.h"
#include "commands/clips.h"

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

    CreateCommand createCmd(kapp);
    AddTrackCommand addTrackCmd(kapp);
    RemoveTrackCommand removeTrackCmd(kapp);
    ListProfilesCommand listProfilesCmd(kapp);
    AssetsCommand assetsCmd(kapp);
    ClipsCommand clipsCmd(kapp);

    createCmd.registerCommand(cli);
    addTrackCmd.registerCommand(cli);
    removeTrackCmd.registerCommand(cli);
    listProfilesCmd.registerCommand(cli);
    assetsCmd.registerCommand(cli);
    clipsCmd.registerCommand(cli);

    CLI11_PARSE(cli, argc, argv);

    kapp.setVerbose(verbose);
    kapp.setQuiet(quiet);

    return kapp.exitCode();
}
